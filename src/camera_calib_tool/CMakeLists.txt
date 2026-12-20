cmake_minimum_required(VERSION 3.16)
project(camera_calib_tool)

if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(std_msgs REQUIRED)
find_package(std_srvs REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(OpenCV REQUIRED)

# 离线标定：只依赖 OpenCV，不需要相机和 ROS 运行时
add_executable(calibrate_camera src/calibrate_camera.cpp)
target_include_directories(calibrate_camera PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(calibrate_camera ${OpenCV_LIBS})

# 实时采集节点：订阅相机原图，检测棋盘格并保存
add_executable(calibration_capture src/calibration_capture.cpp)
target_include_directories(calibration_capture PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/include)
ament_target_dependencies(calibration_capture
  rclcpp sensor_msgs std_msgs std_srvs)
target_link_libraries(calibration_capture cv_bridge::cv_bridge ${OpenCV_LIBS})

install(TARGETS calibrate_camera calibration_capture
  DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY config DESTINATION share/${PROJECT_NAME})

ament_package()
