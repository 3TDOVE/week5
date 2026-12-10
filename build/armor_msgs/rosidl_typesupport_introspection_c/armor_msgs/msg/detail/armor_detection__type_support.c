// generated from rosidl_typesupport_introspection_c/resource/idl__type_support.c.em
// with input from armor_msgs:msg/ArmorDetection.idl
// generated code does not contain a copyright notice

#include <stddef.h>
#include "armor_msgs/msg/detail/armor_detection__rosidl_typesupport_introspection_c.h"
#include "armor_msgs/msg/rosidl_typesupport_introspection_c__visibility_control.h"
#include "rosidl_typesupport_introspection_c/field_types.h"
#include "rosidl_typesupport_introspection_c/identifier.h"
#include "rosidl_typesupport_introspection_c/message_introspection.h"
#include "armor_msgs/msg/detail/armor_detection__functions.h"
#include "armor_msgs/msg/detail/armor_detection__struct.h"


// Include directives for member types
// Member `header`
#include "std_msgs/msg/header.h"
// Member `header`
#include "std_msgs/msg/detail/header__rosidl_typesupport_introspection_c.h"
// Member `armors`
#include "armor_msgs/msg/armor.h"
// Member `armors`
#include "armor_msgs/msg/detail/armor__rosidl_typesupport_introspection_c.h"

