// generated from rosidl_typesupport_introspection_cpp/resource/idl__type_support.cpp.em
// with input from armor_msgs:msg/ArmorDetection.idl
// generated code does not contain a copyright notice

#include "array"
#include "cstddef"
#include "string"
#include "vector"
#include "rosidl_runtime_c/message_type_support_struct.h"
#include "rosidl_typesupport_cpp/message_type_support.hpp"
#include "rosidl_typesupport_interface/macros.h"
#include "armor_msgs/msg/detail/armor_detection__functions.h"
#include "armor_msgs/msg/detail/armor_detection__struct.hpp"
#include "rosidl_typesupport_introspection_cpp/field_types.hpp"
#include "rosidl_typesupport_introspection_cpp/identifier.hpp"
#include "rosidl_typesupport_introspection_cpp/message_introspection.hpp"
#include "rosidl_typesupport_introspection_cpp/message_type_support_decl.hpp"
#include "rosidl_typesupport_introspection_cpp/visibility_control.h"

namespace armor_msgs
{

namespace msg
{

namespace rosidl_typesupport_introspection_cpp
{

void ArmorDetection_init_function(
  void * message_memory, rosidl_runtime_cpp::MessageInitialization _init)
{
  new (message_memory) armor_msgs::msg::ArmorDetection(_init);
}

void ArmorDetection_fini_function(void * message_memory)
{
  auto typed_message = static_cast<armor_msgs::msg::ArmorDetection *>(message_memory);
  typed_message->~ArmorDetection();
}

size_t size_function__ArmorDetection__armors(const void * untyped_member)
{
  const auto * member = reinterpret_cast<const std::vector<armor_msgs::msg::Armor> *>(untyped_member);
  return member->size();
}

const void * get_const_function__ArmorDetection__armors(const void * untyped_member, size_t index)
{
  const auto & member =
    *reinterpret_cast<const std::vector<armor_msgs::msg::Armor> *>(untyped_member);
  return &member[index];
}

void * get_function__ArmorDetection__armors(void * untyped_member, size_t index)
{
  auto & member =
    *reinterpret_cast<std::vector<armor_msgs::msg::Armor> *>(untyped_member);
  return &member[index];
}

void fetch_function__ArmorDetection__armors(
  const void * untyped_member, size_t index, void * untyped_value)
{
  const auto & item = *reinterpret_cast<const armor_msgs::msg::Armor *>(
    get_const_function__ArmorDetection__armors(untyped_member, index));
  auto & value = *reinterpret_cast<armor_msgs::msg::Armor *>(untyped_value);
  value = item;
}

void assign_function__ArmorDetection__armors(
  void * untyped_member, size_t index, const void * untyped_value)
{
  auto & item = *reinterpret_cast<armor_msgs::msg::Armor *>(
    get_function__ArmorDetection__armors(untyped_member, index));
  const auto & value = *reinterpret_cast<const armor_msgs::msg::Armor *>(untyped_value);
  item = value;
}

void resize_function__ArmorDetection__armors(void * untyped_member, size_t size)
{
  auto * member =
    reinterpret_cast<std::vector<armor_msgs::msg::Armor> *>(untyped_member);
  member->resize(size);
}

static const ::rosidl_typesupport_introspection_cpp::MessageMember ArmorDetection_message_member_array[2] = {
  {
    "header",  // name
    ::rosidl_typesupport_introspection_cpp::ROS_TYPE_MESSAGE,  // type
    0,  // upper bound of string
    ::rosidl_typesupport_introspection_cpp::get_message_type_support_handle<std_msgs::msg::Header>(),  // members of sub message
    false,  // is key
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(armor_msgs::msg::ArmorDetection, header),  // bytes offset in struct
    nullptr,  // default value
    nullptr,  // size() function pointer
    nullptr,  // get_const(index) function pointer
    nullptr,  // get(index) function pointer
    nullptr,  // fetch(index, &value) function pointer
    nullptr,  // assign(index, value) function pointer
    nullptr  // resize(index) function pointer
  },
  {
    "armors",  // name
    ::rosidl_typesupport_introspection_cpp::ROS_TYPE_MESSAGE,  // type
    0,  // upper bound of string
    ::rosidl_typesupport_introspection_cpp::get_message_type_support_handle<armor_msgs::msg::Armor>(),  // members of sub message
    false,  // is key
    true,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(armor_msgs::msg::ArmorDetection, armors),  // bytes offset in struct
    nullptr,  // default value
    size_function__ArmorDetection__armors,  // size() function pointer
    get_const_function__ArmorDetection__armors,  // get_const(index) function pointer
    get_function__ArmorDetection__armors,  // get(index) function pointer
    fetch_function__ArmorDetection__armors,  // fetch(index, &value) function pointer
    assign_function__ArmorDetection__armors,  // assign(index, value) function pointer
    resize_function__ArmorDetection__armors  // resize(index) function pointer
  }
};

static const ::rosidl_typesupport_introspection_cpp::MessageMembers ArmorDetection_message_members = {
  "armor_msgs::msg",  // message namespace
  "ArmorDetection",  // message name
  2,  // number of fields
  sizeof(armor_msgs::msg::ArmorDetection),
  false,  // has_any_key_member_
  ArmorDetection_message_member_array,  // message members
  ArmorDetection_init_function,  // function to initialize message memory (memory has to be allocated)
  ArmorDetection_fini_function  // function to terminate message instance (will not free memory)
};

static const rosidl_message_type_support_t ArmorDetection_message_type_support_handle = {
  ::rosidl_typesupport_introspection_cpp::typesupport_identifier,
  &ArmorDetection_message_members,
  get_message_typesupport_handle_function,
  &armor_msgs__msg__ArmorDetection__get_type_hash,
  &armor_msgs__msg__ArmorDetection__get_type_description,
  &armor_msgs__msg__ArmorDetection__get_type_description_sources,
};

}  // namespace rosidl_typesupport_introspection_cpp

}  // namespace msg

}  // namespace armor_msgs


namespace rosidl_typesupport_introspection_cpp
{

template<>
ROSIDL_TYPESUPPORT_INTROSPECTION_CPP_PUBLIC
const rosidl_message_type_support_t *
get_message_type_support_handle<armor_msgs::msg::ArmorDetection>()
{
  return &::armor_msgs::msg::rosidl_typesupport_introspection_cpp::ArmorDetection_message_type_support_handle;
}

}  // namespace rosidl_typesupport_introspection_cpp

#ifdef __cplusplus
extern "C"
{
#endif

ROSIDL_TYPESUPPORT_INTROSPECTION_CPP_PUBLIC
const rosidl_message_type_support_t *
ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_introspection_cpp, armor_msgs, msg, ArmorDetection)() {
  return &::armor_msgs::msg::rosidl_typesupport_introspection_cpp::ArmorDetection_message_type_support_handle;
}

#ifdef __cplusplus
}
#endif
