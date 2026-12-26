#pragma once

#include <string>

#include <opencv2/core.hpp>

#include "target_board_pose/board_detector.hpp"
#include "target_board_pose/camera_model.hpp"
#include "target_board_pose/pose_estimator.hpp"

namespace target_board_pose {

// 在 BGR 图上画出检测到的内外框、四角、重投影坐标轴和文字。
// 仅用于调试/验收展示，不参与解算。
cv::Mat renderDebugImage(const cv::Mat& image,
                         const BoardDetection& detection,
                         const PoseResult& pose,
                         const CameraModel& camera,
                         const BoardGeometry& geometry,
                         const std::string& note = {});

}  // namespace target_board_pose
