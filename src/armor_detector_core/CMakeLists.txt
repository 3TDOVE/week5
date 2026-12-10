cmake_minimum_required(VERSION 3.16)
project(armor_detector_core)

# 整个工程用 C++17（OpenCV 4 的官方建议标准）
if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
endif()

find_package(ament_cmake REQUIRED)   # ROS2 的构建支持
find_package(OpenCV REQUIRED)        # 核心库唯一的外部依赖

# ================= 核心共享库 =================
# 无状态：库本身不保存任何"上一次"的结果，只做 图像+参数 → 结果
add_library(armor_detector_core SHARED
  src/detector.cpp
  src/params.cpp)

# 公开头文件目录：include/（别人 #include <armor_detector_core/detector.h> 能找到）
target_include_directories(armor_detector_core PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>)

# 链接 OpenCV；PUBLIC = 用这个库的人自动获得该依赖
target_link_libraries(armor_detector_core PUBLIC ${OpenCV_LIBS})
target_compile_features(armor_detector_core PUBLIC cxx_std_17)

# 把库与头文件"导出"给下游包（armor_detect_node 会依赖它）
ament_export_include_directories(include)
ament_export_libraries(armor_detector_core)
ament_export_targets(export_${PROJECT_NAME} HAS_LIBRARY_TARGET)
ament_export_dependencies(OpenCV)

# ================= 离线检测工具（可执行程序） =================
add_executable(offline_detect tools/offline_detect.cpp)
target_link_libraries(offline_detect armor_detector_core)

# ================= 像素探针（调阈值用） =================
add_executable(pixel_probe tools/pixel_probe.cpp)
target_link_libraries(pixel_probe ${OpenCV_LIBS})

# ================= 安装 =================
install(TARGETS armor_detector_core
  EXPORT export_${PROJECT_NAME}
  LIBRARY DESTINATION lib
  ARCHIVE DESTINATION lib
  RUNTIME DESTINATION bin)
# 装到 lib/包名/ 下，ros2 run armor_detector_core offline_detect 才能找到
install(TARGETS offline_detect pixel_probe DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY include/ DESTINATION include)

ament_package()
