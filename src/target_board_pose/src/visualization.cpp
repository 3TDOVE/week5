#include "target_board_pose/visualization.hpp"

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

#include <opencv2/calib3d.hpp>
#include <opencv2/imgproc.hpp>

namespace target_board_pose {

namespace {

void drawPolygon(cv::Mat& image,
                 const std::array<cv::Point2f, 4>& corners,
                 const cv::Scalar& color,
                 int thickness) {
  std::vector<cv::Point> points;
  points.reserve(4);
  for (const auto& p : corners) {
    points.emplace_back(cvRound(p.x), cvRound(p.y));
  }
  std::vector<std::vector<cv::Point>> contours = {points};
  cv::drawContours(image, contours, 0, color, thickness, cv::LINE_AA);
  for (const auto& p : points) {
    cv::circle(image, p, std::max(3, thickness + 2), color, -1, cv::LINE_AA);
  }
}

std::string formatPoseText(const BoardDetection& detection,
                           const PoseResult& pose) {
  std::ostringstream stream;
  if (!detection.found) {
    stream << "target: NOT FOUND";
    return stream.str();
  }
  if (!pose.valid) {
    stream << "target: detected, PnP rejected";
    return stream.str();
  }
  stream << std::fixed << std::setprecision(3) << "d=" << pose.distance_m
         << " m  z=" << pose.depth_m << " m  rms=" << pose.reproj_rms_px
         << " px  model=" << pose.model;
  return stream.str();
}

}  // namespace

cv::Mat renderDebugImage(const cv::Mat& image,
                         const BoardDetection& detection,
                         const PoseResult& pose,
                         const CameraModel& camera,
                         const BoardGeometry& geometry,
                         const std::string& note) {
  cv::Mat output = image.clone();
  if (output.channels() == 1) {
    cv::cvtColor(output, output, cv::COLOR_GRAY2BGR);
  }

  if (detection.has_outer) {
    drawPolygon(output, detection.outer, cv::Scalar(0, 255, 0), 2);
  }
  if (detection.has_inner) {
    drawPolygon(output, detection.inner, cv::Scalar(0, 220, 255), 2);
  }

  if (pose.valid && camera.valid()) {
    const double axis_length = 0.5 * geometry.outer_size_m;
    const std::vector<cv::Point3f> axes = {
        cv::Point3f(0.0f, 0.0f, 0.0f),
        cv::Point3f(static_cast<float>(axis_length), 0.0f, 0.0f),
        cv::Point3f(0.0f, static_cast<float>(axis_length), 0.0f),
        cv::Point3f(0.0f, 0.0f, static_cast<float>(axis_length))};
    std::vector<cv::Point2f> projected;
    try {
      cv::projectPoints(axes, pose.rvec, pose.tvec, camera.camera_matrix,
                        camera.distortion_coeffs, projected);
      if (projected.size() == 4) {
        const cv::Point origin(cvRound(projected[0].x),
                               cvRound(projected[0].y));
        const cv::Point x_end(cvRound(projected[1].x),
                              cvRound(projected[1].y));
        const cv::Point y_end(cvRound(projected[2].x),
                              cvRound(projected[2].y));
        const cv::Point z_end(cvRound(projected[3].x),
                              cvRound(projected[3].y));
        cv::line(output, origin, x_end, cv::Scalar(0, 0, 255), 3, cv::LINE_AA);
        cv::line(output, origin, y_end, cv::Scalar(0, 255, 0), 3, cv::LINE_AA);
        cv::line(output, origin, z_end, cv::Scalar(255, 0, 0), 3, cv::LINE_AA);
        cv::putText(output, "X", x_end, cv::FONT_HERSHEY_SIMPLEX, 0.7,
                    cv::Scalar(0, 0, 255), 2, cv::LINE_AA);
        cv::putText(output, "Y", y_end, cv::FONT_HERSHEY_SIMPLEX, 0.7,
                    cv::Scalar(0, 255, 0), 2, cv::LINE_AA);
        cv::putText(output, "Z", z_end, cv::FONT_HERSHEY_SIMPLEX, 0.7,
                    cv::Scalar(255, 0, 0), 2, cv::LINE_AA);
      }
    } catch (const cv::Exception&) {
      // 画图失败不影响节点运行。
    }
  }

  std::string text = formatPoseText(detection, pose);
  if (!note.empty()) text += "  " + note;
  cv::putText(output, text, cv::Point(20, 40), cv::FONT_HERSHEY_SIMPLEX, 0.8,
              cv::Scalar(0, 0, 0), 5, cv::LINE_AA);
  cv::putText(output, text, cv::Point(20, 40), cv::FONT_HERSHEY_SIMPLEX, 0.8,
              cv::Scalar(255, 255, 255), 2, cv::LINE_AA);
  return output;
}

}  // namespace target_board_pose
