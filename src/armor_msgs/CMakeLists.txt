cmake_minimum_required(VERSION 3.16)
project(armor_msgs)

find_package(ament_cmake REQUIRED)
find_package(rosidl_default_generators REQUIRED)   # 消息代码生成器
find_package(std_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)

# 核心：把 .msg 生成对应的 C++ 类（"快递单印刷厂"）
rosidl_generate_interfaces(${PROJECT_NAME}
  "msg/Armor.msg"
  "msg/ArmorDetection.msg"
  "msg/ArmorPose.msg"
  "msg/ArmorPoseArray.msg"
  DEPENDENCIES std_msgs geometry_msgs)

ament_export_dependencies(rosidl_default_runtime)
ament_package()
