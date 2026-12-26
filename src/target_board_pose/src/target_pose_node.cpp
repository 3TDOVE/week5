// ROS 2 节点：实时识别黑白方块目标板并输出相机光学系下的位姿。
//
// 处理链路：
//   camera/image_raw -> 可选旋转 -> 目标板检测 -> PnP -> 时间平滑
//   -> target_board/pose (geometry_msgs/PoseStamped)
//   -> target_board/debug_image (带检测框、角点、重投影坐标轴)
//
// 解算和检测在 target_board_pose 核心库里，节点只负责 ROS 2 适配、
// cv_bridge 转换、时间平滑和发布。

#include <chrono>
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <memory>
#include <string>
#include <vector>

#include <opencv2/calib3d.hpp>
#include <opencv2/core.hpp>
#include <opencv2/core/quaternion.hpp>
#include <opencv2/imgproc.hpp>

#include <cv_bridge/cv_bridge.hpp>
#include <geometry_msgs/msg/pose_stamped.hpp>
#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <std_msgs/msg/header.hpp>

#include "target_board_pose/board_detector.hpp"
#include "target_board_pose/camera_model.hpp"
#include "target_board_pose/pose_estimator.hpp"
#include "target_board_pose/visualization.hpp"

namespace target_board_pose {

namespace {

cv::Mat rotateImage(const cv::Mat& input, int rotate_code) {
  cv::Mat output;
  switch (rotate_code) {
    case 1:
      cv::rotate(input, output, cv::ROTATE_90_CLOCKWISE);
      break;
    case 2:
      cv::rotate(input, output, cv::ROTATE_180);
      break;
    case 3:
      cv::rotate(input, output, cv::ROTATE_90_COUNTERCLOCKWISE);
      break;
    default:
      output = input;
      break;
  }
  return output;
}

cv::Quatd canonicalizeQuaternion(cv::Quatd quaternion) {
  quaternion = quaternion.normalize();
  if (quaternion.w < 0.0) {
    quaternion = cv::Quatd(-quaternion.w, -quaternion.x, -quaternion.y,
                           -quaternion.z);
  }
  return quaternion;
}

cv::Quatd quaternionFromRvec(const cv::Vec3d& rvec) {
  cv::Mat rotation;
  cv::Rodrigues(rvec, rotation);
  return canonicalizeQuaternion(cv::Quatd::createFromRotMat(rotation));
}

cv::Vec3d rvecFromQuaternion(const cv::Quatd& quaternion) {
  return canonicalizeQuaternion(quaternion).toRotVec();
}

}  // namespace

class TargetPoseNode : public rclcpp::Node {
 public:
  TargetPoseNode() : rclcpp::Node("target_pose_node") {
    // ---- 参数 ----
    camera_yml_ = declare_parameter<std::string>(
        "camera_yml", "~/armor_ws/config/camera.yml");
    image_topic_ =
        declare_parameter<std::string>("image_topic", "camera/image_raw");
    pose_topic_ =
        declare_parameter<std::string>("pose_topic", "target_board/pose");
    debug_image_topic_ = declare_parameter<std::string>(
        "debug_image_topic", "target_board/debug_image");
    frame_id_override_ = declare_parameter<std::string>("frame_id", "");
    image_rotate_ = declare_parameter<int>("image_rotate", 1);

    const double outer_size_m =
        declare_parameter<double>("outer_size_m", 0.150);
    const double inner_size_m =
        declare_parameter<double>("inner_size_m", 0.114);
    max_reproj_rms_px_ = declare_parameter<double>("max_reproj_rms_px", 3.0);

    DetectorParameters detector_parameters;
    detector_parameters.min_area_fraction =
        declare_parameter<double>("min_area_fraction", 0.0005);
    detector_parameters.min_contrast =
        declare_parameter<double>("min_contrast", 45.0);
    detector_parameters.min_white_level =
        declare_parameter<double>("min_white_level", 90.0);
    detector_parameters.max_center_level =
        declare_parameter<double>("max_center_level", 130.0);
    detector_parameters.refine_corners =
        declare_parameter<bool>("refine_corners", true);
    detector_parameters.canonical_size = 200;

    use_inner_square_ = declare_parameter<bool>("use_inner_square", true);
    smoothing_alpha_position_ =
        declare_parameter<double>("smoothing_alpha_position", 0.6);
    smoothing_alpha_rotation_ =
        declare_parameter<double>("smoothing_alpha_rotation", 0.4);
    smoothing_reset_sec_ =
        declare_parameter<double>("smoothing_reset_sec", 0.5);
    publish_debug_image_ =
        declare_parameter<bool>("publish_debug_image", true);
    log_period_sec_ = declare_parameter<double>("log_period_sec", 1.0);

    if (image_rotate_ < 0 || image_rotate_ > 3) {
      throw std::runtime_error("image_rotate 只能是 0/1/2/3");
    }
    if (!(smoothing_alpha_position_ > 0.0 &&
          smoothing_alpha_position_ <= 1.0)) {
      throw std::runtime_error("smoothing_alpha_position 必须在 (0,1]");
    }
    if (!(smoothing_alpha_rotation_ > 0.0 &&
          smoothing_alpha_rotation_ <= 1.0)) {
      throw std::runtime_error("smoothing_alpha_rotation 必须在 (0,1]");
    }
    if (!(smoothing_reset_sec_ > 0.0)) {
      throw std::runtime_error("smoothing_reset_sec 必须为正");
    }

    std::string camera_error;
    if (!loadCameraModel(camera_yml_, camera_, camera_error)) {
      throw std::runtime_error(camera_error);
    }
    geometry_.outer_size_m = outer_size_m;
    geometry_.inner_size_m = inner_size_m;
    if (!geometry_.valid()) {
      throw std::runtime_error(
          "目标板尺寸无效：需要 0 < inner_size_m < outer_size_m");
    }

    detector_ = std::make_unique<BoardDetector>(detector_parameters);
    estimator_ = std::make_unique<PoseEstimator>(
        camera_, geometry_, max_reproj_rms_px_, use_inner_square_);

    // ---- ROS 2 接口 ----
    pose_publisher_ =
        create_publisher<geometry_msgs::msg::PoseStamped>(pose_topic_, 10);
    if (publish_debug_image_) {
      debug_publisher_ =
          create_publisher<sensor_msgs::msg::Image>(debug_image_topic_, 10);
    }

    // 相机节点默认发布 best_effort（SensorDataQoS），这里保持一致。
    image_subscription_ = create_subscription<sensor_msgs::msg::Image>(
        image_topic_, rclcpp::SensorDataQoS(),
        std::bind(&TargetPoseNode::imageCallback, this, std::placeholders::_1));

    RCLCPP_INFO(get_logger(),
                "target_pose_node 已启动: image=%s pose=%s debug=%s rotate=%d "
                "outer=%.3fm inner=%.3fm",
                image_topic_.c_str(), pose_topic_.c_str(),
                publish_debug_image_ ? debug_image_topic_.c_str() : "(off)",
                image_rotate_, geometry_.outer_size_m, geometry_.inner_size_m);
  }

