// 离线复算：读取同帧检测快照和 camera.yml，用与位姿节点完全相同的核心库解算。
// 不依赖 ROS 2，可在没有相机的机器上复现实时结果。

#include <cmath>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

#include "armor_pose_core/camera_io.hpp"
#include "armor_pose_core/pose_solver.hpp"
#include "armor_pose_core/snapshot_io.hpp"

namespace {

struct Options {
  std::string camera;
  std::string snapshot;
  std::string image;
  std::string debug;
  double width = 0.135;
  double height = 0.055;
  double max_rms = 0.0;
  bool print_candidates = false;
  bool compare_live = true;
};

void printUsage() {
  std::cout
      << "用法:\n"
      << "  offline_pose --camera <camera.yml> --snapshot <sample.detect>\n"
      << "               [--width 0.135] [--height 0.055]\n"
      << "               [--max-rms 0.0] [--image <path>] [--debug <path>]\n"
      << "               [--print-candidates] [--no-compare]\n\n"
      << "参数:\n"
      << "  --width/--height      装甲板两灯条中心距/灯条长度，单位 m\n"
      << "  --max-rms             重投影 RMS 超过该值视为不可用，0 表示不过滤\n"
      << "  --image               覆写快照里记录的底图路径\n"
      << "  --debug               保存检测点/重投影点对照图\n"
      << "  --print-candidates    打印全部候选姿态，便于检查平面位姿歧义\n"
      << "  --no-compare          不比较快照中的实时输出\n";
}

bool parseDouble(const std::string& text, double& value) {
  std::istringstream stream(text);
  if (!(stream >> value) || !std::isfinite(value)) return false;
  return true;
}

bool takeValue(int argc, char** argv, int& index, const std::string& arg,
               const std::string& name, std::string& value) {
  const std::string prefix = name + "=";
  if (arg.rfind(prefix, 0) == 0) {
    value = arg.substr(prefix.size());
    return true;
  }
  if (arg == name) {
    if (index + 1 >= argc) return false;
    value = argv[++index];
    return true;
  }
  return false;
}

void drawDebug(const cv::Mat& base,
               const armor_pose::DetectionSnapshot& snapshot,
               const std::vector<std::vector<armor_pose::PoseCandidate>>& all,
               const std::string& path) {
  cv::Mat view = base.clone();
  for (std::size_t i = 0; i < snapshot.armors.size(); ++i) {
    const auto& armor = snapshot.armors[i];
    const cv::Scalar detection_color =
        armor.color == 0 ? cv::Scalar(0, 0, 255) : cv::Scalar(255, 0, 0);
    const cv::Scalar reprojection_color(255, 255, 0);

    for (std::size_t j = 0; j < 4; ++j) {
      cv::circle(view, armor.corners[j], 4, detection_color, cv::FILLED);
      cv::putText(view, std::to_string(j),
                  armor.corners[j] + cv::Point2f(5.0f, -5.0f),
                  cv::FONT_HERSHEY_SIMPLEX, 0.5, detection_color, 1);
      cv::line(view, armor.corners[j], armor.corners[(j + 3) % 4],
               detection_color, 1);
    }

    if (i < all.size() && !all[i].empty()) {
      const auto& best = all[i].front();
      for (std::size_t j = 0; j < 4; ++j) {
        cv::circle(view, best.reproj_points[j], 5, reprojection_color, 2);
        cv::line(view, armor.corners[j], best.reproj_points[j],
                 cv::Scalar(180, 180, 180), 1);
      }
      const cv::Point2f anchor = armor.corners[0] + cv::Point2f(6.0f, 18.0f);
      std::ostringstream label;
      label << (armor.color == 0 ? "R" : "B") << " rms="
            << std::fixed << std::setprecision(2) << best.reproj_rms_px
            << " d=" << std::setprecision(3) << best.distance_m;
      cv::putText(view, label.str(), anchor, cv::FONT_HERSHEY_SIMPLEX, 0.5,
                  reprojection_color, 1);
    }
  }

  std::filesystem::path output(path);
  if (!output.parent_path().empty()) {
    std::error_code ec;
    std::filesystem::create_directories(output.parent_path(), ec);
  }
  if (!cv::imwrite(output.string(), view)) {
    std::cerr << "警告: 写调试图失败: " << output.string() << "\n";
  } else {
    std::cout << "调试图: " << output.string() << "\n";
  }
}

void printPose(const std::string& prefix,
               const armor_pose::PoseCandidate& pose) {
  std::cout << prefix << " rvec=(" << pose.rvec[0] << ", " << pose.rvec[1]
            << ", " << pose.rvec[2] << ")"
            << " tvec=(" << pose.tvec[0] << ", " << pose.tvec[1] << ", "
            << pose.tvec[2] << ")"
            << " depth=" << pose.depth_m << " distance=" << pose.distance_m
            << " rms=" << pose.reproj_rms_px
            << " max=" << pose.reproj_max_px << "\n";
}

}  // namespace

