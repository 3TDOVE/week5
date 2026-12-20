// ROS 2 位姿节点：订阅第三讲检测结果，调用无状态解算库，发布相机光学系下的
// rvec/tvec/重投影 RMS；并订阅同帧结果图，画出检测点与重投影点对照图。
//
// 解耦原则：rclcpp / cv_bridge / 文件 I/O / 画图只在这一层；解算逻辑在
// armor_pose_core 库中。节点按帧发布，无目标或无可用解时发布空数组。

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <iomanip>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <opencv2/opencv.hpp>

#include <cv_bridge/cv_bridge.hpp>
#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <std_msgs/msg/header.hpp>
#include <std_srvs/srv/trigger.hpp>

#include "armor_msgs/msg/armor.hpp"
#include "armor_msgs/msg/armor_detection.hpp"
#include "armor_msgs/msg/armor_pose.hpp"
#include "armor_msgs/msg/armor_pose_array.hpp"
#include "armor_pose_core/camera_io.hpp"
#include "armor_pose_core/pose_solver.hpp"
#include "armor_pose_core/snapshot_io.hpp"

namespace {

using FrameKey = std::pair<int32_t, uint32_t>;

FrameKey keyOf(const std_msgs::msg::Header& header) {
  return {header.stamp.sec, header.stamp.nanosec};
}

std::string colorName(uint8_t color) { return color == 0 ? "red" : "blue"; }

std::string stampString(const std_msgs::msg::Header& header) {
  std::ostringstream stream;
  stream << header.stamp.sec << "." << std::setw(9) << std::setfill('0')
         << header.stamp.nanosec;
  return stream.str();
}

std::string fileStamp(const std_msgs::msg::Header& header) {
  std::ostringstream stream;
  stream << header.stamp.sec << "_" << std::setw(9) << std::setfill('0')
         << header.stamp.nanosec;
  return stream.str();
}

}  // namespace

