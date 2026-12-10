// generated from rosidl_generator_cpp/resource/idl__builder.hpp.em
// with input from armor_msgs:msg/Armor.idl
// generated code does not contain a copyright notice

// IWYU pragma: private, include "armor_msgs/msg/armor.hpp"


#ifndef ARMOR_MSGS__MSG__DETAIL__ARMOR__BUILDER_HPP_
#define ARMOR_MSGS__MSG__DETAIL__ARMOR__BUILDER_HPP_

#include <algorithm>
#include <utility>

#include "armor_msgs/msg/detail/armor__struct.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


namespace armor_msgs
{

namespace msg
{

namespace builder
{

class Init_Armor_corners
{
public:
  explicit Init_Armor_corners(::armor_msgs::msg::Armor & msg)
  : msg_(msg)
  {}
  ::armor_msgs::msg::Armor corners(::armor_msgs::msg::Armor::_corners_type arg)
  {
    msg_.corners = std::move(arg);
    return std::move(msg_);
  }

private:
  ::armor_msgs::msg::Armor msg_;
};

class Init_Armor_color
{
public:
  Init_Armor_color()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  Init_Armor_corners color(::armor_msgs::msg::Armor::_color_type arg)
  {
    msg_.color = std::move(arg);
    return Init_Armor_corners(msg_);
  }

private:
  ::armor_msgs::msg::Armor msg_;
};

}  // namespace builder

}  // namespace msg

template<typename MessageType>
auto build();

template<>
inline
auto build<::armor_msgs::msg::Armor>()
{
  return armor_msgs::msg::builder::Init_Armor_color();
}

}  // namespace armor_msgs

#endif  // ARMOR_MSGS__MSG__DETAIL__ARMOR__BUILDER_HPP_
