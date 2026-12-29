/* password.h - password hashing and verification header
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

#pragma once

#include <string>
#include <angelscript.h>

// Argon2id password hashing. password_hash() makes a new salt and returns the whole hash as one
// text string carrying its parameters; password_verify() reads those parameters back out of the
// string, so a hash made with older parameters keeps verifying after the defaults are raised.
// A parameter passed as 0 means "use the default", so password_hash(password, 65536) raises only
// the memory cost. Both return "" / false rather than throwing when something is out of range.
std::string password_hash(const std::string& password, asUINT memory_kib = 0, asUINT iterations = 0, asUINT parallelism = 0);
bool password_verify(const std::string& password, const std::string& encoded_hash);

// True when encoded_hash was not produced by password_hash() or was made with parameters below the
// ones asked for, which is the signal to rehash the password next time it is supplied. An
// unreadable string counts as needing a rehash.
// For challenge-response protocols, where both ends must arrive at the same value from the password
// and a salt the server sends. Returns the raw 32 byte tag, not a hash string, and is deterministic
// for the same password, salt and parameters. This is not the storage path: its result must never be
// stored, because it is the value the two ends prove knowledge of rather than a hash of the password.
// Use password_hash() and password_verify() for anything kept in an accounts file.
std::string password_derive(const std::string& password, const std::string& salt, asUINT memory_kib = 0, asUINT iterations = 0, asUINT parallelism = 0);

bool password_needs_rehash(const std::string& encoded_hash, asUINT memory_kib = 0, asUINT iterations = 0, asUINT parallelism = 0);

void RegisterScriptPassword(asIScriptEngine* engine);