class PoseNode : public rclcpp::Node {
public:
  PoseNode() : rclcpp::Node("armor_pose_node") {
    // ---- 参数 ----
    this->declare_parameter("camera_yml", "");
    this->declare_parameter("armor_width_m", 0.135);
    this->declare_parameter("armor_height_m", 0.055);
    this->declare_parameter("detection_topic", "armor_detection");
    this->declare_parameter("detection_image_topic",
                            "armor_detection/result_image");
    this->declare_parameter("pose_topic", "armor_pose");
    this->declare_parameter("debug_image_topic", "armor_pose/debug_image");
    this->declare_parameter("frame_id", "");
    this->declare_parameter("max_reproj_rms_px", 0.0);
    this->declare_parameter("log_pose", true);
    this->declare_parameter("log_ambiguity", false);
    this->declare_parameter("save_dir", "~/armor_pose_samples");
    this->declare_parameter("image_rotate", 0);

    const std::string camera_path =
        this->get_parameter("camera_yml").as_string();
    if (camera_path.empty()) {
      throw std::runtime_error("参数 camera_yml 不能为空");
    }
    std::string camera_error;
    if (!armor_pose::loadCameraModel(camera_path, camera_, camera_error)) {
      throw std::runtime_error(camera_error);
    }

    geometry_.light_spacing_m =
        this->get_parameter("armor_width_m").as_double();
    geometry_.light_length_m =
        this->get_parameter("armor_height_m").as_double();
    if (!(geometry_.light_spacing_m > 0.0) ||
        !(geometry_.light_length_m > 0.0)) {
      throw std::runtime_error("装甲板尺寸必须为正");
    }

    frame_id_override_ = this->get_parameter("frame_id").as_string();
    max_reproj_rms_px_ =
        this->get_parameter("max_reproj_rms_px").as_double();
    log_pose_ = this->get_parameter("log_pose").as_bool();
    log_ambiguity_ = this->get_parameter("log_ambiguity").as_bool();
    image_rotate_ = this->get_parameter("image_rotate").as_int();
    save_dir_ = armor_pose::expandUserPath(
        this->get_parameter("save_dir").as_string());

    std::error_code ec;
    std::filesystem::create_directories(save_dir_, ec);
    if (ec) {
      RCLCPP_WARN(this->get_logger(), "创建留样目录失败: %s (%s)",
                  save_dir_.c_str(), ec.message().c_str());
    }

    const std::string detection_topic =
        this->get_parameter("detection_topic").as_string();
    const std::string image_topic =
        this->get_parameter("detection_image_topic").as_string();
    const std::string pose_topic =
        this->get_parameter("pose_topic").as_string();
    const std::string debug_topic =
        this->get_parameter("debug_image_topic").as_string();

    // 检测消息发布端用默认 QoS（reliable, depth 10）；结果图用 SensorDataQoS
    // （best_effort, depth 5）。订阅端与之匹配。
    detection_sub_ =
        this->create_subscription<armor_msgs::msg::ArmorDetection>(
            detection_topic, rclcpp::QoS(10),
            std::bind(&PoseNode::onDetection, this, std::placeholders::_1));
    image_sub_ = this->create_subscription<sensor_msgs::msg::Image>(
        image_topic, rclcpp::SensorDataQoS().keep_last(1),
        std::bind(&PoseNode::onImage, this, std::placeholders::_1));

    pose_pub_ =
        this->create_publisher<armor_msgs::msg::ArmorPoseArray>(
            pose_topic, rclcpp::QoS(10));
    debug_pub_ = this->create_publisher<sensor_msgs::msg::Image>(
        debug_topic, rclcpp::SensorDataQoS());

    save_service_ = this->create_service<std_srvs::srv::Trigger>(
        "~/save_sample",
        [this](const std::shared_ptr<std_srvs::srv::Trigger::Request>,
               std::shared_ptr<std_srvs::srv::Trigger::Response> response) {
          saveSample(response);
        });

    RCLCPP_INFO(this->get_logger(),
                "位姿节点启动: camera=%s (%dx%d), armor=%.1fmm x %.1fmm, "
                "rms_filter=%.2fpx",
                armor_pose::expandUserPath(camera_path).c_str(),
                camera_.image_width, camera_.image_height,
                geometry_.light_spacing_m * 1000.0,
                geometry_.light_length_m * 1000.0, max_reproj_rms_px_);
    RCLCPP_INFO(this->get_logger(),
                "订阅 %s + %s；发布 %s + %s；留样目录 %s",
                detection_topic.c_str(), image_topic.c_str(), pose_topic.c_str(),
                debug_topic.c_str(), save_dir_.c_str());
  }

private:
  struct LivePose {
    bool valid = false;
    bool published = false;
    uint8_t color = 0;
    cv::Vec3d rvec{0.0, 0.0, 0.0};
    cv::Vec3d tvec{0.0, 0.0, 0.0};
    double reproj_rms_px = 0.0;
    double reproj_max_px = 0.0;
    double depth_m = 0.0;
    double distance_m = 0.0;
    std::vector<cv::Point2f> reproj_points;
  };

  struct DetectionFrame {
    armor_msgs::msg::ArmorDetection::SharedPtr msg;
    std::vector<LivePose> poses;
  };

  struct SampleFrame {
    bool valid = false;
    armor_msgs::msg::ArmorDetection::SharedPtr detection;
    cv::Mat base_image;
    cv::Mat debug_image;
    std::vector<LivePose> poses;
  };

