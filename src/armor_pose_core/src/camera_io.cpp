#include "armor_pose_core/camera_io.hpp"

#include <cstdlib>
#include <string>

#include <opencv2/core.hpp>

namespace armor_pose {

std::string expandUserPath(const std::string& path) {
  if (path.empty() || path[0] != '~') return path;
  if (path.size() > 1 && path[1] != '/' && path[1] != '\\') return path;
  const char* home = std::getenv("HOME");
  if (!home) return path;
  return std::string(home) + path.substr(1);
}

bool loadCameraModel(const std::string& path,
                     CameraModel& camera,
                     std::string& error) {
  const std::string expanded = expandUserPath(path);
  cv::FileStorage fs;
  try {
    fs.open(expanded, cv::FileStorage::READ);
  } catch (const cv::Exception& e) {
    error = "打开 camera.yml 失败: " + std::string(e.what());
    return false;
  }
  if (!fs.isOpened()) {
    error = "打开 camera.yml 失败: " + expanded;
    return false;
  }

  camera = CameraModel{};
  fs["camera_matrix"] >> camera.camera_matrix;
  fs["distortion_coefficients"] >> camera.distortion_coeffs;
  fs["image_width"] >> camera.image_width;
  fs["image_height"] >> camera.image_height;

  if (camera.camera_matrix.empty()) {
    error = "camera.yml 缺少 camera_matrix";
    return false;
  }
  if (camera.distortion_coeffs.empty()) {
    error = "camera.yml 缺少 distortion_coefficients";
    return false;
  }

  camera.camera_matrix.convertTo(camera.camera_matrix, CV_64F);
  camera.distortion_coeffs.convertTo(camera.distortion_coeffs, CV_64F);

  std::string validate_error;
  if (!validateCameraModel(camera, &validate_error)) {
    error = "camera.yml 内容无效: " + validate_error;
    return false;
  }
  error.clear();
  return true;
}

}  // namespace armor_pose
