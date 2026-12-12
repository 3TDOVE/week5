// 像素探针：打印指定坐标附近 5x5 邻域的 BGR 与 HSV 均值（调阈值用）
// 用法: pixel_probe <图像路径> <x> <y> [<x2> <y2> ...]
//       pixel_probe <图像路径> --scan    （全图找最红像素，定位灯条用）
#include <opencv2/opencv.hpp>

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

int main(int argc, char** argv) {
  if (argc < 2) {
    std::cout << "用法: " << argv[0] << " <图像路径> <x> <y> [更多点...]\n"
              << "       " << argv[0] << " <图像路径> --scan（全图找最红像素）\n";
    return 1;
  }
  cv::Mat img = cv::imread(argv[1], cv::IMREAD_COLOR);
  if (img.empty()) {
    std::cerr << "读图失败: " << argv[1] << std::endl;
    return 1;
  }

  // ---- --scan 模式：全图扫描，打印"最红最亮"的像素坐标 ----
  if (argc >= 3 && std::string(argv[2]) == "--scan") {
    struct Hit { int x, y, score; };
    std::vector<Hit> hits;
    hits.reserve(65536);
    for (int y = 0; y < img.rows; ++y) {
      const cv::Vec3b * row = img.ptr<cv::Vec3b>(y);
      for (int x = 0; x < img.cols; ++x) {
        const int b = row[x][0], g = row[x][1], r = row[x][2];
        const int score = r - std::max(g, b);        // 红 = R 明显高于 G/B
        if (score > 50) hits.push_back({x, y, score});
      }
    }
    std::sort(hits.begin(), hits.end(),
              [](const Hit & a, const Hit & b) { return a.score > b.score; });
    std::cout << "最红像素 TOP15（x y 分数；分数 = R - max(G,B)）:\n";
    for (size_t i = 0; i < hits.size() && i < 15; ++i)
      std::cout << "(" << hits[i].x << "," << hits[i].y << ") 分=" << hits[i].score << "\n";
    if (hits.empty())
      std::cout << "没有找到明显偏红的像素——图里可能没有红板，重新按 s 留样\n";
    return 0;
  }

  if (argc < 4) {
    std::cout << "用法: " << argv[0] << " <图像路径> <x> <y> [更多点...]\n";
    return 1;
  }

  cv::Mat hsv;
  cv::cvtColor(img, hsv, cv::COLOR_BGR2HSV);

  for (int a = 2; a + 1 < argc; a += 2) {
    const int cx = std::atoi(argv[a]);
    const int cy = std::atoi(argv[a + 1]);
    if (cx < 0 || cy < 0 || cx >= img.cols || cy >= img.rows) {
      std::cout << "点(" << cx << "," << cy << ") 超出图像范围 (720x432)" << std::endl;
      continue;
    }
    cv::Rect r(std::max(0, cx - 2), std::max(0, cy - 2), 5, 5);
    r &= cv::Rect(0, 0, img.cols, img.rows);
    const cv::Scalar mb = cv::mean(img(r));
    const cv::Scalar mh = cv::mean(hsv(r));
    const cv::Vec3b b = img.at<cv::Vec3b>(cy, cx);
    std::cout << "点(" << cx << "," << cy << ") 中心BGR=("
              << static_cast<int>(b[0]) << "," << static_cast<int>(b[1]) << ","
              << static_cast<int>(b[2]) << ")  5x5均值 BGR=("
              << mb[0] << "," << mb[1] << "," << mb[2] << ")  HSV=("
              << mh[0] << "," << mh[1] << "," << mh[2] << ")"
              << "  B-G=" << (mb[0] - mb[1]) << "  B-R=" << (mb[0] - mb[2]) << std::endl;
  }
  return 0;
}
