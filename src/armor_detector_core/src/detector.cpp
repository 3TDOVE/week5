#include "armor_detector_core/detector.h"

#include <algorithm>
#include <cmath>
#include <iostream>

namespace armor_detector {

namespace {  // 匿名命名空间：以下内容只在本文件内可见（内部工具，不对外）

// ---------------- 内部灯条结构 ----------------
struct LightBar {
  cv::Point2f top;      // 长轴端点中 y 较小的那个
  cv::Point2f bottom;   // 长轴端点中 y 较大的那个
  cv::Point2f center;   // 中心
  float length = 0.f;   // 长轴长度（像素）
  float angle = 0.f;    // 长轴与竖直方向的偏差角（度，右倾为正）
  ArmorColor color = ArmorColor::RED;
};

// ---------------- L1+L2：单颜色掩码（分割 + 形态学）----------------
cv::Mat makeMask(const cv::Mat& bgr, const cv::Mat& hsv, const DetectParams& p,
                 ArmorColor color) {
  cv::Mat mask;
  if (color == ArmorColor::RED) {
    // 红色：HSV 两段（色相环两端）+ 饱和度/明度
    cv::Mat m1, m2;
    cv::inRange(hsv, cv::Scalar(p.red_h1_min, p.s_min, p.v_min),
                     cv::Scalar(p.red_h1_max, 255, 255), m1);
    cv::inRange(hsv, cv::Scalar(p.red_h2_min, p.s_min, p.v_min),
                     cv::Scalar(p.red_h2_max, 255, 255), m2);
    mask = m1 | m2;                       // 逐像素"或"：两段合一张掩码
  } else {
    // 蓝色：改用 B-G 与 B-R 通道差判蓝（课程 2.3 节"颜色差"思路）。
    // 过曝的蓝灯条中心发白、HSV 饱和度很低，纯用 H/S 会漏掉灯芯；
    // 但灯芯的 B 通道仍明显高于 G/R；而纯白物体 B≈G≈R、青色 B≈G，都会被排除。
    const int vv = (p.v_min_blue >= 0) ? p.v_min_blue : p.v_min;
    cv::Mat bgr_ch[3];
    cv::split(bgr, bgr_ch);
    const cv::Mat dg = bgr_ch[0] - bgr_ch[1];                        // B - G
    const cv::Mat dr = bgr_ch[0] - bgr_ch[2];                        // B - R
    const cv::Mat bright = cv::max(cv::max(bgr_ch[0], bgr_ch[1]), bgr_ch[2]);  // V
    mask = (dg >= p.blue_b_g_min) & (dr >= p.blue_b_r_min) & (bright >= vv);
  }
  // L2 开运算：先腐蚀后膨胀，专治阈值分割后的零星噪点
  if (p.open_kernel >= 1) {
    int k = p.open_kernel;
    if (k % 2 == 0) k += 1;               // 保证核大小为奇数
    cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(k, k));
    cv::morphologyEx(mask, mask, cv::MORPH_OPEN, kernel);
  }
  // L2 纵向闭运算：连接同一根灯条上被阈值切碎的段落。
  // 核宽恒为 1 像素（不碰灯条宽度），只在竖直方向做 先膨胀后腐蚀。
  if (p.close_kernel >= 2) {
    int k = p.close_kernel;
    if (k % 2 == 0) k += 1;
    cv::Mat vkernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(1, k));
    cv::morphologyEx(mask, mask, cv::MORPH_CLOSE, vkernel);
  }
  // 蓝色专用纵向开运算：只有"上下方向有支撑"的像素存活（竖直灯条 ✓），
  // 横向桥接与横置干扰条被抹掉（把被粘连的灯条解放出来）。
  if (color == ArmorColor::BLUE && p.vopen_kernel >= 2) {
    int k = p.vopen_kernel;
    if (k % 2 == 0) k += 1;
    cv::Mat vk = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(1, k));
    cv::morphologyEx(mask, mask, cv::MORPH_OPEN, vk);
  }
  return mask;
}