  void onDetection(const armor_msgs::msg::ArmorDetection::SharedPtr msg) {
    if (!msg) return;

    armor_msgs::msg::ArmorPoseArray output;
    output.header = msg->header;
    if (!frame_id_override_.empty()) {
      output.header.frame_id = frame_id_override_;
    } else if (output.header.frame_id.empty()) {
      output.header.frame_id = "camera_optical_frame";
    }

    DetectionFrame frame;
    frame.msg = msg;
    frame.poses.reserve(msg->armors.size());

    for (std::size_t i = 0; i < msg->armors.size(); ++i) {
      const auto& armor = msg->armors[i];
      LivePose live;
      live.color = armor.color;

      std::array<cv::Point2f, 4> image_points;
      for (std::size_t j = 0; j < 4; ++j) {
        image_points[j] = cv::Point2f(armor.corners[j].x, armor.corners[j].y);
      }

      std::string solve_error;
      auto candidates = armor_pose::solveArmorPoseCandidates(
          image_points, camera_, geometry_, &solve_error);
      if (candidates.empty()) {
        if (log_pose_) {
          RCLCPP_WARN(this->get_logger(),
                      "frame=%s armor[%zu] color=%s 无可用解: %s",
                      stampString(msg->header).c_str(), i,
                      colorName(armor.color).c_str(), solve_error.c_str());
        }
        frame.poses.push_back(live);
        continue;
      }

      const auto& best = candidates.front();
      live.valid = true;
      live.rvec = best.rvec;
      live.tvec = best.tvec;
      live.reproj_rms_px = best.reproj_rms_px;
      live.reproj_max_px = best.reproj_max_px;
      live.depth_m = best.depth_m;
      live.distance_m = best.distance_m;
      live.reproj_points.assign(best.reproj_points.begin(),
                                best.reproj_points.end());

      live.published =
          !(max_reproj_rms_px_ > 0.0 &&
            best.reproj_rms_px > max_reproj_rms_px_);

      if (live.published) {
        armor_msgs::msg::ArmorPose pose;
        pose.color = armor.color;
        pose.rvec.x = best.rvec[0];
        pose.rvec.y = best.rvec[1];
        pose.rvec.z = best.rvec[2];
        pose.tvec.x = best.tvec[0];
        pose.tvec.y = best.tvec[1];
        pose.tvec.z = best.tvec[2];
        pose.reprojection_rms_px = best.reproj_rms_px;
        output.poses.push_back(pose);
      }

      if (log_pose_) {
        std::ostringstream line;
        line << std::fixed << std::setprecision(6)
             << "frame=" << stampString(msg->header) << " armor[" << i
             << "] color=" << colorName(armor.color)
             << " rvec=(" << best.rvec[0] << "," << best.rvec[1] << ","
             << best.rvec[2] << ") tvec=(" << best.tvec[0] << ","
             << best.tvec[1] << "," << best.tvec[2] << ")"
             << " depth=" << best.depth_m
             << " distance=" << best.distance_m
             << " rms=" << best.reproj_rms_px
             << " max=" << best.reproj_max_px
             << " candidates=" << candidates.size()
             << " published=" << (live.published ? 1 : 0);
        RCLCPP_INFO(this->get_logger(), "%s", line.str().c_str());
        if (log_ambiguity_ && candidates.size() > 1) {
          const auto& alt = candidates[1];
          RCLCPP_INFO(this->get_logger(),
                      "  alt: rvec=(%.6f,%.6f,%.6f) tvec=(%.6f,%.6f,%.6f) "
                      "rms=%.6fpx",
                      alt.rvec[0], alt.rvec[1], alt.rvec[2], alt.tvec[0],
                      alt.tvec[1], alt.tvec[2], alt.reproj_rms_px);
        }
      }
      frame.poses.push_back(live);
    }

    if (msg->armors.empty()) {
      RCLCPP_DEBUG(this->get_logger(), "frame=%s 本帧无检测目标，发布空数组",
                   stampString(msg->header).c_str());
    }

    pose_pub_->publish(output);
    det_frames_[keyOf(msg->header)] = std::move(frame);
    trimMaps();
    tryProcess(keyOf(msg->header));
  }

  void onImage(const sensor_msgs::msg::Image::SharedPtr msg) {
    if (!msg || msg->width == 0 || msg->height == 0 || msg->data.empty()) {
      RCLCPP_ERROR(this->get_logger(), "收到空图/异常帧，跳过调试图");
      return;
    }
    RCLCPP_DEBUG(this->get_logger(), "收到结果图 stamp=%s size=%ux%u bytes=%zu",
                 stampString(msg->header).c_str(), msg->width, msg->height,
                 msg->data.size());
    img_frames_[keyOf(msg->header)] = msg;
    trimMaps();
    tryProcess(keyOf(msg->header));
  }

