#include "armor_pose_core/snapshot_io.hpp"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>

namespace armor_pose {

namespace {

std::string trim(const std::string& value) {
  const auto begin = value.find_first_not_of(" \t\r\n");
  if (begin == std::string::npos) return {};
  const auto end = value.find_last_not_of(" \t\r\n");
  return value.substr(begin, end - begin + 1);
}

bool parseU32(const std::string& text, uint32_t& value) {
  unsigned long long parsed = 0;
  std::istringstream stream(text);
  if (!(stream >> parsed) || parsed > 0xFFFFFFFFull) return false;
  value = static_cast<uint32_t>(parsed);
  return true;
}

bool parseDouble(const std::string& text, double& value) {
  std::istringstream stream(text);
  if (!(stream >> value) || !std::isfinite(value)) return false;
  return true;
}

bool parsePoint(const std::string& text, int& index, double& x, double& y) {
  std::istringstream stream(text);
  if (!(stream >> index >> x >> y)) return false;
  return std::isfinite(x) && std::isfinite(y);
}

bool parseVec3(const std::string& text, cv::Vec3d& value) {
  std::istringstream stream(text);
  if (!(stream >> value[0] >> value[1] >> value[2])) return false;
  return std::isfinite(value[0]) && std::isfinite(value[1]) &&
         std::isfinite(value[2]);
}

}  // namespace

bool loadDetectionSnapshot(const std::string& path,
                           DetectionSnapshot& snapshot,
                           std::string& error) {
  std::ifstream input(path);
  if (!input) {
    error = "打开检测快照失败: " + path;
    return false;
  }

  snapshot = DetectionSnapshot{};
  std::vector<armor_pose::ArmorDetectionSnapshot> armors;
  std::vector<armor_pose::LivePoseSnapshot> live_poses;
  int current = -1;
  int declared_count = -1;

  std::string line;
  int line_number = 0;
  while (std::getline(input, line)) {
    ++line_number;
    const std::string stripped = trim(line);
    if (stripped.empty() || stripped[0] == '#') continue;

    std::istringstream stream(stripped);
    std::string key;
    if (!(stream >> key)) continue;

    std::string rest;
    std::getline(stream, rest);
    rest = trim(rest);

    std::string parse_error;
    if (key == "version") {
      // 预留版本号，当前只写 1。
    } else if (key == "stamp_sec") {
      if (!parseU32(rest, snapshot.stamp_sec)) parse_error = "stamp_sec 无效";
    } else if (key == "stamp_nanosec") {
      if (!parseU32(rest, snapshot.stamp_nanosec))
        parse_error = "stamp_nanosec 无效";
    } else if (key == "frame_id") {
      snapshot.frame_id = rest;
    } else if (key == "image_file") {
      snapshot.image_file = rest;
    } else if (key == "image_width") {
      if (!(std::istringstream(rest) >> snapshot.image_width))
        parse_error = "image_width 无效";
    } else if (key == "image_height") {
      if (!(std::istringstream(rest) >> snapshot.image_height))
        parse_error = "image_height 无效";
    } else if (key == "rotate") {
      if (!(std::istringstream(rest) >> snapshot.rotate))
        parse_error = "rotate 无效";
    } else if (key == "armor_count") {
      if (!(std::istringstream(rest) >> declared_count))
        parse_error = "armor_count 无效";
    } else if (key == "armor") {
      int index = 0;
      if (!(std::istringstream(rest) >> index)) {
        parse_error = "armor 索引无效";
      } else {
        armors.emplace_back();
        live_poses.emplace_back();
        current = static_cast<int>(armors.size()) - 1;
      }
    } else if (key == "color") {
      if (current < 0) {
        parse_error = "color 出现在 armor 块之外";
      } else if (rest == "red" || rest == "RED" || rest == "0") {
        armors[current].color = 0;
      } else if (rest == "blue" || rest == "BLUE" || rest == "1") {
        armors[current].color = 1;
      } else {
        parse_error = "color 只能是 red/blue/0/1";
      }
    } else if (key == "corner") {
      if (current < 0) {
        parse_error = "corner 出现在 armor 块之外";
      } else {
        int index = 0;
        double x = 0.0, y = 0.0;
        if (!parsePoint(rest, index, x, y) || index < 0 || index >= 4) {
          parse_error = "corner 格式应为: corner 0..3 x y";
        } else {
          armors[current].corners[index] =
              cv::Point2f(static_cast<float>(x), static_cast<float>(y));
        }
      }
    } else if (key == "live_valid") {
      if (current < 0) {
        parse_error = "live_valid 出现在 armor 块之外";
      } else {
        int value = 0;
        if (!(std::istringstream(rest) >> value)) {
          parse_error = "live_valid 无效";
        } else {
          live_poses[current].has_live = true;
          live_poses[current].valid = (value != 0);
        }
      }
    } else if (key == "live_published") {
      if (current < 0) {
        parse_error = "live_published 出现在 armor 块之外";
      } else {
        int value = 0;
        if (!(std::istringstream(rest) >> value)) {
          parse_error = "live_published 无效";
        } else {
          live_poses[current].has_live = true;
          live_poses[current].published = (value != 0);
        }
      }
    } else if (key == "live_rvec") {
      if (current < 0) {
        parse_error = "live_rvec 出现在 armor 块之外";
      } else if (!parseVec3(rest, live_poses[current].rvec)) {
        parse_error = "live_rvec 格式应为 3 个浮点数";
      } else {
        live_poses[current].has_live = true;
      }
    } else if (key == "live_tvec") {
      if (current < 0) {
        parse_error = "live_tvec 出现在 armor 块之外";
      } else if (!parseVec3(rest, live_poses[current].tvec)) {
        parse_error = "live_tvec 格式应为 3 个浮点数";
      } else {
        live_poses[current].has_live = true;
      }
    } else if (key == "live_rms") {
      if (current < 0) {
        parse_error = "live_rms 出现在 armor 块之外";
      } else if (!parseDouble(rest, live_poses[current].reproj_rms_px)) {
        parse_error = "live_rms 无效";
      } else {
        live_poses[current].has_live = true;
      }
    } else {
      // 忽略未知字段，方便以后扩展。
    }

    if (!parse_error.empty()) {
      error = "第 " + std::to_string(line_number) + " 行: " + parse_error;
      return false;
    }
  }

  if (declared_count >= 0 &&
      declared_count != static_cast<int>(armors.size())) {
    error = "armor_count 与实际 armor 块数量不一致";
    return false;
  }

  for (std::size_t i = 0; i < armors.size(); ++i) {
    if (armors[i].color > 1) {
      error = "第 " + std::to_string(i) + " 个装甲板颜色无效";
      return false;
    }
    for (const auto& p : armors[i].corners) {
      if (!std::isfinite(p.x) || !std::isfinite(p.y)) {
        error = "第 " + std::to_string(i) + " 个装甲板的角点无效";
        return false;
      }
    }
    if (!live_poses[i].has_live) {
      live_poses[i].valid = false;
      live_poses[i].published = false;
    }
    if (!live_poses[i].valid) live_poses[i].published = false;
  }

  snapshot.armors = std::move(armors);
  snapshot.live_poses = std::move(live_poses);
  error.clear();
  return true;
}

bool saveDetectionSnapshot(const std::string& path,
                           const DetectionSnapshot& snapshot,
                           std::string& error) {
  std::ofstream output(path);
  if (!output) {
    error = "写检测快照失败: " + path;
    return false;
  }

  output << "# ITL armor detection snapshot\n";
  output << "version 1\n";
  output << "stamp_sec " << static_cast<unsigned long long>(snapshot.stamp_sec)
         << "\n";
  output << "stamp_nanosec "
         << static_cast<unsigned long long>(snapshot.stamp_nanosec) << "\n";
  output << "frame_id " << snapshot.frame_id << "\n";
  output << "image_file " << snapshot.image_file << "\n";
  output << "image_width " << snapshot.image_width << "\n";
  output << "image_height " << snapshot.image_height << "\n";
  output << "rotate " << snapshot.rotate << "\n";
  output << "armor_count " << snapshot.armors.size() << "\n";
  output << std::setprecision(17);

  for (std::size_t i = 0; i < snapshot.armors.size(); ++i) {
    const auto& armor = snapshot.armors[i];
    output << "\narmor " << i << "\n";
    output << "color " << (armor.color == 0 ? "red" : "blue") << "\n";
    for (std::size_t j = 0; j < 4; ++j) {
      output << "corner " << j << " " << armor.corners[j].x << " "
             << armor.corners[j].y << "\n";
    }
    if (i < snapshot.live_poses.size() && snapshot.live_poses[i].has_live) {
      const auto& live = snapshot.live_poses[i];
      output << "live_valid " << (live.valid ? 1 : 0) << "\n";
      output << "live_published " << (live.published ? 1 : 0) << "\n";
      if (live.valid) {
        output << "live_rvec " << live.rvec[0] << " " << live.rvec[1] << " "
               << live.rvec[2] << "\n";
        output << "live_tvec " << live.tvec[0] << " " << live.tvec[1] << " "
               << live.tvec[2] << "\n";
        output << "live_rms " << live.reproj_rms_px << "\n";
      }
    }
  }

  if (!output.good()) {
    error = "写检测快照时发生 I/O 错误: " + path;
    return false;
  }
  error.clear();
  return true;
}

}  // namespace armor_pose
