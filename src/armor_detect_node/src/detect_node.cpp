// ROS2 检测节点：订阅相机图像 → 调核心库 → 副本画图 → 发布检测消息 + 结果图
// 分工原则：rclcpp / cv_bridge 只允许出现在这一层；核心库保持解耦（课程 6.1 节）
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <functional>
#include <iomanip>
#include <iostream>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include <opencv2/opencv.hpp>

#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <std_srvs/srv/trigger.hpp>
#include <cv_bridge/cv_bridge.hpp>   // Jazzy 版：include 目录已含 cv_bridge/，所以这里只写两层

#include "armor_msgs/msg/armor.hpp"
#include "armor_msgs/msg/armor_detection.hpp"
#include "armor_detector_core/detector.h"

class DetectNode : public rclcpp::Node {
public:
  DetectNode() : rclcpp::Node("armor_detect_node") {
    // ---- 参数（README 里说明；运行时可用 --ros-args -p 覆盖）----
    this->declare_parameter("image_topic", "/image_raw");   // 相机图像话题
    this->declare_parameter("params_file", "");             // 实机参数文件路径
    this->declare_parameter("save_dir", "/tmp/armor_save"); // 留样保存目录
    this->declare_parameter("log_period", 100);             // 每 N 帧打一次耗时统计
    this->declare_parameter("rotate", 0);                   // 相机横装时旋转：0=不转 1=顺90° 2=180° 3=逆90°

    const std::string topic = this->get_parameter("image_topic").as_string();
    const std::string params_file = this->get_parameter("params_file").as_string();
    save_dir_ = this->get_parameter("save_dir").as_string();
    log_period_ = this->get_parameter("log_period").as_int();
    rotate_code_ = this->get_parameter("rotate").as_int();

    std::error_code ec;
    std::filesystem::create_directories(save_dir_, ec);

    // ---- 加载参数文件（失败用默认值，不崩溃）----
    if (!params_file.empty()) {
      if (armor_detector::loadParams(params_file, params_))
        RCLCPP_INFO(this->get_logger(), "参数文件已加载: %s", params_file.c_str());
      else
        RCLCPP_WARN(this->get_logger(), "参数文件加载失败，使用默认参数");
    }

    // ---- 订阅原图：显式 keep_last(1)（课程 6.3 节：必须显式设置，默认深度是 5）----
    sub_ = this->create_subscription<sensor_msgs::msg::Image>(
        topic, rclcpp::SensorDataQoS().keep_last(1),
        std::bind(&DetectNode::onImage, this, std::placeholders::_1));

    // ---- 发布检测消息（深度 10，README 说明理由）----
    pub_ = this->create_publisher<armor_msgs::msg::ArmorDetection>("armor_detection", 10);

    // ---- 发布结果图（课程 6.3 状态表要求"结果图话题"）----
    pub_img_ = this->create_publisher<sensor_msgs::msg::Image>(
        "armor_detection/result_image", rclcpp::SensorDataQoS());

    // ---- 留样服务：命令行一键触发，不依赖窗口焦点（演示更稳）----
    save_srv_ = this->create_service<std_srvs::srv::Trigger>(
        "~/save_snapshot",
        [this](const std::shared_ptr<std_srvs::srv::Trigger::Request>,
               std::shared_ptr<std_srvs::srv::Trigger::Response> response) {
          {
            std::lock_guard<std::mutex> lock(save_mutex_);
            save_requested_ = true;
          }
          response->success = true;
          response->message = "已请求留样，将在下一帧保存到 save_dir";
        });

    RCLCPP_INFO(this->get_logger(),
                "检测节点启动：订阅 %s (keep_last(1))；发布 armor_detection 与结果图",
                topic.c_str());
  }

private:
  void onImage(const sensor_msgs::msg::Image::SharedPtr msg) {
    // ===== 状态A：空图 / 异常帧 → 记错误日志并跳过，不发布（课程 6.3 状态表）=====
    if (!msg || msg->width == 0 || msg->height == 0 || msg->data.empty()) {
      RCLCPP_ERROR(this->get_logger(), "收到空图/异常帧，跳过本帧");
      return;
    }

    // ===== 消息 → 图像（cv_bridge 只在这一层出现；编码语义首次联调需验证）=====
    cv::Mat img;
    try {
      img = cv_bridge::toCvShare(msg, "bgr8")->image;
    } catch (const std::exception& e) {
      RCLCPP_ERROR(this->get_logger(), "图像转换失败: %s，跳过本帧", e.what());
      return;
    }

    // 可选旋转（相机横装时用）：把画面转正再检测，保证"灯条竖直"的先验成立
    if (rotate_code_ == 1) {
      cv::Mat r;
      cv::rotate(img, r, cv::ROTATE_90_CLOCKWISE);
      img = r;
    } else if (rotate_code_ == 2) {
      cv::Mat r;
      cv::rotate(img, r, cv::ROTATE_180);
      img = r;
    } else if (rotate_code_ == 3) {
      cv::Mat r;
      cv::rotate(img, r, cv::ROTATE_90_COUNTERCLOCKWISE);
      img = r;
    }

    const auto t0 = std::chrono::steady_clock::now();

    // ===== 调核心库（无状态；有目标/无目标都继续处理）=====
    auto targets = armor_detector::detect(img, params_);

    // ---- 副本绘图（课程 6.2 节：必须先 clone，const 挡不住 OpenCV 原地写像素）----
    cv::Mat view = img.clone();
    drawTargets(view, targets);
    cv::imshow("armor_detect", view);

    // ---- 按键：s=留样一帧（同一次回调内成对写出）；q=退出 ----
    const int key = cv::waitKey(1);
    if (key == 's' || key == 'S') saveSample(img, view, targets, msg);
    if (key == 'q' || key == 'Q') rclcpp::shutdown();

    // ---- 留样服务触发（与按键等价，命令行可调）----
    {
      std::lock_guard<std::mutex> lock(save_mutex_);
      if (save_requested_) {
        save_requested_ = false;
        saveSample(img, view, targets, msg);
      }
    }

    // ===== 检测消息：一帧一条，透传 header；无目标时 armors 为空数组 =====
    armor_msgs::msg::ArmorDetection out;
    out.header = msg->header;                          // 契约A：透传，原样复制
    for (const auto& t : targets) {
      armor_msgs::msg::Armor arm;
      arm.color = (t.color == armor_detector::ArmorColor::RED)
                      ? armor_msgs::msg::Armor::RED
                      : armor_msgs::msg::Armor::BLUE;
      for (size_t i = 0; i < 4 && i < t.corners.size(); ++i) {
        arm.corners[i].x = static_cast<float>(t.corners[i].x);   // Point32：浮点像素坐标
        arm.corners[i].y = static_cast<float>(t.corners[i].y);
        arm.corners[i].z = 0.0f;                                 // z 填 0
      }
      out.armors.push_back(arm);
    }
    pub_->publish(out);                                // 无目标也发布（空数组）

    // ===== 结果图话题：沿用同一 header（课程 6.2 节第 4 点）=====
    auto result_msg = std::make_unique<sensor_msgs::msg::Image>();
    cv_bridge::CvImage(msg->header, "bgr8", view).toImageMsg(*result_msg);
    pub_img_->publish(std::move(result_msg));

    // ---- 耗时统计（README 性能表数据）----
    const auto t1 = std::chrono::steady_clock::now();
    const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    ++frame_count_;
    sum_ms_ += ms;
    max_ms_ = std::max(max_ms_, ms);
    if (frame_count_ % log_period_ == 0) {
      RCLCPP_INFO(this->get_logger(), "已处理 %d 帧: 平均 %.2f ms, 最大 %.2f ms, 本帧目标 %d 个",
                  frame_count_, sum_ms_ / frame_count_, max_ms_, static_cast<int>(targets.size()));
    }
  }

