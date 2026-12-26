#include "target_board_pose/board_detector.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <string>
#include <vector>

#include <opencv2/imgproc.hpp>

namespace target_board_pose {

namespace {

cv::Mat makeNormalizedMask(int size,
                           const std::function<bool(double, double)>& predicate) {
  cv::Mat mask = cv::Mat::zeros(size, size, CV_8U);
  const double half = (size - 1) / 2.0;
  for (int y = 0; y < size; ++y) {
    for (int x = 0; x < size; ++x) {
      const double nx = (x - half) / half;
      const double ny = (y - half) / half;
      if (predicate(nx, ny)) {
        mask.at<unsigned char>(y, x) = 255;
      }
    }
  }
  return mask;
}

double sideLength(const cv::Point2f& a, const cv::Point2f& b) {
  return cv::norm(a - b);
}

}  // namespace

std::array<cv::Point2f, 4> orderQuad(const std::vector<cv::Point2f>& points) {
  CV_Assert(points.size() == 4);
  cv::Point2f center(0.0f, 0.0f);
  for (const auto& p : points) center += p;
  center *= 0.25f;

  std::vector<cv::Point2f> sorted = points;
  std::sort(sorted.begin(), sorted.end(),
            [center](const cv::Point2f& a, const cv::Point2f& b) {
              const double aa =
                  std::atan2(static_cast<double>(a.y - center.y),
                             static_cast<double>(a.x - center.x));
              const double ab =
                  std::atan2(static_cast<double>(b.y - center.y),
                             static_cast<double>(b.x - center.x));
              return aa < ab;
            });

  // atan2 在图像坐标系（y 向下）中按顺时针递增。把最靠左上的点转到首位。
  std::size_t first = 0;
  float best_sum = sorted[0].x + sorted[0].y;
  for (std::size_t i = 1; i < sorted.size(); ++i) {
    const float sum = sorted[i].x + sorted[i].y;
    if (sum < best_sum) {
      best_sum = sum;
      first = i;
    }
  }

  std::array<cv::Point2f, 4> ordered{};
  for (std::size_t i = 0; i < 4; ++i) {
    ordered[i] = sorted[(first + i) % 4];
  }
  return ordered;
}

BoardDetector::BoardDetector(const DetectorParameters& parameters)
    : params_(parameters) {
  const int n = std::max(32, params_.canonical_size);
  params_.canonical_size = n;
  center_mask_ = makeNormalizedMask(n, [](double x, double y) {
    return x * x + y * y <= 0.20 * 0.20;
  });
  // 中心黑圆相对于外黑框的半径约 0.32，相对于内白框约 0.42。
  // 这里要求 r=0.22~0.28 仍然是黑的：可以排除“外框被背景大方块冒充”
  // 这类候选（它们中心黑圆相对于候选框会太小）。
  dark_ring_mask_ = makeNormalizedMask(n, [](double x, double y) {
    const double r2 = x * x + y * y;
    return r2 >= 0.22 * 0.22 && r2 <= 0.28 * 0.28;
  });
  annulus_mask_ = makeNormalizedMask(n, [](double x, double y) {
    const double r2 = x * x + y * y;
    return r2 >= 0.38 * 0.38 && r2 <= 0.52 * 0.52;
  });
  edge_mask_ = makeNormalizedMask(n, [](double x, double y) {
    const double r = std::sqrt(x * x + y * y);
    if (r < 0.82 || r > 0.94) return false;
    return std::abs(x) < 0.08 || std::abs(y) < 0.08;
  });
}

bool BoardDetector::refineAndReorder(
    const cv::Mat& gray,
    std::array<cv::Point2f, 4>& corners) const {
  std::vector<cv::Point2f> points(corners.begin(), corners.end());
  if (params_.refine_corners) {
    const int window = std::max(2, params_.refine_window);
    try {
      cv::cornerSubPix(
          gray, points, cv::Size(window, window), cv::Size(-1, -1),
          cv::TermCriteria(cv::TermCriteria::EPS + cv::TermCriteria::COUNT, 30,
                           0.01));
    } catch (const cv::Exception&) {
      // 角点太靠近图像边界时 cornerSubPix 可能失败，保留原整像素角点。
    }
  }
  corners = orderQuad(points);
  for (const auto& p : corners) {
    if (!std::isfinite(p.x) || !std::isfinite(p.y)) return false;
  }
  return true;
}

bool BoardDetector::classifyCandidate(
    const cv::Mat& gray,
    const std::array<cv::Point2f, 4>& corners,
    double area,
    Candidate& candidate) const {
  const int n = params_.canonical_size;
  const cv::Point2f destination[4] = {
      cv::Point2f(0.0f, 0.0f),
      cv::Point2f(static_cast<float>(n - 1), 0.0f),
      cv::Point2f(static_cast<float>(n - 1), static_cast<float>(n - 1)),
      cv::Point2f(0.0f, static_cast<float>(n - 1))};
  std::vector<cv::Point2f> source(corners.begin(), corners.end());
  std::vector<cv::Point2f> destination_points(destination, destination + 4);
  cv::Mat homography =
      cv::getPerspectiveTransform(source, destination_points);
  cv::Mat warped;
  cv::warpPerspective(gray, warped, homography, cv::Size(n, n),
                      cv::INTER_LINEAR, cv::BORDER_CONSTANT, cv::Scalar(0));

  const double center_mean = cv::mean(warped, center_mask_)[0];
  const double dark_ring_mean = cv::mean(warped, dark_ring_mask_)[0];
  const double white_mean = cv::mean(warped, annulus_mask_)[0];
  const double edge_mean = cv::mean(warped, edge_mask_)[0];

  const double contrast = white_mean - center_mean;
  if (contrast < params_.min_contrast) return false;
  if (white_mean < params_.min_white_level) return false;
  if (center_mean > params_.max_center_level) return false;
  if (dark_ring_mean > params_.max_center_level) return false;

  candidate.part = edge_mean < 0.5 * (center_mean + white_mean)
                       ? BoardPart::Outer
                       : BoardPart::Inner;
  candidate.corners = corners;
  candidate.area = area;
  candidate.contrast = contrast;
  return true;
}

void BoardDetector::collectFromMask(const cv::Mat& gray,
                                    const cv::Mat& mask,
                                    std::vector<Candidate>& candidates) const {
  std::vector<std::vector<cv::Point>> contours;
  cv::findContours(mask, contours, cv::RETR_TREE, cv::CHAIN_APPROX_SIMPLE);

  const double image_area =
      static_cast<double>(gray.rows) * static_cast<double>(gray.cols);
  const double min_area = params_.min_area_fraction * image_area;
  const double max_area = params_.max_area_fraction * image_area;

  for (const auto& contour : contours) {
    if (contour.size() < 4) continue;
    const double area = cv::contourArea(contour);
    if (!(area >= min_area) || !(area <= max_area)) continue;

    const double perimeter = cv::arcLength(contour, true);
    if (!(perimeter > 1.0)) continue;
    std::vector<cv::Point> approx;
    cv::approxPolyDP(contour, approx, params_.approx_epsilon * perimeter, true);
    if (approx.size() != 4 || !cv::isContourConvex(approx)) continue;

    std::vector<cv::Point2f> points;
    points.reserve(4);
    for (const auto& p : approx) {
      points.emplace_back(static_cast<float>(p.x), static_cast<float>(p.y));
    }
    const auto ordered = orderQuad(points);

    double min_side = std::numeric_limits<double>::max();
    double max_side = 0.0;
    for (std::size_t i = 0; i < 4; ++i) {
      const double side =
          sideLength(ordered[i], ordered[(i + 1) % 4]);
      min_side = std::min(min_side, side);
      max_side = std::max(max_side, side);
    }
    if (min_side < 8.0) continue;
    if (max_side / min_side > params_.max_side_ratio) continue;

    Candidate candidate;
    if (!classifyCandidate(gray, ordered, area, candidate)) continue;
    candidates.push_back(candidate);
  }
}

BoardDetection BoardDetector::detect(const cv::Mat& image) const {
  BoardDetection detection;
  if (image.empty()) return detection;
  cv::Mat gray;
  if (image.channels() == 3) {
    cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);
  } else if (image.channels() == 1) {
    gray = image;
  } else if (image.channels() == 4) {
    cv::cvtColor(image, gray, cv::COLOR_BGRA2GRAY);
  } else {
    return detection;
  }

