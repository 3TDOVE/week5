#pragma once

#include <string>
#include <vector>

#include <opencv2/calib3d.hpp>
#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>

namespace camera_calib {

// 按第三讲检测节点的 rotate 约定旋转图像：0=不转，1=顺 90°，2=180°，3=逆 90°。
inline bool rotateImage(const cv::Mat& input, int rotate, cv::Mat& output) {
  if (input.empty()) return false;
  switch (rotate) {
    case 0:
      output = input.clone();
      return true;
    case 1:
      cv::rotate(input, output, cv::ROTATE_90_CLOCKWISE);
      return true;
    case 2:
      cv::rotate(input, output, cv::ROTATE_180);
      return true;
    case 3:
      cv::rotate(input, output, cv::ROTATE_90_COUNTERCLOCKWISE);
      return true;
    default:
      return false;
  }
}

// 检测 9x6 内角点。accurate=true 用 SB 算法，适合离线标定；
// accurate=false 用带 FAST_CHECK 的经典算法，适合实时预览。
inline bool findChessboard(const cv::Mat& gray,
                           const cv::Size& pattern,
                           std::vector<cv::Point2f>& corners,
                           bool accurate) {
  corners.clear();
  if (gray.empty()) return false;

  if (accurate) {
    const int flags =
        cv::CALIB_CB_EXHAUSTIVE | cv::CALIB_CB_ACCURACY;
    if (cv::findChessboardCornersSB(gray, pattern, corners, flags)) {
      return true;
    }
  }

  int flags = cv::CALIB_CB_ADAPTIVE_THRESH | cv::CALIB_CB_NORMALIZE_IMAGE;
  if (!accurate) flags |= cv::CALIB_CB_FAST_CHECK;
  const bool found = cv::findChessboardCorners(gray, pattern, corners, flags);
  if (!found) return false;

  cv::cornerSubPix(gray, corners, cv::Size(11, 11), cv::Size(-1, -1),
                   cv::TermCriteria(cv::TermCriteria::EPS +
                                        cv::TermCriteria::MAX_ITER,
                                    30, 0.01));
  return true;
}

// 棋盘格内角点的物体系坐标（z=0），方格边长单位与 square_size 一致。
inline std::vector<cv::Point3f> boardObjectPoints(const cv::Size& pattern,
                                                  double square_size) {
  std::vector<cv::Point3f> points;
  points.reserve(static_cast<std::size_t>(pattern.area()));
  for (int row = 0; row < pattern.height; ++row) {
    for (int col = 0; col < pattern.width; ++col) {
      points.emplace_back(static_cast<float>(col * square_size),
                          static_cast<float>(row * square_size), 0.0f);
    }
  }
  return points;
}

}  // namespace camera_calib