  void drawTargets(cv::Mat& view,
                   const std::vector<armor_detector::ArmorTarget>& targets) {
    for (const auto& t : targets) {
      const cv::Scalar col = (t.color == armor_detector::ArmorColor::RED)
                                 ? cv::Scalar(0, 0, 255)    // BGR：红
                                 : cv::Scalar(255, 0, 0);   // BGR：蓝
      if (t.corners.size() == 4) {
        for (int i = 0; i < 4; ++i)
          cv::line(view, t.corners[i], t.corners[(i + 1) % 4], col, 2);
        for (int i = 0; i < 4; ++i)
          cv::putText(view, std::to_string(i), t.corners[i] + cv::Point2f(4, -4),
                      cv::FONT_HERSHEY_SIMPLEX, 0.6, col, 2);
      }
    }
  }

  // 同帧留样（课程 6.2 节第 5 点：同一次回调内成对写出，仅在触发时执行）
  void saveSample(const cv::Mat& img, const cv::Mat& view,
                  const std::vector<armor_detector::ArmorTarget>& targets,
                  const sensor_msgs::msg::Image::SharedPtr msg) {
    const std::string name = std::to_string(msg->header.stamp.sec) + "_" +
                             std::to_string(msg->header.stamp.nanosec);
    const std::string img_path = save_dir_ + "/frame_" + name + ".png";         // 原图（无损）
    const std::string res_path = save_dir_ + "/frame_" + name + "_result.png";  // 结果图
    const bool ok1 = cv::imwrite(img_path, img);
    const bool ok2 = cv::imwrite(res_path, view);
    RCLCPP_INFO(this->get_logger(), "留样: %s (%s) / %s (%s)",
                img_path.c_str(), ok1 ? "ok" : "FAIL",
                res_path.c_str(), ok2 ? "ok" : "FAIL");

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "[留样] header stamp: " << msg->header.stamp.sec << "."
              << msg->header.stamp.nanosec << "  frame_id: " << msg->header.frame_id << "\n";
    for (const auto& t : targets) {
      std::cout << "[留样] " << (t.color == armor_detector::ArmorColor::RED ? "red" : "blue")
                << ":";
      for (size_t i = 0; i < t.corners.size(); ++i)
        std::cout << " " << i << "=(" << t.corners[i].x << "," << t.corners[i].y << ")";
      std::cout << "\n";
    }
  }

  rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr sub_;
  rclcpp::Publisher<armor_msgs::msg::ArmorDetection>::SharedPtr pub_;
  rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr pub_img_;
  rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr save_srv_;
  std::mutex save_mutex_;
  bool save_requested_{false};
  armor_detector::DetectParams params_;
  std::string save_dir_;
  int log_period_ = 100;
  int rotate_code_{0};
  int frame_count_ = 0;
  double sum_ms_ = 0.0;
  double max_ms_ = 0.0;
};

int main(int argc, char** argv) {
  rclcpp::init(argc, argv);                      // 初始化 ROS2
  rclcpp::spin(std::make_shared<DetectNode>());  // 事件循环：等消息来（Ctrl+C 退出）
  rclcpp::shutdown();
  return 0;
}