  std::vector<Candidate> candidates;
  candidates.reserve(8);

  // 主阈值：Otsu。绝大多数高对比黑白目标板都能在这一次里直接找到外框。
  cv::Mat otsu_mask;
  cv::threshold(gray, otsu_mask, 0, 255,
                cv::THRESH_BINARY_INV + cv::THRESH_OTSU);
  collectFromMask(gray, otsu_mask, candidates);

  const auto hasOuter = [&candidates]() {
    return std::any_of(candidates.begin(), candidates.end(),
                       [](const Candidate& c) {
                         return c.part == BoardPart::Outer;
                       });
  };

  // 如果 Otsu 只找到内白框（例如外框与深色背景粘连），再试几个固定阈值，
  // 争取找到完整外框；这些兜底只在需要时运行，不影响常用路径速度。
  if (!hasOuter()) {
    for (const double threshold : {70.0, 100.0, 130.0}) {
      cv::Mat mask;
      cv::threshold(gray, mask, threshold, 255, cv::THRESH_BINARY_INV);
      collectFromMask(gray, mask, candidates);
      if (hasOuter()) break;
    }
  }

  if (candidates.empty()) {
    // 最后兜底：不均匀光照/阴影。自适应阈值只在前面所有手段都失败时使用。
    cv::Mat adaptive;
    const int block = std::max(21, (std::min(gray.rows, gray.cols) / 20) | 1);
    cv::adaptiveThreshold(gray, adaptive, 255, cv::ADAPTIVE_THRESH_GAUSSIAN_C,
                          cv::THRESH_BINARY_INV, block, 10);
    collectFromMask(gray, adaptive, candidates);
  }

