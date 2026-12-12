#include "armor_detector_core/params.h"

#include <fstream>
#include <iostream>
#include <sstream>

namespace armor_detector {

bool loadParams(const std::string& path, DetectParams& p) {
  std::ifstream fin(path);
  if (!fin.is_open()) {
    std::cerr << "[params] 无法打开参数文件: " << path << std::endl;
    return false;
  }

  std::string line;
  int lineno = 0;
  while (std::getline(fin, line)) {   // 每次读一行
    ++lineno;
    if (!line.empty() && line.back() == '\r') line.pop_back();  // 兼容 Windows 换行
    if (line.empty() || line[0] == '#') continue;               // 跳过空行与注释

    std::istringstream iss(line);
    std::string key;
    if (!(iss >> key)) {
      std::cerr << "[params] 第 " << lineno << " 行无法解析: " << line << std::endl;
      continue;
    }

    // debug_dir 是字符串，单独处理
    if (key == "debug_dir") {
      std::string dir;
      if (iss >> dir) p.debug_dir = dir;
      continue;
    }

    double value;
    if (!(iss >> value)) {
      std::cerr << "[params] 第 " << lineno << " 行缺少数值(格式: 键 值): " << line << std::endl;
      continue;
    }

    // 逐个键匹配（int 型参数显式转换，避免隐式截断的歧义）
    if      (key == "red_h1_min")        p.red_h1_min = static_cast<int>(value);
    else if (key == "red_h1_max")        p.red_h1_max = static_cast<int>(value);
    else if (key == "red_h2_min")        p.red_h2_min = static_cast<int>(value);
    else if (key == "red_h2_max")        p.red_h2_max = static_cast<int>(value);
    else if (key == "blue_h_min")        p.blue_h_min = static_cast<int>(value);
    else if (key == "blue_h_max")        p.blue_h_max = static_cast<int>(value);
    else if (key == "s_min")             p.s_min = static_cast<int>(value);
    else if (key == "v_min")             p.v_min = static_cast<int>(value);
    else if (key == "v_min_blue")        p.v_min_blue = static_cast<int>(value);
    else if (key == "blue_b_g_min")      p.blue_b_g_min = static_cast<int>(value);
    else if (key == "blue_b_r_min")      p.blue_b_r_min = static_cast<int>(value);
    else if (key == "enable_blue")       p.enable_blue = (value != 0.0);
    else if (key == "rotate")            p.rotate = static_cast<int>(value);
    else if (key == "open_kernel")       p.open_kernel = static_cast<int>(value);
    else if (key == "close_kernel")      p.close_kernel = static_cast<int>(value);
    else if (key == "vopen_kernel")      p.vopen_kernel = static_cast<int>(value);
    else if (key == "min_area")          p.min_area = value;
    else if (key == "max_area")          p.max_area = value;
    else if (key == "min_ratio")         p.min_ratio = value;
    else if (key == "max_ratio")         p.max_ratio = value;
    else if (key == "max_tilt")          p.max_tilt = value;
    else if (key == "max_center_y_diff") p.max_center_y_diff = value;
    else if (key == "pair_dist_min")     p.pair_dist_min = value;
    else if (key == "pair_dist_max")     p.pair_dist_max = value;
    else if (key == "max_angle_diff")    p.max_angle_diff = value;
    else if (key == "max_pair_score")    p.max_pair_score = value;
    else if (key == "digit_ratio_min")   p.digit_ratio_min = value;
    else if (key == "digit_v_min")       p.digit_v_min = static_cast<int>(value);
    else if (key == "digit_v_margin")    p.digit_v_margin = value;
    else if (key == "digit_s_max")       p.digit_s_max = static_cast<int>(value);
    else if (key == "verbose")           p.verbose = (value != 0.0);
    else
      std::cerr << "[params] 第 " << lineno << " 行未知键(已忽略): " << key << std::endl;
  }
  return true;
}

}  // namespace armor_detector
