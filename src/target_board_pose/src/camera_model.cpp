#include "target_board_pose/camera_model.hpp"

#include <cmath>
#include <cstdlib>
#include <string>

#include <opencv2/core.hpp>

namespace target_board_pose {

bool CameraModel::valid() const {
  if (camera_matrix.empty() || camera_matrix.rows != 3 ||
      camera_matrix.cols != 3) {
    return false;
  }
  if (camera_matrix.at<double>(0, 0) <= 0.0 ||
      camera_matrix.at<double>(1, 1) <= 0.0) {
    return false;
  }
  if (std::abs(camera_matrix.at<double>(2, 2)) < 1e-12) {
    return false;
  }
  if (distortion_coeffs.empty()) {
    return false;
  }
  if (distortion_coeffs.rows != 1 && distortion_coeffs.cols != 1) {
    return false;
  }
  return cv::checkRange(camera_matrix) && cv::checkRange(distortion_coeffs);
}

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

  CameraModel loaded;
  fs["camera_matrix"] >> loaded.camera_matrix;
  fs["distortion_coefficients"] >> loaded.distortion_coeffs;
  fs["image_width"] >> loaded.image_width;
  fs["image_height"] >> loaded.image_height;
  if (!loaded.camera_matrix.empty()) {
    loaded.camera_matrix.convertTo(loaded.camera_matrix, CV_64F);
  }
  if (!loaded.distortion_coeffs.empty()) {
    loaded.distortion_coeffs.convertTo(loaded.distortion_coeffs, CV_64F);
  }
  if (!loaded.valid()) {
    error =
        "camera.yml 内容无效（需要 3x3 camera_matrix 和非空 "
        "distortion_coefficients）: " +
        expanded;
    return false;
  }

  camera = loaded;
  error.clear();
  return true;
}

}  // namespace target_board_pose