// ---------------- L4：轮廓 → 灯条候选（不合格返回 false）----------------
bool toLightBar(const std::vector<cv::Point>& contour, const DetectParams& p,
                ArmorColor color, LightBar& out) {
  const double area = cv::contourArea(contour);            // 4.1 面积
  cv::RotatedRect rr = cv::minAreaRect(contour);
  float w = rr.size.width, h = rr.size.height;
  if (w > h) std::swap(w, h);                              // 统一成长边为 h
  const double ratio = h / std::max(w, 1.0f);              // 4.2 长宽比

  // 4.3 从四顶点求长轴两端（课程 3.2 节可靠做法）：
  // 比较"相邻两条边"的长度——较长者为灯条长边，两条短边的中点即为上下端点。
  // 注意不能取"最远两顶点"：矩形对角线永远比长边略长，会误把对角线当长轴！
  // （这正是"真灯条被判太斜"的根源）
  // 另注：OpenCV 4.6 的 boxPoints 输出到 std::vector<Point2f> 会触发断言崩溃，
  // 因此输出到 cv::Mat（4x2，CV_32F）再按行读取。
  cv::Mat pts_mat;
  cv::boxPoints(rr, pts_mat);
  cv::Point2f v[4];
  for (int i = 0; i < 4; ++i)
    v[i] = cv::Point2f(pts_mat.at<float>(i, 0), pts_mat.at<float>(i, 1));

  const double e01 = std::hypot(v[0].x - v[1].x, v[0].y - v[1].y);
  const double e12 = std::hypot(v[1].x - v[2].x, v[1].y - v[2].y);
  if (e01 < e12) {   // 边 0-1 与 2-3 是短边（宽），边 1-2 与 3-0 是长边
    out.top = cv::Point2f((v[0].x + v[1].x) * 0.5f, (v[0].y + v[1].y) * 0.5f);
    out.bottom = cv::Point2f((v[2].x + v[3].x) * 0.5f, (v[2].y + v[3].y) * 0.5f);
    out.length = static_cast<float>(e12);
  } else {           // 反之：边 1-2 与 3-0 是短边
    out.top = cv::Point2f((v[1].x + v[2].x) * 0.5f, (v[1].y + v[2].y) * 0.5f);
    out.bottom = cv::Point2f((v[3].x + v[0].x) * 0.5f, (v[3].y + v[0].y) * 0.5f);
    out.length = static_cast<float>(e01);
  }
  if (out.top.y > out.bottom.y) std::swap(out.top, out.bottom);   // top = y 较小者
  out.center = cv::Point2f((out.top.x + out.bottom.x) * 0.5f,
                           (out.top.y + out.bottom.y) * 0.5f);

  // 4.4 倾斜角：以竖直向下为 0°（atan2(dx, dy)），垂直灯条 → 0，右倾 → 正
  out.angle = std::atan2(out.bottom.x - out.top.x,
                         out.bottom.y - out.top.y) * 180.0f / static_cast<float>(CV_PI);
  const double tilt = std::fabs(out.angle);

  // 汇总判决
  const bool pass = (area >= p.min_area && area <= p.max_area) &&
                    (ratio >= p.min_ratio && ratio <= p.max_ratio) &&
                    (tilt <= p.max_tilt);

  // 可审计：打印"有点样子但被拒"的候选（面积≥2 才打印，纯噪点略过）
  if (p.verbose && area >= 2.0 && !pass) {
    std::cout << "[L4] 拒 " << (color == ArmorColor::RED ? "红" : "蓝")
              << " 面积=" << area << " 长=" << h << " 宽=" << w
              << " 长宽比=" << ratio << " 倾角=" << tilt;
    if (area < p.min_area)   std::cout << " [面积太小]";
    if (area > p.max_area)   std::cout << " [面积太大]";
    if (ratio < p.min_ratio) std::cout << " [太粗]";
    if (ratio > p.max_ratio) std::cout << " [太细长]";
    if (tilt > p.max_tilt)   std::cout << " [太斜]";
    std::cout << std::endl;
  }
  if (!pass) return false;

  out.color = color;
  return true;
}

