// generated from rosidl_generator_cpp/resource/idl__builder.hpp.em
// with input from armor_msgs:msg/ArmorDetection.idl
// generated code does not contain a copyright notice

// IWYU pragma: private, include "armor_msgs/msg/armor_detection.hpp"


#ifndef ARMOR_MSGS__MSG__DETAIL__ARMOR_DETECTION__BUILDER_HPP_
#define ARMOR_MSGS__MSG__DETAIL__ARMOR_DETECTION__BUILDER_HPP_

#include <algorithm>
#include <utility>

#include "armor_msgs/msg/detail/armor_detection__struct.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


namespace armor_msgs
{

namespace msg
{

namespace builder
{

class Init_ArmorDetection_armors
{
public:
  explicit Init_ArmorDetection_armors(::armor_msgs::msg::ArmorDetection & msg)
  : msg_(msg)
  {}
  ::armor_msgs::msg::ArmorDetection armors(::armor_msgs::msg::ArmorDetection::_armors_type arg)
  {
    msg_.armors = std::move(arg);
    return std::move(msg_);
  }

private:
  ::armor_msgs::msg::ArmorDetection msg_;
};

class Init_ArmorDetection_header
{
public:
  Init_ArmorDetection_header()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  Init_ArmorDetection_armors header(::armor_msgs::msg::ArmorDetection::_header_type arg)
  {
    msg_.header = std::move(arg);
    return Init_ArmorDetection_armors(msg_);
  }

private:
  ::armor_msgs::msg::ArmorDetection msg_;
};

}  // namespace builder

}  // namespace msg

template<typename MessageType>
auto build();

template<>
inline
auto build<::armor_msgs::msg::ArmorDetection>()
{
  return armor_msgs::msg::builder::Init_ArmorDetection_header();
}

}  // namespace armor_msgs

#endif  // ARMOR_MSGS__MSG__DETAIL__ARMOR_DETECTION__BUILDER_HPP_
