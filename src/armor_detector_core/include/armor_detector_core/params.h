#ifndef ARMOR_DETECTOR_CORE_PARAMS_H
#define ARMOR_DETECTOR_CORE_PARAMS_H

#include <string>

namespace armor_detector {

// 检测参数：全部带默认值，参数文件里只需要写"要改的项"。
// 参数属于"显式输入"，不算状态——无状态库允许有参数。
struct DetectParams {
  // ---- L1 颜色分割（OpenCV 约定：H∈[0,180]，S,V∈[0,255]）----
  int red_h1_min = 0;     // 红色在色相环两端，需要两段
  int red_h1_max = 12;
  int red_h2_min = 168;
  int red_h2_max = 180;
  int blue_h_min = 95;    // 蓝色只有一段
  int blue_h_max = 130;
  int s_min = 90;         // 饱和度下限：颜色要够"纯"（红色用）
  int v_min = 90;         // 明度下限：要够"亮"（红色用）
  int v_min_blue = -1;    // 蓝色亮度下限；-1 = 跟随 v_min（课程 2.2.2：红蓝亮度不同）
  int blue_b_g_min = 15;  // 蓝色判据：B-G ≥ 该值（排除白色与青色）
  int blue_b_r_min = 15;  // 蓝色判据：B-R ≥ 该值
  bool enable_blue = true;  // 场景无蓝板时设 0，关闭蓝色通道（减少误报）
  int rotate = 0;   // 图像旋转（离线复跑用，与检测节点 rotate 参数一致）：
                    // 0=不转 1=顺90° 2=180° 3=逆90°

  // ---- L2 形态学 ----
  int open_kernel = 1;    // 开运算核大小（自动补成奇数）；1 表示不做
                          // 注意：远处灯条仅 2~3 像素宽，核太大会抹掉目标（课程 2.3 节警告）
  int close_kernel = 5;   // 纵向闭运算核高（1×N）：把同一根灯条上被阈值切碎的段落接起来；
                          // 核宽恒为 1 像素，不碰灯条宽度；0/1 表示不做
  int vopen_kernel = 5;   // 纵向开运算核高（1×N，仅蓝色）：只有"上下有支撑"的像素存活，
                          // 抹掉横向桥接与横置干扰条，解放被粘连的竖直灯条；0/1 表示不做

  // ---- L4 灯条筛选 ----
  double min_area = 8.0;      // 轮廓面积下限（像素²）：只挡极小噪点
                              // 注意 contourArea ≠ 像素数（课程 3.2 节：3x12 灯条 area=22）
  double max_area = 80000.0;  // 面积上限：挡大块背景
  double min_ratio = 2.0;     // 长宽比下限：灯条"细长"
  double max_ratio = 15.0;
  double max_tilt = 25.0;     // 长轴与竖直方向的最大偏差（度）

  // ---- L5 配对（几何）----
  double max_center_y_diff = 1.5;  // 两灯条中心 y 差 / 平均灯条长
  double pair_dist_min = 0.6;      // 中心 x 距 / 平均灯条长（下限）
  double pair_dist_max = 4.0;      // 同上（上限）。实物比约 135/55≈2.45
  double max_angle_diff = 15.0;    // 两灯条夹角差上限（度）
  double max_pair_score = 0.12;    // 配对分数上限（=y差比例+0.01*夹角差）：
                                   // 超过 = 两灯条明显不同高，违反拓扑先验，直接不算候选

  // ---- L6 末级判别（两灯条之间的白色数字证据，独立于几何的新证据）----
  // 判定采用"相对亮度"：数字像素要比本区域平均亮度高出 digit_v_margin
  // （课程 2.1.4 不变量：数字相对紧邻板面仍显著更亮），且不低于绝对下限 digit_v_min。
  double digit_ratio_min = 0.02;  // 数字区域白色像素占比下限；<=0 表示跳过此级
  int digit_v_min = 80;           // 绝对亮度下限（防整片暗区里噪点误判）
  double digit_v_margin = 35.0;   // 相对亮度余量：V ≥ 区域平均V + 该值 才算"白"
  int digit_s_max = 90;           // 且饱和度低（S≤该值）

  // ---- 调试/统计 ----
  bool verbose = false;        // 打印各级统计（逐级通过表的数据来源）
  std::string debug_dir;       // 非空时把中间图（掩码、轮廓）存到该目录（以 / 结尾）
};

// 从 key=value 文本加载参数，成功返回 true。
// 支持 # 注释与空行；未知键打印警告但不报错（防止一个拼写错误毁掉全部默认值）。
bool loadParams(const std::string& path, DetectParams& out);

}  // namespace armor_detector

#endif  // ARMOR_DETECTOR_CORE_PARAMS_H
