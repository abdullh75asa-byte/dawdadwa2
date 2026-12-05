#pragma once
#pragma once
#include <string>
struct AuthResult { bool ok; std::string user; int days; std::string err; };
AuthResult Auth(const std::string& key);