  void trimMaps() {
    constexpr std::size_t kMaxBuffered = 8;
    while (det_frames_.size() > kMaxBuffered) det_frames_.erase(det_frames_.begin());
    while (img_frames_.size() > kMaxBuffered) img_frames_.erase(img_frames_.begin());
  }

  void tryProcess(const FrameKey& key) {
    auto det_it = det_frames_.find(key);
    auto img_it = img_frames_.find(key);
    RCLCPP_DEBUG(this->get_logger(), "tryProcess key=%d.%09u det=%d img=%d",
                 key.first, key.second, det_it != det_frames_.end(),
                 img_it != img_frames_.end());
    if (det_it == det_frames_.end() || img_it == img_frames_.end()) return;

    DetectionFrame detection = det_it->second;
    sensor_msgs::msg::Image::SharedPtr image_msg = img_it->second;
    det_frames_.erase(det_it);
    img_frames_.erase(img_it);

    cv::Mat base;
    try {
      base = cv_bridge::toCvShare(image_msg, "bgr8")->image.clone();
    } catch (const std::exception& e) {
      RCLCPP_ERROR(this->get_logger(), "同帧结果图转换失败: %s", e.what());
      return;
    }

    SampleFrame sample;
    sample.valid = true;
    sample.detection = detection.msg;
    sample.base_image = base;
    sample.poses = detection.poses;
    sample.debug_image = makeDebugImage(base, detection);

    auto debug_msg = std::make_unique<sensor_msgs::msg::Image>();
    cv_bridge::CvImage(detection.msg->header, "bgr8", sample.debug_image)
        .toImageMsg(*debug_msg);
    debug_pub_->publish(std::move(debug_msg));
    last_sample_ = std::move(sample);
  }

  cv::Mat makeDebugImage(const cv::Mat& base,
                         const DetectionFrame& detection) const {
    cv::Mat view = base.clone();
    const cv::Scalar detection_color(0, 0, 255);     // BGR 红：检测点
    const cv::Scalar reprojection_color(255, 0, 0);  // BGR 蓝：重投影点

    for (std::size_t i = 0; i < detection.msg->armors.size(); ++i) {
      const auto& armor = detection.msg->armors[i];
      for (std::size_t j = 0; j < 4; ++j) {
        const cv::Point2f p(armor.corners[j].x, armor.corners[j].y);
        cv::circle(view, p, 4, detection_color, cv::FILLED);
        cv::line(view, p, cv::Point2f(armor.corners[(j + 3) % 4].x,
                                      armor.corners[(j + 3) % 4].y),
                 detection_color, 1);
        cv::putText(view, std::to_string(j), p + cv::Point2f(5.0f, -5.0f),
                    cv::FONT_HERSHEY_SIMPLEX, 0.5, detection_color, 1);
      }

      if (i >= detection.poses.size() || !detection.poses[i].valid) continue;
      const auto& pose = detection.poses[i];
      for (std::size_t j = 0; j < 4 && j < pose.reproj_points.size(); ++j) {
        cv::circle(view, pose.reproj_points[j], 5, reprojection_color, 2);
        cv::line(view,
                 cv::Point2f(armor.corners[j].x, armor.corners[j].y),
                 pose.reproj_points[j], cv::Scalar(180, 180, 180), 1);
      }

      std::ostringstream label;
      label << (armor.color == 0 ? "R" : "B") << " rms=" << std::fixed
            << std::setprecision(2) << pose.reproj_rms_px << " d="
            << std::setprecision(3) << pose.distance_m;
      cv::putText(view, label.str(),
                  cv::Point2f(armor.corners[0].x + 6.0f,
                              armor.corners[0].y + 18.0f),
                  cv::FONT_HERSHEY_SIMPLEX, 0.5, reprojection_color, 1);
    }
    return view;
  }

