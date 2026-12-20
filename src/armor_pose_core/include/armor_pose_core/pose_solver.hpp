#pragma once

// 无状态单目位姿解算核心库：只依赖 OpenCV，不依赖 ROS 2。
// 输入：四个像素点 + 相机内参/畸变 + 装甲板实物尺寸
// 输出：物体系 O 到相机光学系 C 的旋转向量 rvec、平移向量 tvec、重投影误差
//
// 物体系约定（与第三讲检测消息的 0~3 点序对齐）：
//   原点 = 装甲板中心
//   x 轴 = 图像右方（从左灯条指向右灯条）
//   y 轴 = 图像下方（从灯条上端指向下端）
//   z 轴 = 垂直板面向里；正对相机时与相机光学系 Z 同向，因此 rvec ≈ 0
// 四个端点：
//   0 = 左灯条上端 (-w/2, -h/2, 0)
//   1 = 右灯条上端 (+w/2, -h/2, 0)
//   2 = 右灯条下端 (+w/2, +h/2, 0)
//   3 = 左灯条下端 (-w/2, +h/2, 0)
// 其中 w = 两灯条中心线间距，h = 单根灯条长度。

#include <array>
#include <string>
#include <vector>

#include <opencv2/core.hpp>

namespace armor_pose {

struct CameraModel {
  cv::Mat camera_matrix;      // 3x3，内参 K
  cv::Mat distortion_coeffs;  // 1xN 或 Nx1，畸变系数 D；允许为空（等价于无畸变）
  int image_width = 0;
  int image_height = 0;
};

struct ArmorGeometry {
  double light_spacing_m = 0.135;  // 两灯条中心线间距，米
  double light_length_m = 0.055;   // 单根灯条长度，米
};

struct PoseCandidate {
  cv::Vec3d rvec{0.0, 0.0, 0.0};  // Rodrigues 旋转向量，rad
  cv::Vec3d tvec{0.0, 0.0, 0.0};  // 物体系原点在相机系的位置，米
  double reproj_rms_px = 0.0;     // 四个端点重投影误差的 RMS，px
  double reproj_max_px = 0.0;     // 四个端点中最大的重投影误差，px
  std::array<cv::Point2f, 4> reproj_points{};
  double depth_m = 0.0;     // tvec.z：光轴方向深度
  double distance_m = 0.0;  // ||tvec||：光心到装甲板中心的欧氏距离
};

// 检查相机模型是否可用于解算。
bool validateCameraModel(const CameraModel& camera, std::string* error = nullptr);

// 生成上述约定的四个物点（单位：米）。
std::array<cv::Point3f, 4> armorObjectPoints(const ArmorGeometry& geometry);

// 返回所有通过“所有点都在相机前方”检查的候选解，按重投影 RMS 从小到大排序。
// 对平面四点目标，IPPE 可能给出两个都说得通的姿态；调用方可以据此判断歧义。
std::vector<PoseCandidate> solveArmorPoseCandidates(
    const std::array<cv::Point2f, 4>& image_points,
    const CameraModel& camera,
    const ArmorGeometry& geometry,
    std::string* error = nullptr);

// 取 RMS 最小的候选解；无可用解时返回 false。
bool solveArmorPose(const std::array<cv::Point2f, 4>& image_points,
                    const CameraModel& camera,
                    const ArmorGeometry& geometry,
                    PoseCandidate& best,
                    std::string& error);

}  // namespace armor_pose