// ---------------- L5：配对评分（不合格返回负分）----------------
double pairScore(const LightBar& a, const LightBar& b, const DetectParams& p) {
  double len = (a.length + b.length) * 0.5;              // 平均灯条长（比例基准）
  double dy = std::fabs(a.center.y - b.center.y) / std::max(len, 1.0);  // 中心 y 差
  double dx = std::fabs(a.center.x - b.center.x) / std::max(len, 1.0);  // 中心 x 距
  double da = std::fabs(a.angle - b.angle);              // 夹角差（度）
  if (dy > p.max_center_y_diff || dx < p.pair_dist_min || dx > p.pair_dist_max ||
      da > p.max_angle_diff)
    return -1.0;
  // 分数越小越"标准"：y 对齐越准、越平行越好
  return dy + da * 0.01;
}

// ---------------- L5：冲突消解（贪心选最优配对）----------------
std::vector<std::pair<int, int>> selectPairs(const std::vector<LightBar>& bars,
                                             const DetectParams& p) {
  struct Cand { int i, j; double score; };
  std::vector<Cand> cands;
  for (size_t i = 0; i < bars.size(); ++i)
    for (size_t j = i + 1; j < bars.size(); ++j) {
      if (bars[i].color != bars[j].color) continue;      // 必须同色
      double s = pairScore(bars[i], bars[j], p);
      if (s < 0 || s > p.max_pair_score) continue;       // 超分数上限 = 不同高，不算候选
      cands.push_back({static_cast<int>(i), static_cast<int>(j), s});
    }
  // 按分数从好到坏排序，贪心选取：一条灯条只允许属于一个目标
  std::sort(cands.begin(), cands.end(),
            [](const Cand& a, const Cand& b) { return a.score < b.score; });
  std::vector<bool> used(bars.size(), false);
  std::vector<std::pair<int, int>> sel;
  for (const Cand& c : cands) {
    if (used[c.i] || used[c.j]) continue;
    used[c.i] = used[c.j] = true;
    sel.push_back({c.i, c.j});
  }
  if (p.verbose) {   // 可审计：打印全部候选与最终选中（课程 3.3 节要求）
    std::cout << "[L5] 候选配对:";
    for (const Cand& c : cands)
      std::cout << " (" << c.i << "," << c.j << ","
                << (bars[c.i].color == ArmorColor::RED ? "红" : "蓝")
                << ",分" << c.score << ")";
    std::cout << "  选中:";
    for (const auto& s : sel) std::cout << " (" << s.first << "," << s.second << ")";
    std::cout << std::endl;
  }
  return sel;
}

