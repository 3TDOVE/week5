// 离线相机标定：读取棋盘格图片 -> 张正友标定 -> camera.yml + 文本报告。
// 不依赖 ROS 2，可在任意有 OpenCV 的机器上复算。

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include <opencv2/calib3d.hpp>
#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

#include "camera_calib_tool/chessboard.hpp"
#include "camera_calib_tool/path_utils.hpp"

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kRadToDeg = 180.0 / kPi;

struct Options {
  std::string images;
  std::string holdout;
  std::string output = "camera.yml";
  std::string report;
  std::string reproj_dir;
  int cols = 9;
  int rows = 6;
  double square = 0.025;
  int rotate = 0;
  int min_images = 6;
  bool fix_k3 = false;
};

struct ImageData {
  std::string file;
  std::vector<cv::Point2f> corners;
  double rms_px = 0.0;
  cv::Vec3d rvec{0.0, 0.0, 0.0};
  cv::Vec3d tvec{0.0, 0.0, 0.0};
};

struct HoldoutData {
  std::string file;
  cv::Mat image;
  std::vector<cv::Point2f> corners;
  double rms_px = 0.0;
};

void printUsage() {
  std::cout
      << "用法:\n"
      << "  calibrate_camera --images <dir> [--holdout <dir>]\n"
      << "                   [--output camera.yml] [--report report.txt]\n"
      << "                   [--cols 9] [--rows 6] [--square 0.025]\n"
      << "                   [--rotate 0] [--reproj-dir <dir>] [--fix-k3]\n\n"
      << "参数:\n"
      << "  --images     标定图目录（参与标定）\n"
      << "  --holdout    留出图目录（不参与标定，只评估重投影误差）\n"
      << "  --output     输出 camera.yml\n"
      << "  --report     输出文本报告（默认 <output>.report.txt）\n"
      << "  --rotate     读图后先旋转 0/1/2/3（与检测节点 rotate 约定一致）\n"
      << "  --reproj-dir 为留出图输出检测点/重投影点对照图\n"
      << "  --fix-k3     固定 k3（标定数据不足时更稳，默认不固定）\n";
}

bool parseDouble(const std::string& text, double& value) {
  std::istringstream stream(text);
  if (!(stream >> value) || !std::isfinite(value)) return false;
  return true;
}

