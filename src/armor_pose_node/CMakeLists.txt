cmake_minimum_required(VERSION 3.16)
project(armor_pose_node)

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
find_package(armor_pose_core REQUIRED)
find_package(armor_msgs REQUIRED)

add_executable(pose_node src/pose_node.cpp)

ament_target_dependencies(pose_node
  rclcpp sensor_msgs std_msgs std_srvs armor_pose_core armor_msgs)
target_link_libraries(pose_node cv_bridge::cv_bridge ${OpenCV_LIBS})

install(TARGETS pose_node DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY config launch DESTINATION share/${PROJECT_NAME})

ament_package()