int main(int argc, char** argv) {
  Options options;
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    std::string value;
    if (arg == "--help" || arg == "-h") {
      printUsage();
      return 0;
    } else if (takeValue(argc, argv, i, arg, "--camera", value)) {
      options.camera = value;
    } else if (takeValue(argc, argv, i, arg, "--snapshot", value)) {
      options.snapshot = value;
    } else if (takeValue(argc, argv, i, arg, "--image", value)) {
      options.image = value;
    } else if (takeValue(argc, argv, i, arg, "--debug", value)) {
      options.debug = value;
    } else if (takeValue(argc, argv, i, arg, "--width", value)) {
      if (!parseDouble(value, options.width)) {
        std::cerr << "--width 无效: " << value << "\n";
        return 2;
      }
    } else if (takeValue(argc, argv, i, arg, "--height", value)) {
      if (!parseDouble(value, options.height)) {
        std::cerr << "--height 无效: " << value << "\n";
        return 2;
      }
    } else if (takeValue(argc, argv, i, arg, "--max-rms", value)) {
      if (!parseDouble(value, options.max_rms)) {
        std::cerr << "--max-rms 无效: " << value << "\n";
        return 2;
      }
    } else if (arg == "--print-candidates") {
      options.print_candidates = true;
    } else if (arg == "--no-compare") {
      options.compare_live = false;
    } else {
      std::cerr << "未知参数: " << arg << "\n";
      printUsage();
      return 2;
    }
  }

  if (options.camera.empty() || options.snapshot.empty()) {
    std::cerr << "必须提供 --camera 和 --snapshot\n";
    printUsage();
    return 2;
  }

  const std::string camera_path = armor_pose::expandUserPath(options.camera);
  const std::string snapshot_path =
      armor_pose::expandUserPath(options.snapshot);

  armor_pose::CameraModel camera;
  std::string error;
  if (!armor_pose::loadCameraModel(camera_path, camera, error)) {
    std::cerr << "加载相机参数失败: " << error << "\n";
    return 1;
  }

  armor_pose::DetectionSnapshot snapshot;
  if (!armor_pose::loadDetectionSnapshot(snapshot_path, snapshot, error)) {
    std::cerr << "加载检测快照失败: " << error << "\n";
    return 1;
  }

  armor_pose::ArmorGeometry geometry;
  geometry.light_spacing_m = options.width;
  geometry.light_length_m = options.height;
  const auto object_points = armor_pose::armorObjectPoints(geometry);

  std::cout << std::fixed << std::setprecision(6);
  std::cout << "camera: " << camera_path << "\n";
  std::cout << "snapshot: " << snapshot_path << "\n";
  std::cout << "frame_id=" << snapshot.frame_id
            << " stamp=" << snapshot.stamp_sec << "." << snapshot.stamp_nanosec
            << "\n";
  std::cout << "image=" << snapshot.image_file << " (" << snapshot.image_width
            << "x" << snapshot.image_height << ", rotate=" << snapshot.rotate
            << ")\n";
  std::cout << "armors=" << snapshot.armors.size() << "\n";
  std::cout << "object_points:";
  for (const auto& p : object_points) {
    std::cout << " (" << p.x << "," << p.y << "," << p.z << ")";
  }
  std::cout << "\n";

  std::vector<std::vector<armor_pose::PoseCandidate>> all_candidates;
  all_candidates.reserve(snapshot.armors.size());
  bool any_pose = false;
  bool comparison_mismatch = false;

  for (std::size_t i = 0; i < snapshot.armors.size(); ++i) {
    const auto& armor = snapshot.armors[i];
    std::cout << "\narmor " << i << " color="
              << (armor.color == 0 ? "red" : "blue") << " corners:";
    for (const auto& p : armor.corners) {
      std::cout << " (" << p.x << "," << p.y << ")";
    }
    std::cout << "\n";

    auto candidates = armor_pose::solveArmorPoseCandidates(
        armor.corners, camera, geometry, &error);
    all_candidates.push_back(candidates);
    if (candidates.empty()) {
      std::cout << "  无可用解: " << error << "\n";
    } else {
      any_pose = true;
      const auto& best = candidates.front();
      std::cout << "  candidates=" << candidates.size() << "\n";
      std::cout << "  best: ";
      printPose("", best);
      if (options.print_candidates) {
        for (std::size_t j = 1; j < candidates.size(); ++j) {
          printPose("  alt" + std::to_string(j) + ":", candidates[j]);
        }
      }
      if (options.max_rms > 0.0 && best.reproj_rms_px > options.max_rms) {
        std::cout << "  would_publish=0 (RMS > " << options.max_rms << ")\n";
      } else {
        std::cout << "  would_publish=1\n";
      }
    }

    if (options.compare_live && i < snapshot.live_poses.size() &&
        snapshot.live_poses[i].has_live) {
      const auto& live = snapshot.live_poses[i];
      if (live.valid && candidates.empty()) {
        std::cout << "  compare: 不一致（实时有解，离线无解）\n";
        comparison_mismatch = true;
      } else if (!live.valid && !candidates.empty()) {
        std::cout << "  compare: 不一致（实时无解，离线有解）\n";
        comparison_mismatch = true;
      } else if (live.valid && !candidates.empty()) {
        const auto& best = candidates.front();
        const double dr = cv::norm(best.rvec - live.rvec);
        const double dt = cv::norm(best.tvec - live.tvec);
        const double de = std::abs(best.reproj_rms_px - live.reproj_rms_px);
        const bool same = dr < 1e-6 && dt < 1e-6 && de < 1e-6;
        std::cout << "  live: rvec=(" << live.rvec[0] << ", " << live.rvec[1]
                  << ", " << live.rvec[2] << ") tvec=(" << live.tvec[0] << ", "
                  << live.tvec[1] << ", " << live.tvec[2]
                  << ") rms=" << live.reproj_rms_px << "\n";
        std::cout << "  compare: max|drvec|=" << dr << " max|dtvec|=" << dt
                  << " max|drms|=" << de << " -> "
                  << (same ? "一致" : "不一致") << "\n";
        if (!same) comparison_mismatch = true;
      } else {
        std::cout << "  compare: 一致（实时与离线都无解）\n";
      }
    }
  }

  if (snapshot.armors.empty()) {
    std::cout << "\n本帧无检测目标，位姿数组应为空。\n";
  }

  if (!options.debug.empty()) {
    std::filesystem::path image_path;
    if (!options.image.empty()) {
      image_path = armor_pose::expandUserPath(options.image);
    } else if (!snapshot.image_file.empty()) {
      image_path = snapshot.image_file;
      if (image_path.is_relative()) {
        image_path = std::filesystem::path(snapshot_path).parent_path() /
                     image_path;
      }
    }
    if (image_path.empty()) {
      std::cerr << "警告: 快照没有 image_file，也未提供 --image，跳过调试图\n";
    } else {
      cv::Mat base = cv::imread(image_path.string(), cv::IMREAD_COLOR);
      if (base.empty()) {
        std::cerr << "警告: 读不到调试图底图: " << image_path.string() << "\n";
      } else {
        drawDebug(base, snapshot, all_candidates, options.debug);
      }
    }
  }

  if (snapshot.armors.empty()) {
    return 0;
  }
  if (comparison_mismatch) {
    std::cout << "\n实时/离线结果不一致，请检查 camera.yml、装甲板尺寸和点序。\n";
    return 3;
  }
  return any_pose ? 0 : 1;
}
