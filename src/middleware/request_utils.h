#pragma once

#include <boost/beast/http.hpp>

#include <string>

namespace shortener {

inline std::string extract_path (
    const boost::beast::http::request<boost::beast::http::string_body>&
        request) {
  std::string target {request.target ()};
  const auto query_pos = target.find ('?');
  if (query_pos != std::string::npos) {
    target.resize (query_pos);
  }
  return target;
}

}  // namespace shortener