 private:
  void imageCallback(const sensor_msgs::msg::Image::SharedPtr message) {
    const auto processing_start = std::chrono::steady_clock::now();
    const rclcpp::Time now = this->now();

    if (has_last_pose_ &&
        (now - last_pose_stamp_).seconds() > smoothing_reset_sec_) {
      has_last_pose_ = false;
    }

    cv::Mat bgr;
    try {
      bgr = cv_bridge::toCvShare(message, "bgr8")->image.clone();
    } catch (const std::exception& e) {
      RCLCPP_ERROR_THROTTLE(get_logger(), *get_clock(), 2000,
                            "图像转换失败: %s", e.what());
      return;
    }
    if (bgr.empty()) return;

    if (!resolution_checked_) {
      resolution_checked_ = true;
      if (camera_.image_width > 0 && camera_.image_height > 0) {
        const int width = image_rotate_ == 1 || image_rotate_ == 3
                              ? bgr.rows
                              : bgr.cols;
        const int height = image_rotate_ == 1 || image_rotate_ == 3
                               ? bgr.cols
                               : bgr.rows;
        if (width != camera_.image_width || height != camera_.image_height) {
          RCLCPP_WARN(get_logger(),
                      "图像尺寸 %dx%d 与标定尺寸 %dx%d 不一致，"
                      "请检查 image_rotate 和 camera_yml",
                      width, height, camera_.image_width,
                      camera_.image_height);
        }
      }
    }

    bgr = rotateImage(bgr, image_rotate_);

    const BoardDetection detection = detector_->detect(bgr);
    std_msgs::msg::Header header = message->header;
    if (header.stamp.sec == 0 && header.stamp.nanosec == 0) {
      header.stamp = now;
    }
    if (!frame_id_override_.empty()) {
      header.frame_id = frame_id_override_;
    } else if (header.frame_id.empty()) {
      header.frame_id = "camera_optical_frame";
    }

    if (!detection.found) {
      if (publish_debug_image_) {
        publishDebugImage(bgr, detection, PoseResult{}, header,
                          processing_start);
      }
      return;
    }

    PosePrior prior;
    prior.valid = has_last_pose_;
    if (prior.valid) {
      prior.rvec = last_rvec_;
      prior.tvec = last_tvec_;
    }
    PoseResult raw_pose = estimator_->solve(detection, prior.valid ? &prior
                                                                  : nullptr);
    if (!raw_pose.valid) {
      if (publish_debug_image_) {
        publishDebugImage(bgr, detection, raw_pose, header, processing_start);
      }
      return;
    }

    cv::Quatd raw_quaternion = quaternionFromRvec(raw_pose.rvec);
    cv::Vec3d output_tvec = raw_pose.tvec;
    cv::Quatd output_quaternion = raw_quaternion;

    if (has_last_pose_) {
      const double position_alpha = smoothing_alpha_position_;
      output_tvec =
          position_alpha * raw_pose.tvec + (1.0 - position_alpha) * last_tvec_;
      output_quaternion = canonicalizeQuaternion(cv::Quatd::slerp(
          last_quaternion_, raw_quaternion, smoothing_alpha_rotation_));
    }
    const cv::Vec3d output_rvec = rvecFromQuaternion(output_quaternion);

    geometry_msgs::msg::PoseStamped pose_message;
    pose_message.header = header;
    pose_message.pose.position.x = output_tvec[0];
    pose_message.pose.position.y = output_tvec[1];
    pose_message.pose.position.z = output_tvec[2];
    pose_message.pose.orientation.w = output_quaternion.w;
    pose_message.pose.orientation.x = output_quaternion.x;
    pose_message.pose.orientation.y = output_quaternion.y;
    pose_message.pose.orientation.z = output_quaternion.z;
    pose_publisher_->publish(pose_message);

    last_tvec_ = output_tvec;
    last_rvec_ = output_rvec;
    last_quaternion_ = output_quaternion;
    last_pose_stamp_ = now;
    has_last_pose_ = true;

    if (publish_debug_image_) {
      PoseResult display_pose = raw_pose;
      display_pose.rvec = output_rvec;
      display_pose.tvec = output_tvec;
      display_pose.distance_m = cv::norm(output_tvec);
      display_pose.depth_m = output_tvec[2];
      publishDebugImage(bgr, detection, display_pose, header,
                        processing_start);
    }

    if (log_period_sec_ > 0.0 &&
        (!has_logged_ ||
         (now - last_log_stamp_).seconds() >= log_period_sec_)) {
      has_logged_ = true;
      last_log_stamp_ = now;
      const double processing_ms =
          std::chrono::duration<double, std::milli>(
              std::chrono::steady_clock::now() - processing_start)
              .count();
      RCLCPP_INFO(
          get_logger(),
          "目标: distance=%.3fm depth=%.3fm t=(%.3f, %.3f, %.3f) "
          "rms=%.2fpx model=%s proc=%.1fms",
          cv::norm(output_tvec), output_tvec[2], output_tvec[0],
          output_tvec[1], output_tvec[2], raw_pose.reproj_rms_px,
          raw_pose.model.c_str(), processing_ms);
    }
  }

