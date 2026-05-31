#pragma once

#include "RestRouter.h"
#include "WorkPool.h"
#include "db/url_repository.h"

namespace shortener {

void register_redirect_route (web::RestRouter& router,
                              UrlRepository& repository,
                              web::WorkPool& work_pool);

}  // namespace shortener
