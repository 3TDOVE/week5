// 离线工具：对单张图片执行与 ROS 节点完全相同的检测 + PnP，
// 输出简单 key=value 文本，便于批量验证和调参。
//
// 用法：
//   ros2 run target_board_pose offline_target_pose <image> \
//     [--camera camera.yml] [--outer-size 0.150] [--inner-size 0.114] \
//     [--rotate 0] [--debug out.png] [--no-inner]

#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>

#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

#include "target_board_pose/board_detector.hpp"
#include "target_board_pose/camera_model.hpp"
#include "target_board_pose/pose_estimator.hpp"
#include "target_board_pose/visualization.hpp"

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

void printUsage() {
  std::cerr
      << "用法: offline_target_pose <image> [--camera camera.yml] "
         "[--outer-size m] [--inner-size m] [--rotate 0|1|2|3] "
         "[--debug out.png] [--max-reproj px] [--no-inner]\n";
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 2) {
    printUsage();
    return 1;
  }

  std::string image_path = argv[1];
  std::string camera_path = "~/armor_ws/config/camera.yml";
  std::string debug_path;
  double outer_size_m = 0.150;
  double inner_size_m = 0.114;
  int rotate_code = 0;
  double max_reproj_rms = 3.0;
  bool use_inner = true;

  for (int i = 2; i < argc; ++i) {
    const std::string argument = argv[i];
    if (argument == "--help" || argument == "-h") {
      printUsage();
      return 0;
    }
    const auto nextValue = [&](const std::string& name) -> std::string {
      if (i + 1 >= argc) {
        std::cerr << "缺少参数值: " << name << "\n";
        std::exit(1);
      }
      return argv[++i];
    };
    try {
      if (argument == "--camera") {
        camera_path = nextValue(argument);
      } else if (argument == "--outer-size") {
        outer_size_m = std::stod(nextValue(argument));
      } else if (argument == "--inner-size") {
        inner_size_m = std::stod(nextValue(argument));
      } else if (argument == "--rotate") {
        rotate_code = std::stoi(nextValue(argument));
      } else if (argument == "--debug") {
        debug_path = nextValue(argument);
      } else if (argument == "--max-reproj") {
        max_reproj_rms = std::stod(nextValue(argument));
      } else if (argument == "--no-inner") {
        use_inner = false;
      } else {
        std::cerr << "未知参数: " << argument << "\n";
        printUsage();
        return 1;
      }
    } catch (const std::exception& e) {
      std::cerr << "参数解析失败: " << argument << ": " << e.what() << "\n";
      return 1;
    }
  }

  target_board_pose::CameraModel camera;
  std::string error;
  if (!target_board_pose::loadCameraModel(camera_path, camera, error)) {
    std::cerr << error << "\n";
    return 1;
  }
  target_board_pose::BoardGeometry geometry;
  geometry.outer_size_m = outer_size_m;
  geometry.inner_size_m = inner_size_m;
  if (!geometry.valid()) {
    std::cerr << "目标板尺寸无效: 需要 0 < inner < outer\n";
    return 1;
  }

  cv::Mat image = cv::imread(image_path, cv::IMREAD_COLOR);
  if (image.empty()) {
    std::cerr << "读取图片失败: " << image_path << "\n";
    return 1;
  }
  image = rotateImage(image, rotate_code);

  target_board_pose::BoardDetector detector;
  const target_board_pose::BoardDetection detection = detector.detect(image);
  target_board_pose::PoseEstimator estimator(camera, geometry, max_reproj_rms,
                                             use_inner);
  const target_board_pose::PoseResult pose = estimator.solve(detection);

  std::cout << "found=" << (detection.found ? 1 : 0) << "\n";
  if (!detection.found) {
    std::cout << "pose_valid=0\n";
    if (!debug_path.empty()) {
      cv::Mat debug = target_board_pose::renderDebugImage(
          image, detection, pose, camera, geometry);
      cv::imwrite(debug_path, debug);
    }
    return 0;
  }

  std::cout << "outer_detected=" << (detection.has_outer ? 1 : 0) << "\n";
  std::cout << "inner_detected=" << (detection.has_inner ? 1 : 0) << "\n";
  std::cout << "pose_valid=" << (pose.valid ? 1 : 0) << "\n";
  if (pose.valid) {
    std::cout << "model=" << pose.model << "\n";
    std::cout << std::setprecision(10) << "rvec=" << pose.rvec[0] << ","
              << pose.rvec[1] << "," << pose.rvec[2] << "\n";
    std::cout << std::setprecision(10) << "tvec=" << pose.tvec[0] << ","
              << pose.tvec[1] << "," << pose.tvec[2] << "\n";
    std::cout << std::fixed << std::setprecision(6)
              << "distance_m=" << pose.distance_m << "\n"
              << "depth_m=" << pose.depth_m << "\n"
              << "reproj_rms_px=" << pose.reproj_rms_px << "\n"
              << "reproj_max_px=" << pose.reproj_max_px << "\n";
  }

  if (!debug_path.empty()) {
    cv::Mat debug = target_board_pose::renderDebugImage(
        image, detection, pose, camera, geometry);
    if (!cv::imwrite(debug_path, debug)) {
      std::cerr << "保存调试图失败: " << debug_path << "\n";
      return 1;
    }
  }
  return 0;
}