  void publishDebugImage(const cv::Mat& bgr,
                         const BoardDetection& detection,
                         const PoseResult& pose,
                         const std_msgs::msg::Header& header,
                         const std::chrono::steady_clock::time_point& start) {
    if (!debug_publisher_) return;
    const double processing_ms =
        std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - start)
            .count();
    char note[64];
    std::snprintf(note, sizeof(note), "proc=%.1fms", processing_ms);
    cv::Mat debug =
        renderDebugImage(bgr, detection, pose, camera_, geometry_, note);
    sensor_msgs::msg::Image::SharedPtr output =
        cv_bridge::CvImage(header, "bgr8", debug).toImageMsg();
    debug_publisher_->publish(*output);
  }

  std::string camera_yml_;
  std::string image_topic_;
  std::string pose_topic_;
  std::string debug_image_topic_;
  std::string frame_id_override_;
  int image_rotate_ = 1;
  double max_reproj_rms_px_ = 3.0;
  bool use_inner_square_ = true;
  double smoothing_alpha_position_ = 0.6;
  double smoothing_alpha_rotation_ = 0.4;
  double smoothing_reset_sec_ = 0.5;
  bool publish_debug_image_ = true;
  double log_period_sec_ = 1.0;

  CameraModel camera_;
  BoardGeometry geometry_;
  std::unique_ptr<BoardDetector> detector_;
  std::unique_ptr<PoseEstimator> estimator_;

  rclcpp::Publisher<geometry_msgs::msg::PoseStamped>::SharedPtr pose_publisher_;
  rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr debug_publisher_;
  rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr image_subscription_;

  bool has_last_pose_ = false;
  cv::Vec3d last_rvec_{0.0, 0.0, 0.0};
  cv::Vec3d last_tvec_{0.0, 0.0, 0.0};
  cv::Quatd last_quaternion_;
  rclcpp::Time last_pose_stamp_{0, 0, RCL_ROS_TIME};

  bool has_logged_ = false;
  rclcpp::Time last_log_stamp_{0, 0, RCL_ROS_TIME};

  bool resolution_checked_ = false;
};

}  // namespace target_board_pose

int main(int argc, char** argv) {
  rclcpp::init(argc, argv);
  try {
    auto node = std::make_shared<target_board_pose::TargetPoseNode>();
    rclcpp::spin(node);
  } catch (const std::exception& e) {
    RCLCPP_FATAL(rclcpp::get_logger("target_pose_node"), "%s", e.what());
    rclcpp::shutdown();
    return 1;
  }
  rclcpp::shutdown();
  return 0;
}