// ---------------- L6：末级判别（两灯条之间的白色数字，独立于几何的新证据）----------------
// 取两灯条之间 30%~70% 的中央条带，统计"白"（V 高、S 低）像素占比。
// 真装甲板中间有白色数字；灯柱等干扰物中间没有 → 排除误配对（课程 3.2 节第 3 点）。
// 返回值：白色像素占比（0~1）；区域太小无法可靠判断时返回 -1。
double digitRatio(const cv::Mat& hsv, const DetectParams& p,
                  const LightBar& left, const LightBar& right) {
  const cv::Point2f t0((left.top.x * 0.7f + right.top.x * 0.3f),
                       (left.top.y * 0.7f + right.top.y * 0.3f));
  const cv::Point2f t1((left.top.x * 0.3f + right.top.x * 0.7f),
                       (left.top.y * 0.3f + right.top.y * 0.7f));
  const cv::Point2f b0((left.bottom.x * 0.7f + right.bottom.x * 0.3f),
                       (left.bottom.y * 0.7f + right.bottom.y * 0.3f));
  const cv::Point2f b1((left.bottom.x * 0.3f + right.bottom.x * 0.7f),
                       (left.bottom.y * 0.3f + right.bottom.y * 0.7f));
  const std::vector<cv::Point> poly{cv::Point(t0), cv::Point(t1), cv::Point(b1), cv::Point(b0)};

  cv::Mat region = cv::Mat::zeros(hsv.size(), CV_8U);
  cv::fillPoly(region, std::vector<std::vector<cv::Point>>{poly}, 255);
  const double total = cv::countNonZero(region);
  if (total < 20) return -1.0;       // 区域太小（目标太远），证据不可靠

  // 相对亮度证据：区域平均 V 由掩码统计（只算条带内的像素）
  const cv::Scalar mean_hsv = cv::mean(hsv, region);   // [0]=H均值 [1]=S均值 [2]=V均值
  const double floor_v = std::max<double>(p.digit_v_min, mean_hsv[2] + p.digit_v_margin);
  cv::Mat white;
  cv::inRange(hsv, cv::Scalar(0, 0, floor_v),
              cv::Scalar(180, p.digit_s_max, 255), white);
  cv::bitwise_and(white, region, white);
  if (p.verbose)
    std::cout << "[L6]   区域均V=" << mean_hsv[2] << " 白像素门槛V=" << floor_v << std::endl;
  return cv::countNonZero(white) / total;
}

// ---------------- L7：由左右灯条组装目标（角点排序语义在此定义）----------------
ArmorTarget makeTarget(const LightBar& left, const LightBar& right) {
  ArmorTarget t;
  t.color = left.color;
  t.corners.resize(4);
  // 0=左上 1=右上 2=右下 3=左下（图像坐标基准，顺时针）
  t.corners[0] = left.top;
  t.corners[1] = right.top;
  t.corners[2] = right.bottom;
  t.corners[3] = left.bottom;
  return t;
}

}  // namespace 匿名命名空间结束

