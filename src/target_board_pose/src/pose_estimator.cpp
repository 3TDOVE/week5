#include "target_board_pose/pose_estimator.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
#include <vector>

#include <opencv2/calib3d.hpp>
#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>

namespace target_board_pose {

namespace {

cv::Mat toMatrix(const cv::Vec3d& rvec) {
  cv::Mat rvec_matrix = (cv::Mat_<double>(3, 1) << rvec[0], rvec[1], rvec[2]);
  cv::Mat rotation;
  cv::Rodrigues(rvec_matrix, rotation);
  return rotation;
}

double rotationDifference(const cv::Matx33d& a, const cv::Matx33d& b) {
  const cv::Matx33d relative = a.t() * b;
  double trace = relative(0, 0) + relative(1, 1) + relative(2, 2);
  trace = std::max(-1.0, std::min(1.0, (trace - 1.0) * 0.5));
  return std::acos(trace);
}

bool allPointsInFront(const std::vector<cv::Point3f>& object_points,
                      const cv::Matx33d& rotation,
                      const cv::Vec3d& tvec) {
  for (const auto& point : object_points) {
    const double z = rotation(2, 0) * point.x +
                     rotation(2, 1) * point.y +
                     rotation(2, 2) * point.z + tvec[2];
    if (!(z > 1e-6)) return false;
  }
  return true;
}

cv::Matx33d toMatx33d(const cv::Mat& input) {
  cv::Mat converted;
  input.convertTo(converted, CV_64F);
  return cv::Matx33d(converted.at<double>(0, 0), converted.at<double>(0, 1),
                     converted.at<double>(0, 2), converted.at<double>(1, 0),
                     converted.at<double>(1, 1), converted.at<double>(1, 2),
                     converted.at<double>(2, 0), converted.at<double>(2, 1),
                     converted.at<double>(2, 2));
}

bool alignInnerToOuter(const BoardDetection& detection,
                       double ratio,
                       std::array<cv::Point2f, 4>& ordered_inner) {
  std::vector<cv::Point2f> outer(detection.outer.begin(),
                                 detection.outer.end());
  std::vector<cv::Point2f> canonical_outer = {
      cv::Point2f(-1.0f, -1.0f), cv::Point2f(1.0f, -1.0f),
      cv::Point2f(1.0f, 1.0f), cv::Point2f(-1.0f, 1.0f)};
  cv::Mat homography =
      cv::getPerspectiveTransform(outer, canonical_outer);

  std::vector<cv::Point2f> inner(detection.inner.begin(),
                                 detection.inner.end());
  std::vector<cv::Point2f> mapped;
  cv::perspectiveTransform(inner, mapped, homography);

  const std::array<cv::Point2f, 4> expected = {
      cv::Point2f(static_cast<float>(-ratio), static_cast<float>(-ratio)),
      cv::Point2f(static_cast<float>(ratio), static_cast<float>(-ratio)),
      cv::Point2f(static_cast<float>(ratio), static_cast<float>(ratio)),
      cv::Point2f(static_cast<float>(-ratio), static_cast<float>(ratio))};

  std::array<int, 4> assignment = {-1, -1, -1, -1};
  std::array<bool, 4> used = {false, false, false, false};
  for (std::size_t i = 0; i < mapped.size(); ++i) {
    int best = -1;
    double best_distance = std::numeric_limits<double>::max();
    for (std::size_t j = 0; j < expected.size(); ++j) {
      if (used[j]) continue;
      const double distance = cv::norm(mapped[i] - expected[j]);
      if (distance < best_distance) {
        best_distance = distance;
        best = static_cast<int>(j);
      }
    }
    // 透视投影下同心缩放方块应精确落在 ±ratio 处，留 0.15 的余量。
    if (best < 0 || best_distance > 0.15) return false;
    assignment[best] = static_cast<int>(i);
    used[best] = true;
  }
  for (int index : assignment) {
    if (index < 0) return false;
  }
  for (std::size_t i = 0; i < 4; ++i) {
    ordered_inner[i] = detection.inner[static_cast<std::size_t>(assignment[i])];
  }
  return true;
}

}  // namespace

bool BoardGeometry::valid() const {
  return outer_size_m > 0.0 && inner_size_m > 0.0 &&
         std::isfinite(outer_size_m) && std::isfinite(inner_size_m) &&
         inner_size_m < outer_size_m;
}

PoseEstimator::PoseEstimator(const CameraModel& camera,
                             const BoardGeometry& geometry,
                             double max_reproj_rms_px,
                             bool use_inner_square)
    : camera_(camera),
      geometry_(geometry),
      max_reproj_rms_px_(max_reproj_rms_px),
      use_inner_square_(use_inner_square) {}

std::vector<PoseEstimator::Solution> PoseEstimator::solvePnP(
    const std::vector<cv::Point3f>& object_points,
    const std::vector<cv::Point2f>& image_points,
    bool* ok) const {
  if (ok) *ok = false;
  std::vector<Solution> solutions;
  if (object_points.size() < 4 ||
      object_points.size() != image_points.size()) {
    return solutions;
  }

  std::vector<cv::Mat> rvecs;
  std::vector<cv::Mat> tvecs;
  int count = 0;
  try {
    count = cv::solvePnPGeneric(object_points, image_points,
                                camera_.camera_matrix,
                                camera_.distortion_coeffs, rvecs, tvecs, false,
                                cv::SOLVEPNP_IPPE);
  } catch (const cv::Exception&) {
    count = 0;
  }
  if (count <= 0) {
    try {
      count = cv::solvePnPGeneric(object_points, image_points,
                                  camera_.camera_matrix,
                                  camera_.distortion_coeffs, rvecs, tvecs,
                                  false, cv::SOLVEPNP_ITERATIVE);
    } catch (const cv::Exception&) {
      count = 0;
    }
  }

  for (int i = 0; i < count; ++i) {
    cv::Vec3d rvec;
    cv::Vec3d tvec;
    if (rvecs[static_cast<std::size_t>(i)].total() != 3 ||
        tvecs[static_cast<std::size_t>(i)].total() != 3) {
      continue;
    }
    cv::Mat rmat = rvecs[static_cast<std::size_t>(i)].reshape(1, 1);
    cv::Mat tmat = tvecs[static_cast<std::size_t>(i)].reshape(1, 1);
    rvec = cv::Vec3d(rmat.at<double>(0), rmat.at<double>(1),
                     rmat.at<double>(2));
    tvec = cv::Vec3d(tmat.at<double>(0), tmat.at<double>(1),
                     tmat.at<double>(2));
    if (!std::isfinite(rvec[0]) || !std::isfinite(rvec[1]) ||
        !std::isfinite(rvec[2]) || !std::isfinite(tvec[0]) ||
        !std::isfinite(tvec[1]) || !std::isfinite(tvec[2]) ||
        tvec[2] <= 0.0) {
      continue;
    }

    const cv::Matx33d rotation =
        toMatx33d(toMatrix(rvec));
    if (!allPointsInFront(object_points, rotation, tvec)) continue;
    // 板面正法线（物体系 z，指向板内）应指向相机到目标的方向，
    // 排除镜像解 / 从背面看到的解。
    const cv::Vec3d normal(rotation(0, 2), rotation(1, 2), rotation(2, 2));
    if (normal.dot(tvec) <= 0.0) continue;

    std::vector<cv::Point2f> reprojected;
    try {
      cv::projectPoints(object_points, rvec, tvec, camera_.camera_matrix,
                        camera_.distortion_coeffs, reprojected);
    } catch (const cv::Exception&) {
      continue;
    }
    double squared_sum = 0.0;
    double max_error = 0.0;
    for (std::size_t p = 0; p < reprojected.size(); ++p) {
      const double error = cv::norm(reprojected[p] - image_points[p]);
      squared_sum += error * error;
      max_error = std::max(max_error, error);
    }
    Solution solution;
    solution.rvec = rvec;
    solution.tvec = tvec;
    solution.rotation = rotation;
    solution.rms =
        std::sqrt(squared_sum / static_cast<double>(reprojected.size()));
    solution.max_error = max_error;
    solutions.push_back(solution);
  }

  if (!solutions.empty() && ok) *ok = true;
  return solutions;
}

PoseResult PoseEstimator::solve(const BoardDetection& detection,
                                const PosePrior* prior) const {
  PoseResult result;
  if (!detection.found || !camera_.valid() || !geometry_.valid()) {
    return result;
  }

  std::vector<cv::Point3f> object_points;
  std::vector<cv::Point2f> image_points;
  const cv::Point3f outer_corners[4] = {
      cv::Point3f(static_cast<float>(-geometry_.outer_size_m / 2.0),
                  static_cast<float>(-geometry_.outer_size_m / 2.0), 0.0f),
      cv::Point3f(static_cast<float>(geometry_.outer_size_m / 2.0),
                  static_cast<float>(-geometry_.outer_size_m / 2.0), 0.0f),
      cv::Point3f(static_cast<float>(geometry_.outer_size_m / 2.0),
                  static_cast<float>(geometry_.outer_size_m / 2.0), 0.0f),
      cv::Point3f(static_cast<float>(-geometry_.outer_size_m / 2.0),
                  static_cast<float>(geometry_.outer_size_m / 2.0), 0.0f)};
  const cv::Point3f inner_corners[4] = {
      cv::Point3f(static_cast<float>(-geometry_.inner_size_m / 2.0),
                  static_cast<float>(-geometry_.inner_size_m / 2.0), 0.0f),
      cv::Point3f(static_cast<float>(geometry_.inner_size_m / 2.0),
                  static_cast<float>(-geometry_.inner_size_m / 2.0), 0.0f),
      cv::Point3f(static_cast<float>(geometry_.inner_size_m / 2.0),
                  static_cast<float>(geometry_.inner_size_m / 2.0), 0.0f),
      cv::Point3f(static_cast<float>(-geometry_.inner_size_m / 2.0),
                  static_cast<float>(geometry_.inner_size_m / 2.0), 0.0f)};

  const bool use_outer = detection.has_outer;
  std::array<cv::Point2f, 4> inner_corners_image = detection.inner;
  bool use_inner = use_inner_square_ && detection.has_inner;
  if (use_inner && use_outer) {
    const double ratio = geometry_.inner_size_m / geometry_.outer_size_m;
    use_inner = alignInnerToOuter(detection, ratio, inner_corners_image);
  }

  if (use_outer) {
    object_points.insert(object_points.end(), outer_corners, outer_corners + 4);
    image_points.insert(image_points.end(), detection.outer.begin(),
                        detection.outer.end());
  }
  if (use_inner) {
    object_points.insert(object_points.end(), inner_corners, inner_corners + 4);
    image_points.insert(image_points.end(), inner_corners_image.begin(),
                        inner_corners_image.end());
  }
  if (object_points.size() < 4) return result;

  bool pnp_ok = false;
  auto solutions = solvePnP(object_points, image_points, &pnp_ok);
  if (!pnp_ok || solutions.empty()) return result;

  auto best_it = std::min_element(
      solutions.begin(), solutions.end(),
      [](const Solution& a, const Solution& b) { return a.rms < b.rms; });
  Solution selected = *best_it;

  if (prior && prior->valid) {
    const cv::Matx33d prior_rotation =
        toMatx33d(toMatrix(prior->rvec));
    const double best_rms = selected.rms;
    double selected_rotation_gap =
        rotationDifference(prior_rotation, selected.rotation);
    // 只考虑重投影误差彼此非常接近的解；用上一帧姿态维持分支连续。
    for (const auto& candidate : solutions) {
      if (candidate.rms > best_rms + 0.75) continue;
      const double gap = rotationDifference(prior_rotation, candidate.rotation);
      if (gap < selected_rotation_gap) {
        selected_rotation_gap = gap;
        selected = candidate;
      }
    }
  }

  // 用 Levenberg-Marquardt 在选中分支附近做一次非线性精化。
  try {
    cv::Vec3d refined_rvec = selected.rvec;
    cv::Vec3d refined_tvec = selected.tvec;
    cv::Mat object_mat(static_cast<int>(object_points.size()), 3, CV_64F);
    cv::Mat image_mat(static_cast<int>(image_points.size()), 2, CV_64F);
    for (std::size_t i = 0; i < object_points.size(); ++i) {
      object_mat.at<double>(static_cast<int>(i), 0) = object_points[i].x;
      object_mat.at<double>(static_cast<int>(i), 1) = object_points[i].y;
      object_mat.at<double>(static_cast<int>(i), 2) = object_points[i].z;
      image_mat.at<double>(static_cast<int>(i), 0) = image_points[i].x;
      image_mat.at<double>(static_cast<int>(i), 1) = image_points[i].y;
    }
    cv::solvePnPRefineLM(
        object_mat, image_mat, camera_.camera_matrix,
        camera_.distortion_coeffs, refined_rvec, refined_tvec,
        cv::TermCriteria(cv::TermCriteria::EPS + cv::TermCriteria::COUNT, 30,
                         1e-6));
    const cv::Matx33d refined_rotation = toMatx33d(toMatrix(refined_rvec));
    const cv::Vec3d normal(refined_rotation(0, 2), refined_rotation(1, 2),
                           refined_rotation(2, 2));
    if (refined_tvec[2] > 0.0 &&
        allPointsInFront(object_points, refined_rotation, refined_tvec) &&
        normal.dot(refined_tvec) > 0.0) {
      std::vector<cv::Point2f> reprojected;
      cv::projectPoints(object_points, refined_rvec, refined_tvec,
                        camera_.camera_matrix, camera_.distortion_coeffs,
                        reprojected);
      double squared_sum = 0.0;
      double max_error = 0.0;
      for (std::size_t i = 0; i < reprojected.size(); ++i) {
        const double error = cv::norm(reprojected[i] - image_points[i]);
        squared_sum += error * error;
        max_error = std::max(max_error, error);
      }
      const double rms =
          std::sqrt(squared_sum / static_cast<double>(reprojected.size()));
      if (rms <= selected.rms + 1e-6) {
        selected.rvec = refined_rvec;
        selected.tvec = refined_tvec;
        selected.rotation = refined_rotation;
        selected.rms = rms;
        selected.max_error = max_error;
      }
    }
  } catch (const cv::Exception&) {
    // 精化失败时保留 IPPE 解。
  }

  if (!std::isfinite(selected.rms) ||
      (max_reproj_rms_px_ > 0.0 &&
       selected.rms > max_reproj_rms_px_) ||
      selected.tvec[2] <= 0.0) {
    return result;
  }

  result.valid = true;
  result.rvec = selected.rvec;
  result.tvec = selected.tvec;
  result.reproj_rms_px = selected.rms;
  result.reproj_max_px = selected.max_error;
  result.distance_m = cv::norm(selected.tvec);
  result.depth_m = selected.tvec[2];
  result.used_outer = use_outer;
  result.used_inner = use_inner;
  if (use_outer && use_inner) {
    result.model = "outer+inner";
  } else if (use_outer) {
    result.model = "outer";
  } else {
    result.model = "inner";
  }
  return result;
}

}  // namespace target_board_pose
