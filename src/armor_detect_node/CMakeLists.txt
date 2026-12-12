cmake_minimum_required(VERSION 3.16)
project(armor_detect_node)

if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(std_srvs REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(OpenCV REQUIRED)
find_package(armor_detector_core REQUIRED)   # 依赖我们的核心库
find_package(armor_msgs REQUIRED)            # 依赖我们的消息包

add_executable(detect_node src/detect_node.cpp)

# ament_target_dependencies：一次性带上各包的 include 目录与库
ament_target_dependencies(detect_node
  rclcpp sensor_msgs std_srvs armor_detector_core armor_msgs)
# Jazzy 版 cv_bridge 是"现代 CMake 目标"导出方式（cv_bridge::cv_bridge），
# ament_target_dependencies 拿不到它的头文件路径，必须显式链接目标
target_link_libraries(detect_node cv_bridge::cv_bridge ${OpenCV_LIBS})

install(TARGETS detect_node DESTINATION lib/${PROJECT_NAME})

ament_package()
