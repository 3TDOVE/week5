#pragma once

// 目标板检测核心：不依赖 ROS 2，只依赖 OpenCV。
//
// 目标板图案：黑框 + 内部白色方块 + 中心黑色圆。
// 算法先找“黑色区域”的四边形轮廓，再把四边形透视变换到规范正方形，
// 用中心/白色环/边缘环的平均亮度验证图案，并把候选分类为外黑框或内白框。

#include <array>
#include <vector>

#include <opencv2/core.hpp>

namespace target_board_pose {

enum class BoardPart { Outer, Inner };

struct DetectorParameters {
  double min_area_fraction = 0.0005;  // 相对整幅图像面积
  double max_area_fraction = 0.90;
  double min_contrast = 45.0;        // 白环 - 圆心 的最小灰度差
  double min_white_level = 90.0;     // 白环最低平均亮度
  double max_center_level = 130.0;   // 圆心最高平均亮度
  double approx_epsilon = 0.02;      // approxPolyDP 的相对周长误差
  double max_side_ratio = 2.0;       // 四边形最长边/最短边上限
  int canonical_size = 200;
  bool refine_corners = true;
  int refine_window = 5;
};

struct BoardDetection {
  bool found = false;
  BoardPart primary = BoardPart::Outer;

  bool has_outer = false;
  bool has_inner = false;

  // 四角顺序固定为：左上、右上、右下、左下（图像坐标，顺时针）。
  // 目标板本身是 4 重旋转对称的，因此这里的“左上”是图像左上，
  // 不是板上印制方向；这样排序可保证画面内不跳 90°。
  std::array<cv::Point2f, 4> outer{};
  std::array<cv::Point2f, 4> inner{};

  double outer_area_px = 0.0;
  double inner_area_px = 0.0;
  double outer_contrast = 0.0;
  double inner_contrast = 0.0;
};

// 把任意顺序的四个点整理为左上、右上、右下、左下。
std::array<cv::Point2f, 4> orderQuad(const std::vector<cv::Point2f>& points);

class BoardDetector {
 public:
  explicit BoardDetector(const DetectorParameters& parameters = {});

  const DetectorParameters& parameters() const { return params_; }

  // 输入 BGR 或灰度图。返回按图案验证通过的候选；无目标时 found=false。
  BoardDetection detect(const cv::Mat& image) const;

 private:
  struct Candidate {
    BoardPart part = BoardPart::Outer;
    std::array<cv::Point2f, 4> corners{};
    double area = 0.0;
    double contrast = 0.0;
  };

  bool classifyCandidate(const cv::Mat& gray,
                         const std::array<cv::Point2f, 4>& corners,
                         double area,
                         Candidate& candidate) const;

  void collectFromMask(const cv::Mat& gray,
                       const cv::Mat& mask,
                       std::vector<Candidate>& candidates) const;

  bool refineAndReorder(const cv::Mat& gray,
                        std::array<cv::Point2f, 4>& corners) const;

  DetectorParameters params_;
  cv::Mat center_mask_;
  cv::Mat dark_ring_mask_;
  cv::Mat annulus_mask_;
  cv::Mat edge_mask_;
};

}  // namespace target_board_pose
