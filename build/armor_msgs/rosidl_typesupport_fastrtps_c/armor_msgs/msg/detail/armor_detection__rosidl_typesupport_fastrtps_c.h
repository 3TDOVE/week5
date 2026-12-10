// generated from rosidl_typesupport_fastrtps_c/resource/idl__rosidl_typesupport_fastrtps_c.h.em
// with input from armor_msgs:msg/ArmorDetection.idl
// generated code does not contain a copyright notice
#ifndef ARMOR_MSGS__MSG__DETAIL__ARMOR_DETECTION__ROSIDL_TYPESUPPORT_FASTRTPS_C_H_
#define ARMOR_MSGS__MSG__DETAIL__ARMOR_DETECTION__ROSIDL_TYPESUPPORT_FASTRTPS_C_H_


#include <stddef.h>
#include "rosidl_runtime_c/message_type_support_struct.h"
#include "rosidl_typesupport_interface/macros.h"
#include "armor_msgs/msg/rosidl_typesupport_fastrtps_c__visibility_control.h"
#include "armor_msgs/msg/detail/armor_detection__struct.h"
#include "fastcdr/Cdr.h"

#ifdef __cplusplus
extern "C"
{
#endif

ROSIDL_TYPESUPPORT_FASTRTPS_C_PUBLIC_armor_msgs
bool cdr_serialize_armor_msgs__msg__ArmorDetection(
  const armor_msgs__msg__ArmorDetection * ros_message,
  eprosima::fastcdr::Cdr & cdr);

ROSIDL_TYPESUPPORT_FASTRTPS_C_PUBLIC_armor_msgs
bool cdr_deserialize_armor_msgs__msg__ArmorDetection(
  eprosima::fastcdr::Cdr &,
  armor_msgs__msg__ArmorDetection * ros_message);

ROSIDL_TYPESUPPORT_FASTRTPS_C_PUBLIC_armor_msgs
size_t get_serialized_size_armor_msgs__msg__ArmorDetection(
  const void * untyped_ros_message,
  size_t current_alignment);

ROSIDL_TYPESUPPORT_FASTRTPS_C_PUBLIC_armor_msgs
size_t max_serialized_size_armor_msgs__msg__ArmorDetection(
  bool & full_bounded,
  bool & is_plain,
  size_t current_alignment);

ROSIDL_TYPESUPPORT_FASTRTPS_C_PUBLIC_armor_msgs
bool cdr_serialize_key_armor_msgs__msg__ArmorDetection(
  const armor_msgs__msg__ArmorDetection * ros_message,
  eprosima::fastcdr::Cdr & cdr);

ROSIDL_TYPESUPPORT_FASTRTPS_C_PUBLIC_armor_msgs
size_t get_serialized_size_key_armor_msgs__msg__ArmorDetection(
  const void * untyped_ros_message,
  size_t current_alignment);

ROSIDL_TYPESUPPORT_FASTRTPS_C_PUBLIC_armor_msgs
size_t max_serialized_size_key_armor_msgs__msg__ArmorDetection(
  bool & full_bounded,
  bool & is_plain,
  size_t current_alignment);

ROSIDL_TYPESUPPORT_FASTRTPS_C_PUBLIC_armor_msgs
const rosidl_message_type_support_t *
ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_fastrtps_c, armor_msgs, msg, ArmorDetection)();

#ifdef __cplusplus
}
#endif

#endif  // ARMOR_MSGS__MSG__DETAIL__ARMOR_DETECTION__ROSIDL_TYPESUPPORT_FASTRTPS_C_H_
