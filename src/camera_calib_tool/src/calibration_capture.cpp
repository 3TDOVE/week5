// 棋盘格采集节点：订阅相机原图，实时检测 9x6 内角点，按 s 或服务保存
// 转正后的棋盘格图片（以及同帧角点元信息）。
//
// 用法：
//   ros2 run camera_calib_tool calibration_capture \
//     --ros-args -p save_dir:=$HOME/calibration/images -p rotate:=1
// 保存一张：
//   ros2 service call /calibration_capture/save std_srvs/srv/Trigger

#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include <opencv2/opencv.hpp>

#include <cv_bridge/cv_bridge.hpp>
#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <std_msgs/msg/header.hpp>
#include <std_srvs/srv/trigger.hpp>

#include "camera_calib_tool/chessboard.hpp"
#include "camera_calib_tool/path_utils.hpp"

class CalibrationCapture : public rclcpp::Node {
public:
  CalibrationCapture() : rclcpp::Node("calibration_capture") {
    declare_parameter("image_topic", "/camera/image_raw");
    declare_parameter("save_dir", "~/calibration/images");
    declare_parameter("cols", 9);
    declare_parameter("rows", 6);
    declare_parameter("square_size_m", 0.025);
    declare_parameter("rotate", 1);
    declare_parameter("show_preview", true);
    declare_parameter("auto_save", false);
    declare_parameter("auto_save_interval_sec", 1.0);
    declare_parameter("max_images", 0);
    declare_parameter("preview_scale", 0.5);
    declare_parameter("window_name", "calibration_capture");

    image_topic_ = get_parameter("image_topic").as_string();
    save_dir_ = camera_calib::expandUserPath(
        get_parameter("save_dir").as_string());
    cols_ = get_parameter("cols").as_int();
    rows_ = get_parameter("rows").as_int();
    square_size_ = get_parameter("square_size_m").as_double();
    rotate_ = get_parameter("rotate").as_int();
    show_preview_ = get_parameter("show_preview").as_bool();
    auto_save_ = get_parameter("auto_save").as_bool();
    auto_save_interval_sec_ =
        get_parameter("auto_save_interval_sec").as_double();
    max_images_ = get_parameter("max_images").as_int();
    preview_scale_ = get_parameter("preview_scale").as_double();
    window_name_ = get_parameter("window_name").as_string();

    if (cols_ <= 1 || rows_ <= 1 || square_size_ <= 0.0) {
      throw std::runtime_error("棋盘格参数无效");
    }
    if (rotate_ < 0 || rotate_ > 3) {
      throw std::runtime_error("rotate 只能是 0/1/2/3");
    }
    if (preview_scale_ <= 0.0) preview_scale_ = 0.5;

    std::error_code ec;
    std::filesystem::create_directories(save_dir_, ec);
    if (ec) {
      RCLCPP_WARN(get_logger(), "创建保存目录失败: %s (%s)",
                  save_dir_.c_str(), ec.message().c_str());
    }

    subscription_ = create_subscription<sensor_msgs::msg::Image>(
        image_topic_, rclcpp::SensorDataQoS().keep_last(1),
        std::bind(&CalibrationCapture::onImage, this, std::placeholders::_1));

    service_ = create_service<std_srvs::srv::Trigger>(
        "~/save",
        [this](const std::shared_ptr<std_srvs::srv::Trigger::Request>,
               std::shared_ptr<std_srvs::srv::Trigger::Response> response) {
          std::string message;
          response->success = saveCurrent(message);
          response->message = message;
        });

    last_save_time_ = std::chrono::steady_clock::now();

    RCLCPP_INFO(get_logger(),
                "棋盘格采集启动: 订阅 %s；%dx%d 内角点，方格 %.3f m；"
                "rotate=%d；save_dir=%s",
                image_topic_.c_str(), cols_, rows_, square_size_, rotate_,
                save_dir_.c_str());
    RCLCPP_INFO(get_logger(),
                "保存: 窗口按 s，或 ros2 service call /calibration_capture/save "
                "std_srvs/srv/Trigger");
  }

private:
  void onImage(const sensor_msgs::msg::Image::SharedPtr msg) {
    if (!msg || msg->width == 0 || msg->height == 0 || msg->data.empty()) {
      RCLCPP_ERROR(get_logger(), "收到空图/异常帧，跳过");
      return;
    }

    cv::Mat raw;
    try {
      raw = cv_bridge::toCvShare(msg, "bgr8")->image.clone();
    } catch (const std::exception& e) {
      RCLCPP_ERROR(get_logger(), "图像转换失败: %s", e.what());
      return;
    }

    cv::Mat rotated;
    if (!camera_calib::rotateImage(raw, rotate_, rotated)) {
      RCLCPP_ERROR(get_logger(), "rotate=%d 无效", rotate_);
      return;
    }

    cv::Mat gray;
    cv::cvtColor(rotated, gray, cv::COLOR_BGR2GRAY);
    std::vector<cv::Point2f> corners;
    const cv::Size pattern(cols_, rows_);
    const bool found =
        camera_calib::findChessboard(gray, pattern, corners, false);

    // 保存的是干净图；检测结果只画在预览副本上
    latest_image_ = rotated;
    latest_corners_ = corners;
    latest_has_board_ = found;
    latest_header_ = msg->header;

    cv::Mat view = rotated.clone();
    drawOverlay(view, corners, found);

    if (auto_save_ && found && canSave()) {
      const auto now = std::chrono::steady_clock::now();
      const double elapsed =
          std::chrono::duration<double>(now - last_save_time_).count();
      if (elapsed >= auto_save_interval_sec_) {
        std::string message;
        if (saveCurrent(message)) {
          last_save_time_ = now;
          RCLCPP_INFO(get_logger(), "%s", message.c_str());
        }
      }
    }

    if (show_preview_) {
      cv::Mat preview;
      if (std::abs(preview_scale_ - 1.0) > 1e-6) {
        cv::resize(view, preview, cv::Size(), preview_scale_,
                   preview_scale_);
      } else {
        preview = view;
      }
      try {
        cv::imshow(window_name_, preview);
        const int key = cv::waitKey(1);
        if (key == 's' || key == 'S') {
          std::string message;
          const bool ok = saveCurrent(message);
          RCLCPP_INFO(get_logger(), "%s", message.c_str());
        } else if (key == 'q' || key == 'Q') {
          rclcpp::shutdown();
        }
      } catch (const cv::Exception& e) {
        show_preview_ = false;
        RCLCPP_WARN(get_logger(),
                    "无法显示预览（%s），后续只用服务保存当前帧", e.what());
      }
    }
  }

