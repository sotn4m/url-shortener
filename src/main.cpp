#include "app.h"
#include "config.h"

#include <exception>
#include <iostream>

int main () {
  try {
    auto config = shortener::load_config_from_env ();
    shortener::App app {std::move (config)};
    return app.run ();
  } catch (const std::exception& exception) {
    std::cerr << "Fatal error: " << exception.what () << std::endl;
    return 1;
  }
}
