// generated from rosidl_typesupport_introspection_c/resource/idl__type_support.c.em
// with input from armor_msgs:msg/Armor.idl
// generated code does not contain a copyright notice

#include <stddef.h>
#include "armor_msgs/msg/detail/armor__rosidl_typesupport_introspection_c.h"
#include "armor_msgs/msg/rosidl_typesupport_introspection_c__visibility_control.h"
#include "rosidl_typesupport_introspection_c/field_types.h"
#include "rosidl_typesupport_introspection_c/identifier.h"
#include "rosidl_typesupport_introspection_c/message_introspection.h"
#include "armor_msgs/msg/detail/armor__functions.h"
#include "armor_msgs/msg/detail/armor__struct.h"


// Include directives for member types
// Member `corners`
#include "geometry_msgs/msg/point32.h"
// Member `corners`
#include "geometry_msgs/msg/detail/point32__rosidl_typesupport_introspection_c.h"

#ifdef __cplusplus
extern "C"
{
#endif

void armor_msgs__msg__Armor__rosidl_typesupport_introspection_c__Armor_init_function(
  void * message_memory, enum rosidl_runtime_c__message_initialization _init)
{
  // TODO(karsten1987): initializers are not yet implemented for typesupport c
  // see https://github.com/ros2/ros2/issues/397
  (void) _init;
  armor_msgs__msg__Armor__init(message_memory);
}

void armor_msgs__msg__Armor__rosidl_typesupport_introspection_c__Armor_fini_function(void * message_memory)
{
  armor_msgs__msg__Armor__fini(message_memory);
}

size_t armor_msgs__msg__Armor__rosidl_typesupport_introspection_c__size_function__Armor__corners(
  const void * untyped_member)
{
  (void)untyped_member;
  return 4;
}

const void * armor_msgs__msg__Armor__rosidl_typesupport_introspection_c__get_const_function__Armor__corners(
  const void * untyped_member, size_t index)
{
  const geometry_msgs__msg__Point32 * member =
    (const geometry_msgs__msg__Point32 *)(untyped_member);
  return &member[index];
}

void * armor_msgs__msg__Armor__rosidl_typesupport_introspection_c__get_function__Armor__corners(
  void * untyped_member, size_t index)
{
  geometry_msgs__msg__Point32 * member =
    (geometry_msgs__msg__Point32 *)(untyped_member);
  return &member[index];
}

void armor_msgs__msg__Armor__rosidl_typesupport_introspection_c__fetch_function__Armor__corners(
  const void * untyped_member, size_t index, void * untyped_value)
{
  const geometry_msgs__msg__Point32 * item =
    ((const geometry_msgs__msg__Point32 *)
    armor_msgs__msg__Armor__rosidl_typesupport_introspection_c__get_const_function__Armor__corners(untyped_member, index));
  geometry_msgs__msg__Point32 * value =
    (geometry_msgs__msg__Point32 *)(untyped_value);
  *value = *item;
}

void armor_msgs__msg__Armor__rosidl_typesupport_introspection_c__assign_function__Armor__corners(
  void * untyped_member, size_t index, const void * untyped_value)
{
  geometry_msgs__msg__Point32 * item =
    ((geometry_msgs__msg__Point32 *)
    armor_msgs__msg__Armor__rosidl_typesupport_introspection_c__get_function__Armor__corners(untyped_member, index));
  const geometry_msgs__msg__Point32 * value =
    (const geometry_msgs__msg__Point32 *)(untyped_value);
  *item = *value;
}

static rosidl_typesupport_introspection_c__MessageMember armor_msgs__msg__Armor__rosidl_typesupport_introspection_c__Armor_message_member_array[2] = {
  {
    "color",  // name
    rosidl_typesupport_introspection_c__ROS_TYPE_UINT8,  // type
    0,  // upper bound of string
    NULL,  // members of sub message
    false,  // is key
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(armor_msgs__msg__Armor, color),  // bytes offset in struct
    NULL,  // default value
    NULL,  // size() function pointer
    NULL,  // get_const(index) function pointer
    NULL,  // get(index) function pointer
    NULL,  // fetch(index, &value) function pointer
    NULL,  // assign(index, value) function pointer
    NULL  // resize(index) function pointer
  },
  {
    "corners",  // name
    rosidl_typesupport_introspection_c__ROS_TYPE_MESSAGE,  // type
    0,  // upper bound of string
    NULL,  // members of sub message (initialized later)
    false,  // is key
    true,  // is array
    4,  // array size
    false,  // is upper bound
    offsetof(armor_msgs__msg__Armor, corners),  // bytes offset in struct
    NULL,  // default value
    armor_msgs__msg__Armor__rosidl_typesupport_introspection_c__size_function__Armor__corners,  // size() function pointer
    armor_msgs__msg__Armor__rosidl_typesupport_introspection_c__get_const_function__Armor__corners,  // get_const(index) function pointer
    armor_msgs__msg__Armor__rosidl_typesupport_introspection_c__get_function__Armor__corners,  // get(index) function pointer
    armor_msgs__msg__Armor__rosidl_typesupport_introspection_c__fetch_function__Armor__corners,  // fetch(index, &value) function pointer
    armor_msgs__msg__Armor__rosidl_typesupport_introspection_c__assign_function__Armor__corners,  // assign(index, value) function pointer
    NULL  // resize(index) function pointer
  }
};

static const rosidl_typesupport_introspection_c__MessageMembers armor_msgs__msg__Armor__rosidl_typesupport_introspection_c__Armor_message_members = {
  "armor_msgs__msg",  // message namespace
  "Armor",  // message name
  2,  // number of fields
  sizeof(armor_msgs__msg__Armor),
  false,  // has_any_key_member_
  armor_msgs__msg__Armor__rosidl_typesupport_introspection_c__Armor_message_member_array,  // message members
  armor_msgs__msg__Armor__rosidl_typesupport_introspection_c__Armor_init_function,  // function to initialize message memory (memory has to be allocated)
  armor_msgs__msg__Armor__rosidl_typesupport_introspection_c__Armor_fini_function  // function to terminate message instance (will not free memory)
};

// this is not const since it must be initialized on first access
// since C does not allow non-integral compile-time constants
static rosidl_message_type_support_t armor_msgs__msg__Armor__rosidl_typesupport_introspection_c__Armor_message_type_support_handle = {
  0,
  &armor_msgs__msg__Armor__rosidl_typesupport_introspection_c__Armor_message_members,
  get_message_typesupport_handle_function,
  &armor_msgs__msg__Armor__get_type_hash,
  &armor_msgs__msg__Armor__get_type_description,
  &armor_msgs__msg__Armor__get_type_description_sources,
};

ROSIDL_TYPESUPPORT_INTROSPECTION_C_EXPORT_armor_msgs
const rosidl_message_type_support_t *
ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_introspection_c, armor_msgs, msg, Armor)() {
  armor_msgs__msg__Armor__rosidl_typesupport_introspection_c__Armor_message_member_array[1].members_ =
    ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_introspection_c, geometry_msgs, msg, Point32)();
  if (!armor_msgs__msg__Armor__rosidl_typesupport_introspection_c__Armor_message_type_support_handle.typesupport_identifier) {
    armor_msgs__msg__Armor__rosidl_typesupport_introspection_c__Armor_message_type_support_handle.typesupport_identifier =
      rosidl_typesupport_introspection_c__identifier;
  }
  return &armor_msgs__msg__Armor__rosidl_typesupport_introspection_c__Armor_message_type_support_handle;
}
#ifdef __cplusplus
}
#endif