  void saveSample(
      const std::shared_ptr<std_srvs::srv::Trigger::Response>& response) {
    if (!last_sample_.valid) {
      response->success = false;
      response->message = "还没有同帧检测+结果图，无法留样";
      return;
    }

    const auto& header = last_sample_.detection->header;
    const std::string stamp = fileStamp(header);
    const std::filesystem::path base_path =
        std::filesystem::path(save_dir_) / ("sample_" + stamp + ".png");
    const std::filesystem::path debug_path =
        std::filesystem::path(save_dir_) /
        ("sample_" + stamp + "_debug.png");
    const std::filesystem::path snapshot_path =
        std::filesystem::path(save_dir_) / ("sample_" + stamp + ".detect");

    const bool base_ok = cv::imwrite(base_path.string(), last_sample_.base_image);
    const bool debug_ok =
        cv::imwrite(debug_path.string(), last_sample_.debug_image);

    armor_pose::DetectionSnapshot snapshot;
    snapshot.stamp_sec = header.stamp.sec;
    snapshot.stamp_nanosec = header.stamp.nanosec;
    snapshot.frame_id = header.frame_id;
    snapshot.image_file = base_path.filename().string();
    snapshot.image_width = last_sample_.base_image.cols;
    snapshot.image_height = last_sample_.base_image.rows;
    snapshot.rotate = image_rotate_;

    snapshot.armors.reserve(last_sample_.detection->armors.size());
    for (const auto& armor : last_sample_.detection->armors) {
      armor_pose::ArmorDetectionSnapshot item;
      item.color = armor.color;
      for (std::size_t j = 0; j < 4; ++j) {
        item.corners[j] =
            cv::Point2f(armor.corners[j].x, armor.corners[j].y);
      }
      snapshot.armors.push_back(item);
    }

    snapshot.live_poses.reserve(last_sample_.poses.size());
    for (const auto& pose : last_sample_.poses) {
      armor_pose::LivePoseSnapshot live;
      live.has_live = true;
      live.valid = pose.valid;
      live.published = pose.published;
      live.rvec = pose.rvec;
      live.tvec = pose.tvec;
      live.reproj_rms_px = pose.reproj_rms_px;
      snapshot.live_poses.push_back(live);
    }

    std::string snapshot_error;
    const bool snapshot_ok = armor_pose::saveDetectionSnapshot(
        snapshot_path.string(), snapshot, snapshot_error);

    response->success = base_ok && debug_ok && snapshot_ok;
    std::ostringstream message;
    message << "留样文件: " << base_path.string() << " / "
            << debug_path.string() << " / " << snapshot_path.string();
    if (!base_ok || !debug_ok) message << "（图像写入失败）";
    if (!snapshot_ok) message << "（快照写入失败: " << snapshot_error << "）";
    response->message = message.str();
    RCLCPP_INFO(this->get_logger(), "%s", response->message.c_str());
  }

  armor_pose::CameraModel camera_;
  armor_pose::ArmorGeometry geometry_;
  std::string frame_id_override_;
  double max_reproj_rms_px_ = 0.0;
  bool log_pose_ = true;
  bool log_ambiguity_ = false;
  int image_rotate_ = 0;
  std::string save_dir_;

  std::map<FrameKey, DetectionFrame> det_frames_;
  std::map<FrameKey, sensor_msgs::msg::Image::SharedPtr> img_frames_;
  SampleFrame last_sample_;

  rclcpp::Subscription<armor_msgs::msg::ArmorDetection>::SharedPtr detection_sub_;
  rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr image_sub_;
  rclcpp::Publisher<armor_msgs::msg::ArmorPoseArray>::SharedPtr pose_pub_;
  rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr debug_pub_;
  rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr save_service_;
};

int main(int argc, char** argv) {
  rclcpp::init(argc, argv);
  try {
    auto node = std::make_shared<PoseNode>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
  } catch (const std::exception& e) {
    RCLCPP_FATAL(rclcpp::get_logger("armor_pose_node"), "启动失败: %s",
                 e.what());
    rclcpp::shutdown();
    return 1;
  }
}
