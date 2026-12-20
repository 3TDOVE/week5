#pragma once

#include <string>

#include "armor_pose_core/pose_solver.hpp"

namespace armor_pose {

// 把 "~" 或 "~/..." 展开为 $HOME 下的路径；其它路径原样返回。
std::string expandUserPath(const std::string& path);

// 读取 camera.yml（顶层至少含 camera_matrix、distortion_coefficients、image_width、
// image_height）。这是解算库外的 I/O 辅助，不参与无状态解算。
bool loadCameraModel(const std::string& path,
                     CameraModel& camera,
                     std::string& error);

}  // namespace armor_pose