  std::vector<Candidate> outers;
  std::vector<Candidate> inners;
  for (const auto& candidate : candidates) {
    if (candidate.part == BoardPart::Outer) {
      outers.push_back(candidate);
    } else {
      inners.push_back(candidate);
    }
  }

  const auto largest = [](const std::vector<Candidate>& list) {
    return std::max_element(
        list.begin(), list.end(),
        [](const Candidate& a, const Candidate& b) { return a.area < b.area; });
  };

  Candidate outer;
  Candidate inner;
  bool have_outer = false;
  bool have_inner = false;

  if (!outers.empty()) {
    outer = *largest(outers);
    have_outer = true;
    const std::vector<cv::Point2f> outer_points(outer.corners.begin(),
                                                outer.corners.end());
    std::vector<cv::Point2f> outer_poly;
    outer_poly.reserve(4);
    for (const auto& p : outer_points) outer_poly.push_back(p);

    std::vector<Candidate> inside;
    for (const auto& candidate : inners) {
      bool contains_all = true;
      for (const auto& p : candidate.corners) {
        if (cv::pointPolygonTest(outer_poly, p, false) <= 0.0) {
          contains_all = false;
          break;
        }
      }
      if (contains_all) inside.push_back(candidate);
    }
    if (!inside.empty()) {
      inner = *largest(inside);
      have_inner = true;
    }
  } else if (!inners.empty()) {
    inner = *largest(inners);
    have_inner = true;
  }

  if (!have_outer && !have_inner) return detection;

  if (have_outer) {
    if (!refineAndReorder(gray, outer.corners)) have_outer = false;
  }
  if (have_inner) {
    if (!refineAndReorder(gray, inner.corners)) have_inner = false;
  }
  if (!have_outer && !have_inner) return detection;

  // cornerSubPix 后重新确认内框是否仍在外框内。
  if (have_outer && have_inner) {
    const std::vector<cv::Point2f> outer_poly(outer.corners.begin(),
                                              outer.corners.end());
    for (const auto& p : inner.corners) {
      if (cv::pointPolygonTest(outer_poly, p, false) <= 0.0) {
        have_inner = false;
        break;
      }
    }
  }

  detection.found = true;
  detection.has_outer = have_outer;
  detection.has_inner = have_inner;
  detection.primary = have_outer ? BoardPart::Outer : BoardPart::Inner;
  if (have_outer) {
    detection.outer = outer.corners;
    detection.outer_area_px = outer.area;
    detection.outer_contrast = outer.contrast;
  }
  if (have_inner) {
    detection.inner = inner.corners;
    detection.inner_area_px = inner.area;
    detection.inner_contrast = inner.contrast;
  }
  return detection;
}

}  // namespace target_board_pose
