/* internet.h - header containing registration function for PocoNet wrapper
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

namespace Poco { namespace Net { class SecureStreamSocket; } }

void RegisterInternet(asIScriptEngine* engine);

// Checks that the certificate a TLS connection presented was issued for the host it was asked for, using the same rule
// as the https client: a wildcard covers one label. Returns true when it matches, or when verification is switched off
// with ssl_verify_certificates; otherwise returns false and puts the reason in error. Used by the TLS paths the engine
// builds itself rather than by Poco, so the name check is not left to Poco's wildcard matching.
bool nvgt_verify_peer_certificate(const std::string& host, Poco::Net::SecureStreamSocket& socket, std::string& error);
