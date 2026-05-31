#pragma once

#include "Middleware.h"

#include <string>

namespace shortener {

web::Middleware make_auth_middleware (std::string api_key);

}  // namespace shortener