// ================= 对外主函数 =================
std::vector<ArmorTarget> detect(const cv::Mat& img, const DetectParams& p, StageStats* stats) {
  std::vector<ArmorTarget> result;
  if (stats) *stats = StageStats{};
  if (img.empty() || img.channels() != 3) return result;   // 异常输入 → 空结果

  std::string dbg;
  if (!p.debug_dir.empty()) {
    dbg = p.debug_dir;
    if (dbg.back() != '/') dbg += '/';
  }

  cv::Mat hsv;
  cv::cvtColor(img, hsv, cv::COLOR_BGR2HSV);               // L1 转 HSV

  cv::Mat dbg_contours;                                    // 调试用：画所有轮廓
  if (!dbg.empty()) dbg_contours = img.clone();

  std::vector<LightBar> bars;
  for (ArmorColor color : {ArmorColor::RED, ArmorColor::BLUE}) {
    if (color == ArmorColor::BLUE && !p.enable_blue) continue;  // 场景无蓝板时关闭蓝色通道
    cv::Mat mask = makeMask(img, hsv, p, color);           // L1 + L2

    // 统计 L2 掩码连通域数（逐级通过表数据）
    if (stats) {
      cv::Mat labels, cstats, centroids;
      int n = cv::connectedComponentsWithStats(mask, labels, cstats, centroids);
      int cc = std::max(0, n - 1);                         // 减掉背景(0号)
      if (color == ArmorColor::RED) stats->red_mask_cc = cc;
      else                          stats->blue_mask_cc = cc;
    }
    if (!dbg.empty()) {
      std::string name = (color == ArmorColor::RED) ? "red" : "blue";
      cv::imwrite(dbg + "L2_mask_" + name + ".png", mask);
    }

    // L3 找轮廓 → L4 灯条筛选
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_NONE);
    cv::Scalar col = (color == ArmorColor::RED) ? cv::Scalar(0, 0, 255) : cv::Scalar(255, 0, 0);
    for (size_t i = 0; i < contours.size(); ++i) {
      if (!dbg.empty()) cv::drawContours(dbg_contours, contours, static_cast<int>(i), col, 1);
      LightBar bar;
      if (toLightBar(contours[i], p, color, bar)) bars.push_back(bar);
    }
  }
  if (stats) stats->bars = static_cast<int>(bars.size());
  if (p.verbose) {   // 可审计：打印所有通过 L4 的灯条（编号与 L4_bars.png 一致）
    for (size_t i = 0; i < bars.size(); ++i)
      std::cout << "[L4] 过 " << i << " " << (bars[i].color == ArmorColor::RED ? "红" : "蓝")
                << " 长=" << bars[i].length
                << " 中心=(" << bars[i].center.x << "," << bars[i].center.y << ")"
                << std::endl;
  }
  if (!dbg.empty()) {
    // 调试图：把通过 L4 的灯条画出来并标上编号（红=红灯条，蓝=蓝灯条）
    cv::Mat dbg_bars = img.clone();
    for (size_t i = 0; i < bars.size(); ++i) {
      const cv::Scalar col = (bars[i].color == ArmorColor::RED)
                                 ? cv::Scalar(0, 0, 255) : cv::Scalar(255, 0, 0);
      cv::line(dbg_bars, bars[i].top, bars[i].bottom, col, 2);
      cv::putText(dbg_bars, std::to_string(i), bars[i].center + cv::Point2f(6, -6),
                  cv::FONT_HERSHEY_SIMPLEX, 0.5, col, 2);
    }
    cv::imwrite(dbg + "L4_bars.png", dbg_bars);
  }
  if (!dbg.empty()) cv::imwrite(dbg + "L3_contours.png", dbg_contours);

  // L5 配对（几何约束）
  auto pairs = selectPairs(bars, p);
  if (stats) stats->pairs = static_cast<int>(pairs.size());

  // L6 末级判别（数字证据）→ L7 组装输出（左灯条 = x 更小者）
  int digit_passed = 0;
  for (const auto& pr : pairs) {
    const LightBar& a = bars[pr.first];
    const LightBar& b = bars[pr.second];
    const LightBar& left  = (a.center.x <= b.center.x) ? a : b;
    const LightBar& right = (a.center.x <= b.center.x) ? b : a;
    bool pass = true;
    double r = -1.0;
    if (p.digit_ratio_min > 0.0) {
      r = digitRatio(hsv, p, left, right);             // L6 证据测量
      pass = (r >= 0.0 && r >= p.digit_ratio_min);     // L6 证据判决
    }
    if (p.verbose) {   // 可审计：打印每个配对的证据值与判决结果
      std::cout << "[L6] 配对(" << pr.first << "," << pr.second << ") "
                << (left.color == ArmorColor::RED ? "红" : "蓝")
                << " 数字占比=" << r << " → " << (pass ? "通过" : "拒绝") << std::endl;
    }
    if (!pass) continue;
    ++digit_passed;
    result.push_back(makeTarget(left, right));         // L7
  }
  if (stats) {
    stats->digit_passed = digit_passed;
    stats->targets = static_cast<int>(result.size());
  }

  if (p.verbose) {
    std::cout << "[detect] L2红连通域=" << (stats ? stats->red_mask_cc : -1)
              << " L2蓝连通域=" << (stats ? stats->blue_mask_cc : -1)
              << " L4灯条=" << (stats ? stats->bars : -1)
              << " L5配对=" << (stats ? stats->pairs : -1)
              << " L6判别=" << digit_passed
              << " L7目标=" << static_cast<int>(result.size()) << std::endl;
  }
  return result;
}

}  // namespace armor_detector
