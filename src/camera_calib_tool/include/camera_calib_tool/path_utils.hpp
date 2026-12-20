#pragma once

#include <cstdlib>
#include <string>

namespace camera_calib {

inline std::string expandUserPath(const std::string& path) {
  if (path.empty() || path[0] != '~') return path;
  if (path.size() > 1 && path[1] != '/' && path[1] != '\\') return path;
  const char* home = std::getenv("HOME");
  if (!home) return path;
  return std::string(home) + path.substr(1);
}

}  // namespace camera_calib
