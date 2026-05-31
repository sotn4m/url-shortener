cmake_minimum_required(VERSION 3.24)
project(url_shortener VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(URL_SHORTENER_BUILD_TESTS "Build test targets" ON)

find_package(Boost 1.81 REQUIRED CONFIG COMPONENTS headers)
find_package(SQLite3 REQUIRED)
if (NOT TARGET SQLite::SQLite3 AND TARGET SQLite3::SQLite3)
  add_library(SQLite::SQLite3 ALIAS SQLite3::SQLite3)
elseif (NOT TARGET SQLite3::SQLite3 AND TARGET SQLite::SQLite3)
  add_library(SQLite3::SQLite3 ALIAS SQLite::SQLite3)
endif()

set(HTTP_SERVER_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(HTTP_SERVER_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(HTTP_SERVER_INSTALL OFF CACHE BOOL "" FORCE)
add_subdirectory(libs/http-server)
add_subdirectory(libs/json)

add_library(url_shortener_lib
  src/app.cpp
  src/config.cpp
  src/core/short_code.cpp
  src/core/url_validator.cpp
  src/db/database.cpp
  src/db/migrations.cpp
  src/db/url_repository.cpp
  src/middleware/auth.cpp
  src/middleware/rate_limiter.cpp
  src/middleware/request_logger.cpp
  src/routes/health.cpp
  src/routes/redirect.cpp
  src/routes/urls.cpp
)

target_include_directories(url_shortener_lib PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(url_shortener_lib
  PUBLIC
    HttpServer::http-server
    Json::json
    SQLite3::SQLite3
    Boost::headers
)

add_executable(url-shortener src/main.cpp)
target_link_libraries(url-shortener PRIVATE url_shortener_lib)

if (URL_SHORTENER_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
