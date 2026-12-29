/* password.cpp - password hashing (Argon2id) for scripts
 *
 * NVGT - NonVisual Gaming Toolkit
 * Copyright (c) 2022-2025 Sam Tupy
 * https://nvgt.dev
 * This software is provided "as-is", without any express or implied warranty. In no event will the authors be held liable for any damages arising from the use of this software.
 * Permission is granted to anyone to use this software for any purpose, including commercial applications, and to alter it and redistribute it freely, subject to the following restrictions:
 * 1. The origin of this software must not be misrepresented; you must not claim that you wrote the original software. If you use this software in a product, an acknowledgment in the product documentation would be appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
*/

/* A password is not a message: it is a short, low entropy secret that an attacker who steals the
 * accounts file will guess by the billion if guessing is cheap. A plain hash such as
 * string_hash_sha256() is exactly the wrong tool for it, because it is designed to be fast. This is
 * Argon2id (RFC 9106), the password hashing function the current guidance recommends for new work,
 * from the reference implementation vendored in dep/argon2.
 *
 * Three properties matter here and each is the reason for something below:
 *
 *   - a fresh random salt per password, so two accounts with the same password do not get the same
 *     hash and a precomputed table is useless;
 *   - memory hardness, so an attacker with a graphics card cannot buy a million parallel guesses by
 *     giving each one a thread and a few kilobytes: every guess must set aside the whole block of
 *     memory the parameters name;
 *   - the parameters travel inside the hash string, so verification needs nothing but the string and
 *     the password, and raising the cost later leaves old hashes verifiable instead of invalid.
 *
 * password_derive() is the exception to all of that: it is for a
 * challenge-response protocol, where the server sends a salt and both ends must compute the same
 * value from the password. It returns that value instead of a hash string, which is exactly why its
 * result must never be stored - storing it would store a password-equivalent. Anything kept in an
 * accounts file goes through password_hash() and password_verify().
 */

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <angelscript.h>
#include <obfuscate.h>
#include <argon2.h>
#include "password.h"

// Defined in crypto.cpp, the engine's one source of cryptographically secure random bytes: the
// platform CSPRNG (/dev/urandom, or the Windows cryptography API).
std::string random_bytes(asUINT len);

namespace {
	const asUINT password_salt_bytes = 16;
	// A salt supplied by a caller is not ours to choose, so it only has to be a plausible size.
	const asUINT password_min_caller_salt_bytes = 8;
	const asUINT password_max_caller_salt_bytes = 1024;
	const asUINT password_hash_bytes = 32;
	// The defaults are the minimum the OWASP password storage guidance gives for Argon2id: 19 MiB of
	// memory, two passes, one lane. They cost what is written in the reference documentation; see
	// doc/src/references/builtin/Security/Functions/password_hash.nvgt for the measurements.
	const asUINT password_default_memory_kib = 19456;
	const asUINT password_default_iterations = 2;
	const asUINT password_default_parallelism = 1;
	// Bounds applied to a hash string before it is believed. A hash we wrote always falls inside
	// them; the point is that a corrupt or hostile string cannot ask this process for four terabytes
	// of memory or for a billion passes. They are wide enough that the cost can be raised a long way
	// before they need touching.
	const asUINT password_max_memory_kib = 1048576; // 1 GiB
	const asUINT password_max_iterations = 1024;
	const asUINT password_max_parallelism = 64;

	bool parse_number(const std::string& text, asUINT& value) {
		if (text.empty() || text.length() > 10) return false;
		uint64_t result = 0;
		for (size_t i = 0; i < text.length(); i++) {
			if (text[i] < '0' || text[i] > '9') return false;
			result = result * 10 + (text[i] - '0');
			if (result > 0xFFFFFFFFull) return false;
		}
		value = (asUINT)result;
		return true;
	}

	void split(const std::string& text, char separator, std::vector<std::string>& parts) {
		parts.clear();
		std::string current;
		for (size_t i = 0; i < text.length(); i++) {
			if (text[i] == separator) {
				parts.push_back(current);
				current.clear();
			} else current += text[i];
		}
		parts.push_back(current);
	}

	// Reads $argon2id$v=19$m=<memory>,t=<iterations>,p=<parallelism>$<salt>$<hash>, which is what
	// argon2id_hash_encoded() writes, and checks every number against the bounds above. Anything
	// else, including a string naming another Argon2 variant, is refused.
	bool parse_encoded(const std::string& encoded, asUINT& memory_kib, asUINT& iterations, asUINT& parallelism) {
		if (encoded.length() < 32 || encoded.length() > 512) return false;
		std::vector<std::string> fields;
		split(encoded, '$', fields);
		if (fields.size() != 6 || !fields[0].empty()) return false;
		if (fields[1] != "argon2id") return false;
		if (fields[2] != "v=" + std::to_string((int)ARGON2_VERSION_NUMBER)) return false;
		if (fields[4].empty() || fields[5].empty()) return false;
		std::vector<std::string> parameters;
		split(fields[3], ',', parameters);
		if (parameters.size() != 3) return false;
		if (parameters[0].compare(0, 2, "m=") != 0 || parameters[1].compare(0, 2, "t=") != 0 || parameters[2].compare(0, 2, "p=") != 0) return false;
		if (!parse_number(parameters[0].substr(2), memory_kib) || !parse_number(parameters[1].substr(2), iterations) || !parse_number(parameters[2].substr(2), parallelism)) return false;
		if (parallelism < 1 || parallelism > password_max_parallelism) return false;
		if (iterations < 1 || iterations > password_max_iterations) return false;
		if (memory_kib > password_max_memory_kib) return false;
		// Argon2 requires at least eight blocks of memory per lane.
		if (memory_kib < 8 * parallelism) return false;
		return true;
	}