  void drawOverlay(cv::Mat& image,
                   const std::vector<cv::Point2f>& corners,
                   bool found) const {
    if (found) {
      cv::drawChessboardCorners(image, cv::Size(cols_, rows_), corners, true);
    }
    const std::string status = found ? "BOARD OK" : "NO BOARD";
    const cv::Scalar color = found ? cv::Scalar(0, 200, 0) : cv::Scalar(0, 0, 255);
    cv::putText(image, status, cv::Point(20, 40), cv::FONT_HERSHEY_SIMPLEX,
                1.0, color, 2);
    std::ostringstream count;
    count << "saved " << saved_count_ << " / "
          << (max_images_ > 0 ? std::to_string(max_images_) : std::string("inf"))
          << "  [s=save, q=quit]";
    cv::putText(image, count.str(), cv::Point(20, 80),
                cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(255, 255, 255), 2);
  }

  bool canSave() const {
    return max_images_ <= 0 || saved_count_ < max_images_;
  }

  bool saveCurrent(std::string& message) {
    if (!latest_has_board_) {
      message = "当前帧没有检测到棋盘格，未保存";
      return false;
    }
    if (!canSave()) {
      message = "已达到 max_images，未保存";
      return false;
    }

    std::ostringstream name;
    name << "calib_" << std::setw(3) << std::setfill('0')
         << (saved_count_ + 1) << "_" << latest_header_.stamp.sec << "_"
         << std::setw(9) << std::setfill('0')
         << latest_header_.stamp.nanosec << ".png";
    const std::string filename = name.str();
    const std::filesystem::path image_path =
        std::filesystem::path(save_dir_) / filename;
    if (!cv::imwrite(image_path.string(), latest_image_)) {
      message = "写图失败: " + image_path.string();
      return false;
    }

    // 同帧元信息，便于追溯；离线标定只读 PNG。
    const std::filesystem::path meta_path =
        std::filesystem::path(save_dir_) / (name.str().substr(0, name.str().size() - 4) + ".yaml");
    std::ofstream meta(meta_path);
    if (meta) {
      meta << "image_file: " << filename << "\n";
      meta << "width: " << latest_image_.cols << "\n";
      meta << "height: " << latest_image_.rows << "\n";
      meta << "rotate: " << rotate_ << "\n";
      meta << "cols: " << cols_ << "\n";
      meta << "rows: " << rows_ << "\n";
      meta << std::setprecision(17);
      meta << "square_size_m: " << square_size_ << "\n";
      meta << "header:\n";
      meta << "  stamp_sec: " << latest_header_.stamp.sec << "\n";
      meta << "  stamp_nanosec: " << latest_header_.stamp.nanosec << "\n";
      meta << "  frame_id: " << latest_header_.frame_id << "\n";
      meta << "corners:\n";
      for (const auto& p : latest_corners_) {
        meta << "  - [" << p.x << ", " << p.y << "]\n";
      }
    }

    ++saved_count_;
    message = "已保存第 " + std::to_string(saved_count_) + " 张: " +
              image_path.string();
    return true;
  }

  std::string image_topic_;
  std::string save_dir_;
  int cols_ = 9;
  int rows_ = 6;
  double square_size_ = 0.025;
  int rotate_ = 1;
  bool show_preview_ = true;
  bool auto_save_ = false;
  double auto_save_interval_sec_ = 1.0;
  int max_images_ = 0;
  double preview_scale_ = 0.5;
  std::string window_name_;

  cv::Mat latest_image_;
  std::vector<cv::Point2f> latest_corners_;
  bool latest_has_board_ = false;
  std_msgs::msg::Header latest_header_;
  int saved_count_ = 0;
  std::chrono::steady_clock::time_point last_save_time_;

  rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr subscription_;
  rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr service_;
};

int main(int argc, char** argv) {
  rclcpp::init(argc, argv);
  try {
    auto node = std::make_shared<CalibrationCapture>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
  } catch (const std::exception& e) {
    RCLCPP_FATAL(rclcpp::get_logger("calibration_capture"), "启动失败: %s",
                 e.what());
    rclcpp::shutdown();
    return 1;
  }
}
