// NOLINT: This file starts with a BOM since it contain non-ASCII characters
// generated from rosidl_generator_c/resource/idl__struct.h.em
// with input from armor_msgs:msg/Armor.idl
// generated code does not contain a copyright notice

// IWYU pragma: private, include "armor_msgs/msg/armor.h"


#ifndef ARMOR_MSGS__MSG__DETAIL__ARMOR__STRUCT_H_
#define ARMOR_MSGS__MSG__DETAIL__ARMOR__STRUCT_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Constants defined in the message

/// Constant 'RED'.
enum
{
  armor_msgs__msg__Armor__RED = 0
};

/// Constant 'BLUE'.
enum
{
  armor_msgs__msg__Armor__BLUE = 1
};

// Include directives for member types
// Member 'corners'
#include "geometry_msgs/msg/detail/point32__struct.h"

/// Struct defined in msg/Armor in the package armor_msgs.
/**
  * 单个装甲板实例（对应课程第 6.2 节参考设计）
 */
typedef struct armor_msgs__msg__Armor
{
  /// 目标颜色：RED 或 BLUE
  uint8_t color;
  /// 四点定长有序（0~3）；原图像素浮点坐标；z 填 0
  /// 顺序语义：0=左灯条上端 1=右灯条上端 2=右灯条下端 3=左灯条下端
  geometry_msgs__msg__Point32 corners[4];
} armor_msgs__msg__Armor;

// Struct for a sequence of armor_msgs__msg__Armor.
typedef struct armor_msgs__msg__Armor__Sequence
{
  armor_msgs__msg__Armor * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} armor_msgs__msg__Armor__Sequence;

#ifdef __cplusplus
}
#endif

#endif  // ARMOR_MSGS__MSG__DETAIL__ARMOR__STRUCT_H_