	void apply_defaults(asUINT& memory_kib, asUINT& iterations, asUINT& parallelism) {
		if (memory_kib == 0) memory_kib = password_default_memory_kib;
		if (iterations == 0) iterations = password_default_iterations;
		if (parallelism == 0) parallelism = password_default_parallelism;
	}

	// Fills in the defaults and reports whether the result is a cost this build will run. Argon2 needs
	// at least eight blocks of memory per lane.
	bool parameters_usable(asUINT& memory_kib, asUINT& iterations, asUINT& parallelism) {
		apply_defaults(memory_kib, iterations, parallelism);
		if (parallelism > password_max_parallelism || iterations > password_max_iterations || memory_kib > password_max_memory_kib) return false;
		return memory_kib >= 8 * parallelism;
	}

	// The tag itself: the same bytes argon2id_hash_encoded() would encode, with a salt the caller chose.
	std::string derive_tag(const std::string& password, const std::string& salt, asUINT memory_kib, asUINT iterations, asUINT parallelism) {
		std::vector<uint8_t> tag(password_hash_bytes);
		if (argon2id_hash_raw(iterations, memory_kib, parallelism, password.data(), password.length(), salt.data(), salt.length(), tag.data(), tag.size()) != ARGON2_OK) return "";
		return std::string((const char*)tag.data(), tag.size());
	}
}

std::string password_hash(const std::string& password, asUINT memory_kib, asUINT iterations, asUINT parallelism) {
	if (!parameters_usable(memory_kib, iterations, parallelism)) return "";
	std::string salt = random_bytes(password_salt_bytes);
	if (salt.length() != password_salt_bytes) return "";
	size_t encoded_length = argon2_encodedlen(iterations, memory_kib, parallelism, password_salt_bytes, password_hash_bytes, Argon2_id);
	std::vector<char> encoded(encoded_length);
	if (argon2id_hash_encoded(iterations, memory_kib, parallelism, password.data(), password.length(), salt.data(), salt.length(), password_hash_bytes, encoded.data(), encoded.size()) != ARGON2_OK) return "";
	return std::string(encoded.data());
}

bool password_verify(const std::string& password, const std::string& encoded_hash) {
	asUINT memory_kib = 0, iterations = 0, parallelism = 0;
	if (!parse_encoded(encoded_hash, memory_kib, iterations, parallelism)) return false;
	// argon2id_verify() parses the string again, recomputes the hash with the parameters it names and
	// compares the two results without stopping at the first differing byte, so how long the answer
	// takes says nothing about how much of the password was right. The parse above is what keeps a
	// wild string from reaching the allocator.
	return argon2id_verify(encoded_hash.c_str(), password.data(), password.length()) == ARGON2_OK;
}

bool password_needs_rehash(const std::string& encoded_hash, asUINT memory_kib, asUINT iterations, asUINT parallelism) {
	apply_defaults(memory_kib, iterations, parallelism);
	asUINT stored_memory = 0, stored_iterations = 0, stored_parallelism = 0;
	if (!parse_encoded(encoded_hash, stored_memory, stored_iterations, stored_parallelism)) return true;
	return stored_memory < memory_kib || stored_iterations < iterations || stored_parallelism < parallelism;
}

std::string password_derive(const std::string& password, const std::string& salt, asUINT memory_kib, asUINT iterations, asUINT parallelism) {
	if (salt.length() < password_min_caller_salt_bytes || salt.length() > password_max_caller_salt_bytes) return "";
	if (!parameters_usable(memory_kib, iterations, parallelism)) return "";
	return derive_tag(password, salt, memory_kib, iterations, parallelism);
}

void RegisterScriptPassword(asIScriptEngine* engine) {
	engine->RegisterGlobalFunction(_O("string password_hash(const string&in password, uint memory_kib = 19456, uint iterations = 2, uint parallelism = 1)"), asFUNCTION(password_hash), asCALL_CDECL);
	engine->RegisterGlobalFunction(_O("bool password_verify(const string&in password, const string&in encoded_hash)"), asFUNCTION(password_verify), asCALL_CDECL);
	engine->RegisterGlobalFunction(_O("bool password_needs_rehash(const string&in encoded_hash, uint memory_kib = 19456, uint iterations = 2, uint parallelism = 1)"), asFUNCTION(password_needs_rehash), asCALL_CDECL);
	engine->RegisterGlobalFunction(_O("string password_derive(const string&in password, const string&in salt, uint memory_kib = 19456, uint iterations = 2, uint parallelism = 1)"), asFUNCTION(password_derive), asCALL_CDECL);
}
