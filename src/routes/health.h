#pragma once

#include "RestRouter.h"
#include "WorkPool.h"
#include "db/database.h"

#include <chrono>

namespace shortener {

void register_health_route (web::RestRouter& router,
                            Database& database,
                            web::WorkPool& work_pool,
                            std::chrono::steady_clock::time_point started_at);

}  // namespace shortener
