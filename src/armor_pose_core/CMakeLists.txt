cmake_minimum_required(VERSION 3.16)
project(armor_pose_core)

if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
endif()

find_package(ament_cmake REQUIRED)
find_package(OpenCV REQUIRED)

# ================= 无状态解算库 =================
# 只做数学：图像点 + 相机参数 + 实物尺寸 -> 位姿 + 重投影误差
add_library(armor_pose_core SHARED
  src/pose_solver.cpp)

target_include_directories(armor_pose_core PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>)
target_link_libraries(armor_pose_core PUBLIC ${OpenCV_LIBS})
target_compile_features(armor_pose_core PUBLIC cxx_std_17)

# ================= 库外 I/O 辅助 =================
# 读 camera.yml、读写检测快照；不参与解算，也不依赖 ROS 2
add_library(armor_pose_io SHARED
  src/camera_io.cpp
  src/snapshot_io.cpp)

target_include_directories(armor_pose_io PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>)
target_link_libraries(armor_pose_io PUBLIC armor_pose_core ${OpenCV_LIBS})
target_compile_features(armor_pose_io PUBLIC cxx_std_17)

# 把库与头文件导出给下游包（armor_pose_node）
ament_export_include_directories(include)
ament_export_libraries(armor_pose_core armor_pose_io)
ament_export_targets(export_${PROJECT_NAME} HAS_LIBRARY_TARGET)
ament_export_dependencies(OpenCV)

# ================= 离线复算工具 =================
add_executable(offline_pose tools/offline_pose.cpp)
target_link_libraries(offline_pose armor_pose_core armor_pose_io)

# ================= 安装 =================
install(TARGETS armor_pose_core armor_pose_io
  EXPORT export_${PROJECT_NAME}
  LIBRARY DESTINATION lib
  ARCHIVE DESTINATION lib
  RUNTIME DESTINATION bin)
install(TARGETS offline_pose DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY include/ DESTINATION include)

ament_package()
