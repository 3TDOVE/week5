#pragma once

// 相机模型与 camera.yml 读取。
// 本文件只依赖 OpenCV，不依赖 ROS 2，方便离线工具和节点共用。

#include <string>

#include <opencv2/core.hpp>

namespace target_board_pose {

struct CameraModel {
  cv::Mat camera_matrix;      // 3x3，内参 K
  cv::Mat distortion_coeffs;  // 1xN 或 Nx1，畸变系数 D
  int image_width = 0;
  int image_height = 0;

  bool valid() const;
};

std::string expandUserPath(const std::string& path);

// 读取 OpenCV FileStorage 格式的 camera.yml（仓库 config/camera.yml）。
bool loadCameraModel(const std::string& path,
                     CameraModel& camera,
                     std::string& error);

}  // namespace target_board_pose
