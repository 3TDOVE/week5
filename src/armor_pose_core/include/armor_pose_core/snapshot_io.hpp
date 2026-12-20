#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include <opencv2/core.hpp>

namespace armor_pose {

// 一条检测实例：颜色 + 四个原图像素点（0~3 顺序与第三讲检测消息一致）。
struct ArmorDetectionSnapshot {
  uint8_t color = 0;  // 0=红，1=蓝
  std::array<cv::Point2f, 4> corners{};
};

// 实时节点当时算出的位姿，仅用于离线复算时对照；不是解算输入。
struct LivePoseSnapshot {
  bool has_live = false;  // 快照里是否带有实时输出字段
  bool valid = false;
  bool published = false;
  cv::Vec3d rvec{0.0, 0.0, 0.0};
  cv::Vec3d tvec{0.0, 0.0, 0.0};
  double reproj_rms_px = 0.0;
};

// 一帧检测快照：输入（检测点 + 图像/header）和可选的实时输出。
struct DetectionSnapshot {
  uint32_t stamp_sec = 0;
  uint32_t stamp_nanosec = 0;
  std::string frame_id;
  std::string image_file;  // 相对快照文件目录，或绝对路径
  int image_width = 0;
  int image_height = 0;
  int rotate = 0;
  std::vector<ArmorDetectionSnapshot> armors;
  std::vector<LivePoseSnapshot> live_poses;  // 与 armors 一一对应
};

// 简单的行式文本格式，方便人工查看和 diff；不引入 yaml-cpp 依赖。
bool loadDetectionSnapshot(const std::string& path,
                           DetectionSnapshot& snapshot,
                           std::string& error);

bool saveDetectionSnapshot(const std::string& path,
                           const DetectionSnapshot& snapshot,
                           std::string& error);

}  // namespace armor_pose
