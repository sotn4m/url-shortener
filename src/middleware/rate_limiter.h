#pragma once

#include "Middleware.h"

#include <cstddef>

namespace shortener {

web::Middleware make_rate_limiter_middleware (
    std::size_t create_limit_per_minute,
    std::size_t redirect_limit_per_minute);

}  // namespace shortener
