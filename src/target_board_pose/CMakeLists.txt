cmake_minimum_required(VERSION 3.16)
project(target_board_pose)

if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(std_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(OpenCV REQUIRED)

# 检测 + PnP + 相机模型 + 可视化，只依赖 OpenCV。
add_library(target_board_core SHARED
  src/board_detector.cpp
  src/pose_estimator.cpp
  src/camera_model.cpp
  src/visualization.cpp)

target_include_directories(target_board_core PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>)
target_link_libraries(target_board_core PUBLIC ${OpenCV_LIBS})
target_compile_features(target_board_core PUBLIC cxx_std_17)

# 实时 ROS 2 节点。
add_executable(target_pose_node src/target_pose_node.cpp)
ament_target_dependencies(target_pose_node
  rclcpp sensor_msgs std_msgs geometry_msgs)
target_link_libraries(target_pose_node
  target_board_core
  cv_bridge::cv_bridge
  ${OpenCV_LIBS})

# 离线单帧调试/验收工具。
add_executable(offline_target_pose src/offline_pose.cpp)
target_link_libraries(offline_target_pose target_board_core ${OpenCV_LIBS})

install(TARGETS target_board_core target_pose_node offline_target_pose
  LIBRARY DESTINATION lib
  ARCHIVE DESTINATION lib
  RUNTIME DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY config launch docs DESTINATION share/${PROJECT_NAME})
install(DIRECTORY test DESTINATION share/${PROJECT_NAME})
install(FILES README.md DESTINATION share/${PROJECT_NAME})

ament_package()
