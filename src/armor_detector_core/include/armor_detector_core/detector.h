#ifndef ARMOR_DETECTOR_CORE_DETECTOR_H
#define ARMOR_DETECTOR_CORE_DETECTOR_H

#include <opencv2/opencv.hpp>
#include <vector>

#include "armor_detector_core/params.h"

namespace armor_detector {

// 目标颜色：只有红/蓝两种（作业只要求这两色）
enum class ArmorColor { RED = 0, BLUE = 1 };

// 一个检测目标 = 4 个角点（浮点像素坐标）+ 颜色
struct ArmorTarget {
  ArmorColor color = ArmorColor::RED;
  // 长度恰为 4。顺序语义（写进 README，验收会问）：
  //   0 = 左上（左灯条上端）  1 = 右上（右灯条上端）
  //   2 = 右下（右灯条下端）  3 = 左下（左灯条下端）
  // 以图像坐标为基准，任何姿态下都可唯一确定。
  std::vector<cv::Point2f> corners;
};

// 各级统计：用于填"逐级通过表"（每一级处理后剩多少候选）
struct StageStats {
  int red_mask_cc = 0;   // L2 红掩码连通域数（开运算后）
  int blue_mask_cc = 0;  // L2 蓝掩码连通域数（开运算后）
  int bars = 0;          // L4 灯条候选数
  int pairs = 0;         // L5 配对候选数（几何）
  int digit_passed = 0;  // L6 末级判别通过数（数字证据）
  int targets = 0;       // L7 最终目标数
};

// 核心检测函数（无状态）：
//   输入：图像（只读）+ 参数（只读）
//   输出：0 个或多个目标；同样的输入永远产生同样的输出
// stats 可选：不为空时填入各级计数。
std::vector<ArmorTarget> detect(const cv::Mat& img, const DetectParams& params,
                                StageStats* stats = nullptr);

}  // namespace armor_detector

#endif  // ARMOR_DETECTOR_CORE_DETECTOR_H
