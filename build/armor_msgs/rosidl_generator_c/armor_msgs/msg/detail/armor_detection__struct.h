// NOLINT: This file starts with a BOM since it contain non-ASCII characters
// generated from rosidl_generator_c/resource/idl__struct.h.em
// with input from armor_msgs:msg/ArmorDetection.idl
// generated code does not contain a copyright notice

// IWYU pragma: private, include "armor_msgs/msg/armor_detection.h"


#ifndef ARMOR_MSGS__MSG__DETAIL__ARMOR_DETECTION__STRUCT_H_
#define ARMOR_MSGS__MSG__DETAIL__ARMOR_DETECTION__STRUCT_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Constants defined in the message

// Include directives for member types
// Member 'header'
#include "std_msgs/msg/detail/header__struct.h"
// Member 'armors'
#include "armor_msgs/msg/detail/armor__struct.h"

/// Struct defined in msg/ArmorDetection in the package armor_msgs.
/**
  * 一帧一条检测消息（对应课程第 6.2 节参考设计）
 */
typedef struct armor_msgs__msg__ArmorDetection
{
  /// 契约A：直接透传输入图像 header（时间戳 + frame_id）
  std_msgs__msg__Header header;
  /// 契约C：本帧检出的实例列表；有效帧无目标时为空数组（不填 0 占位）
  /// 实例之间无先后；实例内部 0~3 顺序固定（契约B，见 Armor.msg）
  armor_msgs__msg__Armor__Sequence armors;
} armor_msgs__msg__ArmorDetection;

// Struct for a sequence of armor_msgs__msg__ArmorDetection.
typedef struct armor_msgs__msg__ArmorDetection__Sequence
{
  armor_msgs__msg__ArmorDetection * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} armor_msgs__msg__ArmorDetection__Sequence;

#ifdef __cplusplus
}
#endif

#endif  // ARMOR_MSGS__MSG__DETAIL__ARMOR_DETECTION__STRUCT_H_
