#pragma once

#include "RestRouter.h"
#include "WorkPool.h"
#include "db/url_repository.h"

#include <string>

namespace shortener {

void register_url_routes (web::RestRouter& router,
                          UrlRepository& repository,
                          web::WorkPool& work_pool,
                          const std::string& base_url);

}  // namespace shortener
