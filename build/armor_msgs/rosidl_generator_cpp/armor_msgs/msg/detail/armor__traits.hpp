// generated from rosidl_generator_cpp/resource/idl__traits.hpp.em
// with input from armor_msgs:msg/Armor.idl
// generated code does not contain a copyright notice

// IWYU pragma: private, include "armor_msgs/msg/armor.hpp"


#ifndef ARMOR_MSGS__MSG__DETAIL__ARMOR__TRAITS_HPP_
#define ARMOR_MSGS__MSG__DETAIL__ARMOR__TRAITS_HPP_

#include <stdint.h>

#include <sstream>
#include <string>
#include <type_traits>

#include "armor_msgs/msg/detail/armor__struct.hpp"
#include "rosidl_runtime_cpp/traits.hpp"

// Include directives for member types
// Member 'corners'
#include "geometry_msgs/msg/detail/point32__traits.hpp"

namespace armor_msgs
{

namespace msg
{

inline void to_flow_style_yaml(
  const Armor & msg,
  std::ostream & out)
{
  out << "{";
  // member: color
  {
    out << "color: ";
    rosidl_generator_traits::value_to_yaml(msg.color, out);
    out << ", ";
  }

  // member: corners
  {
    if (msg.corners.size() == 0) {
      out << "corners: []";
    } else {
      out << "corners: [";
      size_t pending_items = msg.corners.size();
      for (auto item : msg.corners) {
        to_flow_style_yaml(item, out);
        if (--pending_items > 0) {
          out << ", ";
        }
      }
      out << "]";
    }
  }
  out << "}";
}  // NOLINT(readability/fn_size)

inline void to_block_style_yaml(
  const Armor & msg,
  std::ostream & out, size_t indentation = 0)
{
  // member: color
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "color: ";
    rosidl_generator_traits::value_to_yaml(msg.color, out);
    out << "\n";
  }

  // member: corners
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    if (msg.corners.size() == 0) {
      out << "corners: []\n";
    } else {
      out << "corners:\n";
      for (auto item : msg.corners) {
        if (indentation > 0) {
          out << std::string(indentation, ' ');
        }
        out << "-\n";
        to_block_style_yaml(item, out, indentation + 2);
      }
    }
  }
}  // NOLINT(readability/fn_size)

inline std::string to_yaml(const Armor & msg, bool use_flow_style = false)
{
  std::ostringstream out;
  if (use_flow_style) {
    to_flow_style_yaml(msg, out);
  } else {
    to_block_style_yaml(msg, out);
  }
  return out.str();
}

}  // namespace msg

}  // namespace armor_msgs

namespace rosidl_generator_traits
{

[[deprecated("use armor_msgs::msg::to_block_style_yaml() instead")]]
inline void to_yaml(
  const armor_msgs::msg::Armor & msg,
  std::ostream & out, size_t indentation = 0)
{
  armor_msgs::msg::to_block_style_yaml(msg, out, indentation);
}

[[deprecated("use armor_msgs::msg::to_yaml() instead")]]
inline std::string to_yaml(const armor_msgs::msg::Armor & msg)
{
  return armor_msgs::msg::to_yaml(msg);
}

template<>
inline const char * data_type<armor_msgs::msg::Armor>()
{
  return "armor_msgs::msg::Armor";
}

template<>
inline const char * name<armor_msgs::msg::Armor>()
{
  return "armor_msgs/msg/Armor";
}

template<>
struct has_fixed_size<armor_msgs::msg::Armor>
  : std::integral_constant<bool, has_fixed_size<geometry_msgs::msg::Point32>::value> {};

template<>
struct has_bounded_size<armor_msgs::msg::Armor>
  : std::integral_constant<bool, has_bounded_size<geometry_msgs::msg::Point32>::value> {};

template<>
struct is_message<armor_msgs::msg::Armor>
  : std::true_type {};

}  // namespace rosidl_generator_traits

#endif  // ARMOR_MSGS__MSG__DETAIL__ARMOR__TRAITS_HPP_