#ifdef __cplusplus
extern "C"
{
#endif

void armor_msgs__msg__ArmorDetection__rosidl_typesupport_introspection_c__ArmorDetection_init_function(
  void * message_memory, enum rosidl_runtime_c__message_initialization _init)
{
  // TODO(karsten1987): initializers are not yet implemented for typesupport c
  // see https://github.com/ros2/ros2/issues/397
  (void) _init;
  armor_msgs__msg__ArmorDetection__init(message_memory);
}

void armor_msgs__msg__ArmorDetection__rosidl_typesupport_introspection_c__ArmorDetection_fini_function(void * message_memory)
{
  armor_msgs__msg__ArmorDetection__fini(message_memory);
}

size_t armor_msgs__msg__ArmorDetection__rosidl_typesupport_introspection_c__size_function__ArmorDetection__armors(
  const void * untyped_member)
{
  const armor_msgs__msg__Armor__Sequence * member =
    (const armor_msgs__msg__Armor__Sequence *)(untyped_member);
  return member->size;
}

const void * armor_msgs__msg__ArmorDetection__rosidl_typesupport_introspection_c__get_const_function__ArmorDetection__armors(
  const void * untyped_member, size_t index)
{
  const armor_msgs__msg__Armor__Sequence * member =
    (const armor_msgs__msg__Armor__Sequence *)(untyped_member);
  return &member->data[index];
}

void * armor_msgs__msg__ArmorDetection__rosidl_typesupport_introspection_c__get_function__ArmorDetection__armors(
  void * untyped_member, size_t index)
{
  armor_msgs__msg__Armor__Sequence * member =
    (armor_msgs__msg__Armor__Sequence *)(untyped_member);
  return &member->data[index];
}

void armor_msgs__msg__ArmorDetection__rosidl_typesupport_introspection_c__fetch_function__ArmorDetection__armors(
  const void * untyped_member, size_t index, void * untyped_value)
{
  const armor_msgs__msg__Armor * item =
    ((const armor_msgs__msg__Armor *)
    armor_msgs__msg__ArmorDetection__rosidl_typesupport_introspection_c__get_const_function__ArmorDetection__armors(untyped_member, index));
  armor_msgs__msg__Armor * value =
    (armor_msgs__msg__Armor *)(untyped_value);
  *value = *item;
}

void armor_msgs__msg__ArmorDetection__rosidl_typesupport_introspection_c__assign_function__ArmorDetection__armors(
  void * untyped_member, size_t index, const void * untyped_value)
{
  armor_msgs__msg__Armor * item =
    ((armor_msgs__msg__Armor *)
    armor_msgs__msg__ArmorDetection__rosidl_typesupport_introspection_c__get_function__ArmorDetection__armors(untyped_member, index));
  const armor_msgs__msg__Armor * value =
    (const armor_msgs__msg__Armor *)(untyped_value);
  *item = *value;
}

bool armor_msgs__msg__ArmorDetection__rosidl_typesupport_introspection_c__resize_function__ArmorDetection__armors(
  void * untyped_member, size_t size)
{
  armor_msgs__msg__Armor__Sequence * member =
    (armor_msgs__msg__Armor__Sequence *)(untyped_member);
  armor_msgs__msg__Armor__Sequence__fini(member);
  return armor_msgs__msg__Armor__Sequence__init(member, size);
}

static rosidl_typesupport_introspection_c__MessageMember armor_msgs__msg__ArmorDetection__rosidl_typesupport_introspection_c__ArmorDetection_message_member_array[2] = {
  {
    "header",  // name
    rosidl_typesupport_introspection_c__ROS_TYPE_MESSAGE,  // type
    0,  // upper bound of string
    NULL,  // members of sub message (initialized later)
    false,  // is key
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(armor_msgs__msg__ArmorDetection, header),  // bytes offset in struct
    NULL,  // default value
    NULL,  // size() function pointer
    NULL,  // get_const(index) function pointer
    NULL,  // get(index) function pointer
    NULL,  // fetch(index, &value) function pointer
    NULL,  // assign(index, value) function pointer
    NULL  // resize(index) function pointer
  },
  {
    "armors",  // name
    rosidl_typesupport_introspection_c__ROS_TYPE_MESSAGE,  // type
    0,  // upper bound of string
    NULL,  // members of sub message (initialized later)
    false,  // is key
    true,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(armor_msgs__msg__ArmorDetection, armors),  // bytes offset in struct
    NULL,  // default value
    armor_msgs__msg__ArmorDetection__rosidl_typesupport_introspection_c__size_function__ArmorDetection__armors,  // size() function pointer
    armor_msgs__msg__ArmorDetection__rosidl_typesupport_introspection_c__get_const_function__ArmorDetection__armors,  // get_const(index) function pointer
    armor_msgs__msg__ArmorDetection__rosidl_typesupport_introspection_c__get_function__ArmorDetection__armors,  // get(index) function pointer
    armor_msgs__msg__ArmorDetection__rosidl_typesupport_introspection_c__fetch_function__ArmorDetection__armors,  // fetch(index, &value) function pointer
    armor_msgs__msg__ArmorDetection__rosidl_typesupport_introspection_c__assign_function__ArmorDetection__armors,  // assign(index, value) function pointer
    armor_msgs__msg__ArmorDetection__rosidl_typesupport_introspection_c__resize_function__ArmorDetection__armors  // resize(index) function pointer
  }
};

static const rosidl_typesupport_introspection_c__MessageMembers armor_msgs__msg__ArmorDetection__rosidl_typesupport_introspection_c__ArmorDetection_message_members = {
  "armor_msgs__msg",  // message namespace
  "ArmorDetection",  // message name
  2,  // number of fields
  sizeof(armor_msgs__msg__ArmorDetection),
  false,  // has_any_key_member_
  armor_msgs__msg__ArmorDetection__rosidl_typesupport_introspection_c__ArmorDetection_message_member_array,  // message members
  armor_msgs__msg__ArmorDetection__rosidl_typesupport_introspection_c__ArmorDetection_init_function,  // function to initialize message memory (memory has to be allocated)
  armor_msgs__msg__ArmorDetection__rosidl_typesupport_introspection_c__ArmorDetection_fini_function  // function to terminate message instance (will not free memory)
};

// this is not const since it must be initialized on first access
// since C does not allow non-integral compile-time constants
static rosidl_message_type_support_t armor_msgs__msg__ArmorDetection__rosidl_typesupport_introspection_c__ArmorDetection_message_type_support_handle = {
  0,
  &armor_msgs__msg__ArmorDetection__rosidl_typesupport_introspection_c__ArmorDetection_message_members,
  get_message_typesupport_handle_function,
  &armor_msgs__msg__ArmorDetection__get_type_hash,
  &armor_msgs__msg__ArmorDetection__get_type_description,
  &armor_msgs__msg__ArmorDetection__get_type_description_sources,
};

ROSIDL_TYPESUPPORT_INTROSPECTION_C_EXPORT_armor_msgs
const rosidl_message_type_support_t *
ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_introspection_c, armor_msgs, msg, ArmorDetection)() {
  armor_msgs__msg__ArmorDetection__rosidl_typesupport_introspection_c__ArmorDetection_message_member_array[0].members_ =
    ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_introspection_c, std_msgs, msg, Header)();
  armor_msgs__msg__ArmorDetection__rosidl_typesupport_introspection_c__ArmorDetection_message_member_array[1].members_ =
    ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_introspection_c, armor_msgs, msg, Armor)();
  if (!armor_msgs__msg__ArmorDetection__rosidl_typesupport_introspection_c__ArmorDetection_message_type_support_handle.typesupport_identifier) {
    armor_msgs__msg__ArmorDetection__rosidl_typesupport_introspection_c__ArmorDetection_message_type_support_handle.typesupport_identifier =
      rosidl_typesupport_introspection_c__identifier;
  }
  return &armor_msgs__msg__ArmorDetection__rosidl_typesupport_introspection_c__ArmorDetection_message_type_support_handle;
}
#ifdef __cplusplus
}
#endif
