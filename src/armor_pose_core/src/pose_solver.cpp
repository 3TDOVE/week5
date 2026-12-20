#include "armor_pose_core/pose_solver.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include <opencv2/calib3d.hpp>
#include <opencv2/core.hpp>

namespace armor_pose {

namespace {

bool setError(std::string* error, const std::string& message) {
  if (error) *error = message;
  return false;
}

bool matToVec3d(const cv::Mat& input, cv::Vec3d& output) {
  if (input.empty() || input.total() != 3) return false;
  cv::Mat converted;
  input.convertTo(converted, CV_64F);
  converted = converted.reshape(1, 3);
  output = cv::Vec3d(converted.at<double>(0), converted.at<double>(1),
                     converted.at<double>(2));
  return std::isfinite(output[0]) && std::isfinite(output[1]) &&
         std::isfinite(output[2]);
}

bool allPointsInFront(const std::vector<cv::Point3f>& object_points,
                      const cv::Vec3d& rvec,
                      const cv::Vec3d& tvec) {
  cv::Mat rotation;
  cv::Rodrigues(rvec, rotation);
  for (const auto& p : object_points) {
    const double z = rotation.at<double>(2, 0) * p.x +
                     rotation.at<double>(2, 1) * p.y +
                     rotation.at<double>(2, 2) * p.z + tvec[2];
    if (!(z > 1e-6)) return false;
  }
  return true;
}

bool samePose(const PoseCandidate& candidate,
              const cv::Vec3d& rvec,
              const cv::Vec3d& tvec) {
  cv::Mat r1, r2;
  cv::Rodrigues(candidate.rvec, r1);
  cv::Rodrigues(rvec, r2);
  const double rotation_gap = cv::norm(r1, r2, cv::NORM_L2);
  const double translation_gap = cv::norm(candidate.tvec - tvec);
  return rotation_gap < 1e-6 && translation_gap < 1e-6;
}

}  // namespace

bool validateCameraModel(const CameraModel& camera, std::string* error) {
  if (camera.camera_matrix.empty()) {
    return setError(error, "相机内参 K 为空");
  }
  if (camera.camera_matrix.rows != 3 || camera.camera_matrix.cols != 3) {
    return setError(error, "相机内参 K 必须是 3x3");
  }

  cv::Mat K;
  camera.camera_matrix.convertTo(K, CV_64F);
  if (!cv::checkRange(K)) {
    return setError(error, "相机内参 K 含 NaN/Inf");
  }
  if (K.at<double>(0, 0) <= 0.0 || K.at<double>(1, 1) <= 0.0) {
    return setError(error, "相机内参 fx/fy 必须为正");
  }
  if (std::abs(K.at<double>(2, 2)) < 1e-12) {
    return setError(error, "相机内参 K(2,2) 不能为 0");
  }

  if (!camera.distortion_coeffs.empty()) {
    if (camera.distortion_coeffs.rows != 1 &&
        camera.distortion_coeffs.cols != 1) {
      return setError(error, "畸变系数 D 必须是 1xN 或 Nx1");
    }
    cv::Mat D;
    camera.distortion_coeffs.convertTo(D, CV_64F);
    if (!cv::checkRange(D)) {
      return setError(error, "畸变系数 D 含 NaN/Inf");
    }
  }
  return true;
}

std::array<cv::Point3f, 4> armorObjectPoints(const ArmorGeometry& geometry) {
  const float half_width = static_cast<float>(geometry.light_spacing_m * 0.5);
  const float half_height = static_cast<float>(geometry.light_length_m * 0.5);
  return {{{-half_width, -half_height, 0.0f},
           {+half_width, -half_height, 0.0f},
           {+half_width, +half_height, 0.0f},
           {-half_width, +half_height, 0.0f}}};
}

std::vector<PoseCandidate> solveArmorPoseCandidates(
    const std::array<cv::Point2f, 4>& image_points,
    const CameraModel& camera,
    const ArmorGeometry& geometry,
    std::string* error) {
  if (error) error->clear();

  std::string camera_error;
  if (!validateCameraModel(camera, &camera_error)) {
    setError(error, camera_error);
    return {};
  }
  if (!(geometry.light_spacing_m > 0.0) ||
      !(geometry.light_length_m > 0.0) ||
      !std::isfinite(geometry.light_spacing_m) ||
      !std::isfinite(geometry.light_length_m)) {
    setError(error, "装甲板实物尺寸必须为正的有限值");
    return {};
  }
  for (std::size_t i = 0; i < image_points.size(); ++i) {
    if (!std::isfinite(image_points[i].x) ||
        !std::isfinite(image_points[i].y)) {
      setError(error, "第 " + std::to_string(i) + " 个图像点含 NaN/Inf");
      return {};
    }
  }

  cv::Mat K;
  camera.camera_matrix.convertTo(K, CV_64F);
  cv::Mat D;
  if (!camera.distortion_coeffs.empty()) {
    camera.distortion_coeffs.convertTo(D, CV_64F);
  }

  const auto object_array = armorObjectPoints(geometry);
  const std::vector<cv::Point3f> object_points(object_array.begin(),
                                               object_array.end());
  const std::vector<cv::Point2f> points(image_points.begin(),
                                         image_points.end());

  std::vector<cv::Mat> rvec_mats;
  std::vector<cv::Mat> tvec_mats;

  auto tryMethod = [&](cv::SolvePnPMethod method) {
    rvec_mats.clear();
    tvec_mats.clear();
    try {
      return cv::solvePnPGeneric(object_points, points, K, D, rvec_mats,
                                 tvec_mats, false, method);
    } catch (const cv::Exception&) {
      rvec_mats.clear();
      tvec_mats.clear();
      return 0;
    }
  };

  // 平面四点目标首选 IPPE；它会给出两个候选姿态，正好用于观察平面位姿歧义。
  int solution_count = tryMethod(cv::SOLVEPNP_IPPE);
  if (solution_count <= 0) {
    solution_count = tryMethod(cv::SOLVEPNP_ITERATIVE);
  }
  if (solution_count <= 0) {
    solution_count = tryMethod(cv::SOLVEPNP_SQPNP);
  }
  if (solution_count <= 0) {
    setError(error, "solvePnP 未返回可用解");
    return {};
  }

  std::vector<PoseCandidate> candidates;
  for (int i = 0; i < solution_count; ++i) {
    cv::Vec3d rvec, tvec;
    if (!matToVec3d(rvec_mats[i], rvec) ||
        !matToVec3d(tvec_mats[i], tvec)) {
      continue;
    }
    if (!allPointsInFront(object_points, rvec, tvec)) continue;

    std::vector<cv::Point2f> projected;
    try {
      cv::projectPoints(object_points, rvec, tvec, K, D, projected);
    } catch (const cv::Exception&) {
      continue;
    }
    if (projected.size() != 4) continue;

    PoseCandidate candidate;
    candidate.rvec = rvec;
    candidate.tvec = tvec;
    double squared_sum = 0.0;
    double max_error = 0.0;
    for (std::size_t j = 0; j < 4; ++j) {
      candidate.reproj_points[j] = projected[j];
      const double dx = static_cast<double>(projected[j].x) - points[j].x;
      const double dy = static_cast<double>(projected[j].y) - points[j].y;
      const double squared = dx * dx + dy * dy;
      squared_sum += squared;
      max_error = std::max(max_error, std::sqrt(squared));
    }
    if (!std::isfinite(squared_sum)) continue;

    candidate.reproj_rms_px = std::sqrt(squared_sum / 4.0);
    candidate.reproj_max_px = max_error;
    candidate.depth_m = tvec[2];
    candidate.distance_m = cv::norm(tvec);

    const bool duplicate = std::any_of(
        candidates.begin(), candidates.end(), [&](const PoseCandidate& other) {
          return samePose(other, rvec, tvec);
        });
    if (!duplicate) candidates.push_back(candidate);
  }

  if (candidates.empty()) {
    setError(error, "所有候选解的装甲板端点都在相机后方");
    return {};
  }

  std::stable_sort(candidates.begin(), candidates.end(),
                   [](const PoseCandidate& a, const PoseCandidate& b) {
                     return a.reproj_rms_px < b.reproj_rms_px;
                   });
  return candidates;
}

bool solveArmorPose(const std::array<cv::Point2f, 4>& image_points,
                    const CameraModel& camera,
                    const ArmorGeometry& geometry,
                    PoseCandidate& best,
                    std::string& error) {
  auto candidates =
      solveArmorPoseCandidates(image_points, camera, geometry, &error);
  if (candidates.empty()) return false;
  best = candidates.front();
  error.clear();
  return true;
}

}  // namespace armor_pose
