// 离线检测工具：读一张图 → 调核心库 → 打印逐级统计与角点 → 保存结果图
// 用法: offline_detect <图像路径> [参数文件路径]
#include "armor_detector_core/detector.h"

#include <iostream>
#include <string>

namespace {

void printUsage(const std::string& name) {
  std::cout << "用法: " << name << " <图像路径> [参数文件路径]\n"
            << "示例: " << name << " armor.png config/offline.params\n"
            << "输出: 逐级统计 + 每个目标的颜色与 0~3 角点 + 保存 <原名>_result.png\n";
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 2) {
    printUsage(argv[0]);
    return 1;
  }
  const std::string img_path = argv[1];

  // 参数：默认值打底，有参数文件则覆盖
  armor_detector::DetectParams params;
  if (argc >= 3) {
    if (!armor_detector::loadParams(argv[2], params))
      std::cerr << "参数文件加载失败，使用默认参数继续" << std::endl;
  }

  // 读图 + 空图防御（作业要求：空图记日志并跳过，不崩溃）
  cv::Mat img = cv::imread(img_path, cv::IMREAD_COLOR);
  if (img.empty()) {
    std::cerr << "读图失败: " << img_path << "（检查路径，含空格要加引号）" << std::endl;
    return 1;
  }

  // 旋转（与实机检测节点的 rotate 参数一致：相机横装时先转正再检测）
  if (params.rotate == 1) {
    cv::Mat r;
    cv::rotate(img, r, cv::ROTATE_90_CLOCKWISE);
    img = r;
  } else if (params.rotate == 2) {
    cv::Mat r;
    cv::rotate(img, r, cv::ROTATE_180);
    img = r;
  } else if (params.rotate == 3) {
    cv::Mat r;
    cv::rotate(img, r, cv::ROTATE_90_COUNTERCLOCKWISE);
    img = r;
  }

  // 调用核心库（与 ROS2 节点共用同一份代码——这是"离线复跑与现场一致"的保证）
  armor_detector::StageStats stats;
  auto targets = armor_detector::detect(img, params, &stats);

  // ---- 逐级统计（逐级通过表的"剩余候选数"列）----
  std::cout << "===== 逐级统计（剩余候选数）=====\n"
            << "L2 红掩码连通域: " << stats.red_mask_cc << "\n"
            << "L2 蓝掩码连通域: " << stats.blue_mask_cc << "\n"
            << "L4 灯条候选:     " << stats.bars << "\n"
            << "L5 配对候选:     " << stats.pairs << "\n"
            << "L6 末级判别通过: " << stats.digit_passed << "\n"
            << "L7 最终目标:     " << stats.targets << "\n";

  // ---- 每个目标的颜色与角点 ----
  for (size_t k = 0; k < targets.size(); ++k) {
    const auto& t = targets[k];
    std::cout << "目标" << k << " ["
              << (t.color == armor_detector::ArmorColor::RED ? "red" : "blue") << "] 角点:";
    for (size_t i = 0; i < t.corners.size(); ++i)
      std::cout << " " << i << "=(" << t.corners[i].x << "," << t.corners[i].y << ")";
    std::cout << "\n";
  }

  // ---- 结果图：在副本上画（不修改原图缓冲，作业硬性要求）----
  cv::Mat view = img.clone();
  for (const auto& t : targets) {
    const cv::Scalar col = (t.color == armor_detector::ArmorColor::RED)
                               ? cv::Scalar(0, 0, 255)      // BGR：红
                               : cv::Scalar(255, 0, 0);     // BGR：蓝
    if (t.corners.size() == 4) {
      for (int i = 0; i < 4; ++i)
        cv::line(view, t.corners[i], t.corners[(i + 1) % 4], col, 2);
      for (int i = 0; i < 4; ++i)
        cv::putText(view, std::to_string(i), t.corners[i] + cv::Point2f(4, -4),
                    cv::FONT_HERSHEY_SIMPLEX, 0.6, col, 2);
    }
  }

  // 输出文件：原名 + "_result.png"
  std::string out_path = img_path.substr(0, img_path.find_last_of('.')) + "_result.png";
  cv::imwrite(out_path, view);
  std::cout << "结果图已保存: " << out_path << std::endl;
  return 0;
}