bool parseInt(const std::string& text, int& value) {
  std::istringstream stream(text);
  return static_cast<bool>(stream >> value);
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

std::string lowerExtension(const std::string& path) {
  std::string ext = std::filesystem::path(path).extension().string();
  std::transform(ext.begin(), ext.end(), ext.begin(),
                 [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  return ext;
}

std::vector<std::string> listImages(const std::string& directory,
                                    std::string& error) {
  std::vector<std::string> files;
  std::error_code ec;
  const std::filesystem::path root(directory);
  if (!std::filesystem::exists(root, ec) ||
      !std::filesystem::is_directory(root, ec)) {
    error = "目录不存在: " + directory;
    return files;
  }
  for (const auto& entry : std::filesystem::directory_iterator(root, ec)) {
    if (ec) break;
    if (!entry.is_regular_file()) continue;
    const std::string ext = lowerExtension(entry.path().string());
    if (ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".bmp" ||
        ext == ".tif" || ext == ".tiff") {
      files.push_back(entry.path().string());
    }
  }
  std::sort(files.begin(), files.end());
  if (files.empty()) error = "目录里没有图片: " + directory;
  return files;
}

bool detectInImage(const std::string& path,
                   const cv::Size& pattern,
                   int rotate,
                   bool accurate,
                   std::vector<cv::Point2f>& corners,
                   cv::Size& image_size,
                   cv::Mat* rotated_out,
                   std::string& error) {
  cv::Mat raw = cv::imread(camera_calib::expandUserPath(path), cv::IMREAD_COLOR);
  if (raw.empty()) {
    error = "读图失败: " + path;
    return false;
  }
  cv::Mat rotated;
  if (!camera_calib::rotateImage(raw, rotate, rotated)) {
    error = "rotate 只能是 0/1/2/3";
    return false;
  }
  image_size = rotated.size();

  cv::Mat gray;
  cv::cvtColor(rotated, gray, cv::COLOR_BGR2GRAY);
  if (!camera_calib::findChessboard(gray, pattern, corners, accurate)) {
    error = "未检测到 " + std::to_string(pattern.width) + "x" +
            std::to_string(pattern.height) + " 棋盘格";
    return false;
  }
  if (rotated_out) *rotated_out = rotated;
  return true;
}

double reprojectionRms(const std::vector<cv::Point3f>& object_points,
                       const std::vector<cv::Point2f>& image_points,
                       const cv::Vec3d& rvec,
                       const cv::Vec3d& tvec,
                       const cv::Mat& camera_matrix,
                       const cv::Mat& distortion,
                       std::vector<cv::Point2f>* projected = nullptr) {
  std::vector<cv::Point2f> local;
  cv::projectPoints(object_points, rvec, tvec, camera_matrix, distortion, local);
  double squared = 0.0;
  for (std::size_t i = 0; i < local.size(); ++i) {
    const double dx = static_cast<double>(local[i].x) - image_points[i].x;
    const double dy = static_cast<double>(local[i].y) - image_points[i].y;
    squared += dx * dx + dy * dy;
  }
  if (projected) *projected = local;
  return local.empty() ? 0.0
                       : std::sqrt(squared / static_cast<double>(local.size()));
}

cv::Vec3d toVec3d(const cv::Mat& input) {
  cv::Mat converted;
  input.convertTo(converted, CV_64F);
  converted = converted.reshape(1, 3);
  return cv::Vec3d(converted.at<double>(0), converted.at<double>(1),
                   converted.at<double>(2));
}

void drawHoldoutReprojection(const HoldoutData& data,
                             const std::vector<cv::Point3f>& object_points,
                             const cv::Mat& camera_matrix,
                             const cv::Mat& distortion,
                             cv::Mat& view) {
  view = data.image.clone();

  cv::Vec3d rvec, tvec;
  cv::Mat rvec_mat;
  cv::Mat tvec_mat;
  cv::solvePnP(object_points, data.corners, camera_matrix, distortion, rvec_mat,
               tvec_mat, false, cv::SOLVEPNP_ITERATIVE);
  rvec = toVec3d(rvec_mat);
  tvec = toVec3d(tvec_mat);

  std::vector<cv::Point2f> projected;
  reprojectionRms(object_points, data.corners, rvec, tvec, camera_matrix,
                  distortion, &projected);

  for (std::size_t i = 0; i < data.corners.size(); ++i) {
    cv::circle(view, data.corners[i], 3, cv::Scalar(0, 0, 255), cv::FILLED);
    if (i < projected.size()) {
      cv::circle(view, projected[i], 3, cv::Scalar(255, 0, 0), 1);
      cv::line(view, data.corners[i], projected[i],
               cv::Scalar(180, 180, 180), 1);
    }
  }
  std::ostringstream label;
  label << "rms=" << std::fixed << std::setprecision(3) << data.rms_px << "px";
  cv::putText(view, label.str(), cv::Point(20, 30), cv::FONT_HERSHEY_SIMPLEX,
              0.8, cv::Scalar(0, 0, 255), 2);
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
    } else if (takeValue(argc, argv, i, arg, "--images", value)) {
      options.images = value;
    } else if (takeValue(argc, argv, i, arg, "--holdout", value)) {
      options.holdout = value;
    } else if (takeValue(argc, argv, i, arg, "--output", value)) {
      options.output = value;
    } else if (takeValue(argc, argv, i, arg, "--report", value)) {
      options.report = value;
    } else if (takeValue(argc, argv, i, arg, "--reproj-dir", value)) {
      options.reproj_dir = value;
    } else if (takeValue(argc, argv, i, arg, "--cols", value)) {
      if (!parseInt(value, options.cols)) {
        std::cerr << "--cols 无效: " << value << "\n";
        return 2;
      }
    } else if (takeValue(argc, argv, i, arg, "--rows", value)) {
      if (!parseInt(value, options.rows)) {
        std::cerr << "--rows 无效: " << value << "\n";
        return 2;
      }
    } else if (takeValue(argc, argv, i, arg, "--square", value)) {
      if (!parseDouble(value, options.square)) {
        std::cerr << "--square 无效: " << value << "\n";
        return 2;
      }
    } else if (takeValue(argc, argv, i, arg, "--rotate", value)) {
      if (!parseInt(value, options.rotate)) {
        std::cerr << "--rotate 无效: " << value << "\n";
        return 2;
      }
    } else if (takeValue(argc, argv, i, arg, "--min-images", value)) {
      if (!parseInt(value, options.min_images)) {
        std::cerr << "--min-images 无效: " << value << "\n";
        return 2;
      }
    } else if (arg == "--fix-k3") {
      options.fix_k3 = true;
    } else {
      std::cerr << "未知参数: " << arg << "\n";
      printUsage();
      return 2;
    }
  }

  if (options.images.empty()) {
    std::cerr << "必须提供 --images\n";
    printUsage();
    return 2;
  }
  if (options.cols <= 1 || options.rows <= 1 || options.square <= 0.0) {
    std::cerr << "棋盘格参数无效\n";
    return 2;
  }
  if (options.rotate < 0 || options.rotate > 3) {
    std::cerr << "--rotate 只能是 0/1/2/3\n";
    return 2;
  }
  if (options.min_images < 3) options.min_images = 3;

  const std::string images_dir = camera_calib::expandUserPath(options.images);
  const std::string holdout_dir =
      options.holdout.empty() ? "" : camera_calib::expandUserPath(options.holdout);
  const std::string output_path =
      camera_calib::expandUserPath(options.output);
  const std::string report_path =
      options.report.empty()
          ? (std::filesystem::path(output_path).parent_path() /
             "calibration_report.txt").string()
          : camera_calib::expandUserPath(options.report);

  const cv::Size pattern(options.cols, options.rows);
  const auto object_points =
      camera_calib::boardObjectPoints(pattern, options.square);

  std::string error;
  const auto image_files = listImages(images_dir, error);
  if (!error.empty()) {
    std::cerr << error << "\n";
    return 1;
  }

  std::vector<ImageData> calibration;
  std::vector<std::string> calibration_skipped;
  cv::Size image_size;
  int detected_count = 0;
  for (const auto& file : image_files) {
    std::vector<cv::Point2f> corners;
    cv::Size size;
    std::string detect_error;
    if (!detectInImage(file, pattern, options.rotate, true, corners, size,
                       nullptr, detect_error)) {
      calibration_skipped.push_back(file);
      std::cerr << "跳过标定图 " << file << ": " << detect_error << "\n";
      continue;
    }
    if (detected_count == 0) {
      image_size = size;
    } else if (size != image_size) {
      calibration_skipped.push_back(file);
      std::cerr << "跳过标定图 " << file << ": 分辨率与首张不一致\n";
      continue;
    }
    ++detected_count;
    ImageData data;
    data.file = file;
    data.corners = std::move(corners);
    calibration.push_back(std::move(data));
  }

  if (static_cast<int>(calibration.size()) < options.min_images) {
    std::cerr << "有效标定图不足: " << calibration.size() << " < "
              << options.min_images << "\n";
    return 1;
  }

  std::vector<std::vector<cv::Point3f>> object_views(calibration.size(),
                                                     object_points);
  std::vector<std::vector<cv::Point2f>> image_views;
  image_views.reserve(calibration.size());
  for (const auto& data : calibration) image_views.push_back(data.corners);

  cv::Mat camera_matrix;
  cv::Mat distortion;
  std::vector<cv::Mat> rvecs;
  std::vector<cv::Mat> tvecs;
  int calibration_flags = 0;
  if (options.fix_k3) calibration_flags |= cv::CALIB_FIX_K3;

  double calibration_rms = 0.0;
  try {
    calibration_rms = cv::calibrateCamera(
        object_views, image_views, image_size, camera_matrix, distortion,
        rvecs, tvecs, calibration_flags);
  } catch (const cv::Exception& e) {
    std::cerr << "calibrateCamera 失败: " << e.what() << "\n";
    return 1;
  }

  camera_matrix.convertTo(camera_matrix, CV_64F);
  distortion.convertTo(distortion, CV_64F);
  if (!cv::checkRange(camera_matrix) || !cv::checkRange(distortion)) {
    std::cerr << "标定结果含 NaN/Inf\n";
    return 1;
  }

  double tilt_min = 1e9, tilt_max = -1e9, tilt_sum = 0.0;
  double distance_min = 1e9, distance_max = -1e9, distance_sum = 0.0;
  double u_min = 1e9, u_max = -1e9, v_min = 1e9, v_max = -1e9;

  for (std::size_t i = 0; i < calibration.size(); ++i) {
    auto& data = calibration[i];
    data.rvec = toVec3d(rvecs[i]);
    data.tvec = toVec3d(tvecs[i]);

    cv::Mat rotation;
    cv::Rodrigues(data.rvec, rotation);
    const double nz = std::clamp(std::abs(rotation.at<double>(2, 2)), 0.0, 1.0);
    const double tilt = std::acos(nz) * kRadToDeg;
    const double distance = cv::norm(data.tvec);
    tilt_min = std::min(tilt_min, tilt);
    tilt_max = std::max(tilt_max, tilt);
    tilt_sum += tilt;
    distance_min = std::min(distance_min, distance);
    distance_max = std::max(distance_max, distance);
    distance_sum += distance;

    for (const auto& p : data.corners) {
      u_min = std::min(u_min, static_cast<double>(p.x));
      u_max = std::max(u_max, static_cast<double>(p.x));
      v_min = std::min(v_min, static_cast<double>(p.y));
      v_max = std::max(v_max, static_cast<double>(p.y));
    }
    data.rms_px = reprojectionRms(object_points, data.corners, data.rvec,
                                  data.tvec, camera_matrix, distortion);
  }

  std::vector<HoldoutData> holdout;
  if (!holdout_dir.empty()) {
    std::string holdout_error;
    const auto holdout_files = listImages(holdout_dir, holdout_error);
    if (!holdout_error.empty()) {
      std::cerr << "留出图: " << holdout_error << "\n";
    } else {
      for (const auto& file : holdout_files) {
        HoldoutData data;
        std::vector<cv::Point2f> corners;
        cv::Size size;
        std::string detect_error;
        if (!detectInImage(file, pattern, options.rotate, true, corners, size,
                           &data.image, detect_error)) {
          std::cerr << "跳过留出图 " << file << ": " << detect_error << "\n";
          continue;
        }
        if (size != image_size) {
          std::cerr << "跳过留出图 " << file << ": 分辨率与标定图不一致\n";
          continue;
        }
        data.file = file;
        data.corners = std::move(corners);
        cv::Mat rvec, tvec;
        try {
          cv::solvePnP(object_points, data.corners, camera_matrix, distortion,
                       rvec, tvec, false, cv::SOLVEPNP_ITERATIVE);
        } catch (const cv::Exception& e) {
          std::cerr << "跳过留出图 " << file << ": solvePnP 失败: "
                    << e.what() << "\n";
          continue;
        }
        data.rms_px = reprojectionRms(object_points, data.corners, toVec3d(rvec),
                                      toVec3d(tvec), camera_matrix, distortion);
        holdout.push_back(std::move(data));
      }
    }
  }

  double holdout_sum = 0.0;
  double holdout_max = 0.0;
  for (const auto& data : holdout) {
    holdout_sum += data.rms_px;
    holdout_max = std::max(holdout_max, data.rms_px);
  }
  const double holdout_mean =
      holdout.empty() ? 0.0 : holdout_sum / holdout.size();

  // 写出 camera.yml（顶层 camera_matrix / distortion_coefficients 可被位姿节点读取）
  if (!std::filesystem::path(output_path).parent_path().empty()) {
    std::error_code ec;
    std::filesystem::create_directories(
        std::filesystem::path(output_path).parent_path(), ec);
  }
  cv::FileStorage fs(output_path, cv::FileStorage::WRITE);
  if (!fs.isOpened()) {
    std::cerr << "无法写 camera.yml: " << output_path << "\n";
    return 1;
  }
  fs << "image_width" << image_size.width;
  fs << "image_height" << image_size.height;
  fs << "camera_name" << "armor_camera";
  fs << "camera_matrix" << camera_matrix;
  fs << "distortion_model" << "plumb_bob";
  fs << "distortion_coefficients" << distortion;
  fs << "board" << "{";
  fs << "inner_corners_cols" << options.cols;
  fs << "inner_corners_rows" << options.rows;
  fs << "square_size_m" << options.square;
  fs << "}";
  fs << "calibration" << "{";
  fs << "num_images" << static_cast<int>(calibration.size());
  fs << "num_skipped" << static_cast<int>(calibration_skipped.size());
  fs << "rms_px" << calibration_rms;
  fs << "input_rotate" << options.rotate;
  fs << "fix_k3" << (options.fix_k3 ? 1 : 0);
  fs << "tilt_deg_min" << tilt_min;
  fs << "tilt_deg_max" << tilt_max;
  fs << "tilt_deg_mean" << tilt_sum / calibration.size();
  fs << "distance_m_min" << distance_min;
  fs << "distance_m_max" << distance_max;
  fs << "distance_m_mean" << distance_sum / calibration.size();
  fs << "coverage_u_min" << u_min / image_size.width;
  fs << "coverage_u_max" << u_max / image_size.width;
  fs << "coverage_v_min" << v_min / image_size.height;
  fs << "coverage_v_max" << v_max / image_size.height;
  fs << "images" << "[";
  for (const auto& data : calibration) {
    fs << "{" << "file" << std::filesystem::path(data.file).filename().string()
       << "rms_px" << data.rms_px << "}";
  }
  fs << "]";
  fs << "}";
  fs << "holdout" << "{";
  fs << "num_images" << static_cast<int>(holdout.size());
  fs << "mean_rms_px" << holdout_mean;
  fs << "max_rms_px" << holdout_max;
  fs << "images" << "[";
  for (const auto& data : holdout) {
    fs << "{" << "file" << std::filesystem::path(data.file).filename().string()
       << "rms_px" << data.rms_px << "}";
  }
  fs << "]";
  fs << "}";
  fs.release();

  if (!options.reproj_dir.empty()) {
    const std::string reproj_dir =
        camera_calib::expandUserPath(options.reproj_dir);
    std::error_code ec;
    std::filesystem::create_directories(reproj_dir, ec);
    for (const auto& data : holdout) {
      cv::Mat view;
      drawHoldoutReprojection(data, object_points, camera_matrix, distortion,
                              view);
      const std::filesystem::path out =
          std::filesystem::path(reproj_dir) /
          (std::filesystem::path(data.file).stem().string() + "_reproj.png");
      cv::imwrite(out.string(), view);
    }
  }

  // 文本报告（同时打印到终端）
  std::ostringstream report;
  report << std::fixed << std::setprecision(6);
  report << "相机标定报告\n";
  report << "============\n";
  report << "图像分辨率: " << image_size.width << "x" << image_size.height << "\n";
  report << "棋盘格: " << options.cols << "x" << options.rows
         << " 内角点, 方格 " << options.square << " m\n";
  report << "输入旋转: " << options.rotate << " (0=不转,1=顺90,2=180,3=逆90)\n";
  report << "标定图: " << calibration.size() << " 张有效, "
         << calibration_skipped.size() << " 张跳过\n";
  report << "标定 RMS: " << calibration_rms << " px\n";
  report << "内参 K:\n[" << camera_matrix.at<double>(0, 0) << ", 0, "
         << camera_matrix.at<double>(0, 2) << ";\n 0, "
         << camera_matrix.at<double>(1, 1) << ", "
         << camera_matrix.at<double>(1, 2) << ";\n 0, 0, 1]\n";
  report << "畸变 D: [";
  cv::Mat distortion_row = distortion.reshape(1, 1);
  for (int i = 0; i < distortion.total(); ++i) {
    if (i) report << ", ";
    report << distortion_row.at<double>(i);
  }
  report << "]\n\n";
  report << "采集范围:\n";
  report << "  棋盘格法向与光轴夹角: " << tilt_min << " ~ " << tilt_max
         << " deg (平均 " << tilt_sum / calibration.size() << ")\n";
  report << "  棋盘格到光心距离: " << distance_min << " ~ " << distance_max
         << " m (平均 " << distance_sum / calibration.size() << ")\n";
  report << "  角点像素覆盖: u " << u_min / image_size.width * 100.0 << "% ~ "
         << u_max / image_size.width * 100.0 << "%, v "
         << v_min / image_size.height * 100.0 << "% ~ "
         << v_max / image_size.height * 100.0 << "%\n\n";
  report << "标定集逐图重投影 RMS (px):\n";
  for (const auto& data : calibration) {
    report << "  " << std::filesystem::path(data.file).filename().string()
           << ": " << data.rms_px << "\n";
  }
  report << "\n留出图 (不参与标定): " << holdout.size() << " 张\n";
  if (holdout.empty()) {
    report << "  (未提供留出图；作业要求至少 3 张)\n";
  } else {
    for (const auto& data : holdout) {
      report << "  " << std::filesystem::path(data.file).filename().string()
             << ": " << data.rms_px << " px\n";
    }
    report << "  平均: " << holdout_mean << " px, 最大: " << holdout_max
           << " px\n";
    if (holdout.size() < 3) {
      report << "  警告: 留出图少于 3 张\n";
    }
  }

  std::cout << report.str();
  if (!report_path.empty()) {
    std::ofstream out(report_path);
    if (out) {
      out << report.str();
    } else {
      std::cerr << "写报告失败: " << report_path << "\n";
    }
  }
  std::cout << "camera.yml: " << output_path << "\n";
  std::cout << "报告: " << report_path << "\n";
  return 0;
}
