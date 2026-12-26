#pragma once

// 单目 PnP 位姿解算：目标板系 -> 相机光学系。
//
// 物体系约定（与图像四角顺序一致）：
//   原点 = 目标板中心
//   x 轴 = 图像右方
//   y 轴 = 图像下方
//   z 轴 = 垂直板面向里（远离相机）
// 因此正对相机时 rvec 接近 0，z 轴与相机光轴大致同向。
// 目标板是 4 重旋转对称图形，绕板面法线的 90° 整数倍旋转在单帧图像上
// 不可区分；检测器用“图像左上角”作为第 0 点，保证画面内不跳变。

#include <array>
#include <string>
#include <vector>

#include <opencv2/core.hpp>

#include "target_board_pose/board_detector.hpp"
#include "target_board_pose/camera_model.hpp"

namespace target_board_pose {

struct BoardGeometry {
  double outer_size_m = 0.150;  // 外黑框边长
  double inner_size_m = 0.114;  // 内白框边长

  bool valid() const;
};

struct PosePrior {
  bool valid = false;
  cv::Vec3d rvec{0.0, 0.0, 0.0};
  cv::Vec3d tvec{0.0, 0.0, 0.0};
};

struct PoseResult {
  bool valid = false;
  cv::Vec3d rvec{0.0, 0.0, 0.0};  // Rodrigues 旋转向量
  cv::Vec3d tvec{0.0, 0.0, 0.0};  // 板中心在相机系下的位置，米
  double reproj_rms_px = 0.0;
  double reproj_max_px = 0.0;
  double distance_m = 0.0;
  double depth_m = 0.0;
  bool used_outer = false;
  bool used_inner = false;
  std::string model;  // "outer", "inner" 或 "outer+inner"
};

class PoseEstimator {
 public:
  PoseEstimator(const CameraModel& camera,
                const BoardGeometry& geometry,
                double max_reproj_rms_px = 3.0,
                bool use_inner_square = true);

  // prior 只在平面 PnP 的两个候选解都同样合理时用于保持时间连续，
  // 不会压制重投影误差明显更好的新解。
  PoseResult solve(const BoardDetection& detection,
                   const PosePrior* prior = nullptr) const;

  const CameraModel& camera() const { return camera_; }
  const BoardGeometry& geometry() const { return geometry_; }

 private:
  struct Solution {
    cv::Vec3d rvec{0.0, 0.0, 0.0};
    cv::Vec3d tvec{0.0, 0.0, 0.0};
    cv::Matx33d rotation{};
    double rms = 0.0;
    double max_error = 0.0;
  };

  std::vector<Solution> solvePnP(const std::vector<cv::Point3f>& object_points,
                                 const std::vector<cv::Point2f>& image_points,
                                 bool* ok) const;

  CameraModel camera_;
  BoardGeometry geometry_;
  double max_reproj_rms_px_ = 3.0;
  bool use_inner_square_ = true;
};

}  // namespace target_board_pose
