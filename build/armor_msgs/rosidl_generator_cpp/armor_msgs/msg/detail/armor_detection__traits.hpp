// generated from rosidl_generator_cpp/resource/idl__traits.hpp.em
// with input from armor_msgs:msg/ArmorDetection.idl
// generated code does not contain a copyright notice

// IWYU pragma: private, include "armor_msgs/msg/armor_detection.hpp"


#ifndef ARMOR_MSGS__MSG__DETAIL__ARMOR_DETECTION__TRAITS_HPP_
#define ARMOR_MSGS__MSG__DETAIL__ARMOR_DETECTION__TRAITS_HPP_

#include <stdint.h>

#include <sstream>
#include <string>
#include <type_traits>

#include "armor_msgs/msg/detail/armor_detection__struct.hpp"
#include "rosidl_runtime_cpp/traits.hpp"

// Include directives for member types
// Member 'header'
#include "std_msgs/msg/detail/header__traits.hpp"
// Member 'armors'
#include "armor_msgs/msg/detail/armor__traits.hpp"

namespace armor_msgs
{

namespace msg
{

inline void to_flow_style_yaml(
  const ArmorDetection & msg,
  std::ostream & out)
{
  out << "{";
  // member: header
  {
    out << "header: ";
    to_flow_style_yaml(msg.header, out);
    out << ", ";
  }

  // member: armors
  {
    if (msg.armors.size() == 0) {
      out << "armors: []";
    } else {
      out << "armors: [";
      size_t pending_items = msg.armors.size();
      for (auto item : msg.armors) {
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
  const ArmorDetection & msg,
  std::ostream & out, size_t indentation = 0)
{
  // member: header
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "header:\n";
    to_block_style_yaml(msg.header, out, indentation + 2);
  }

  // member: armors
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    if (msg.armors.size() == 0) {
      out << "armors: []\n";
    } else {
      out << "armors:\n";
      for (auto item : msg.armors) {
        if (indentation > 0) {
          out << std::string(indentation, ' ');
        }
        out << "-\n";
        to_block_style_yaml(item, out, indentation + 2);
      }
    }
  }
}  // NOLINT(readability/fn_size)

inline std::string to_yaml(const ArmorDetection & msg, bool use_flow_style = false)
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
  const armor_msgs::msg::ArmorDetection & msg,
  std::ostream & out, size_t indentation = 0)
{
  armor_msgs::msg::to_block_style_yaml(msg, out, indentation);
}

[[deprecated("use armor_msgs::msg::to_yaml() instead")]]
inline std::string to_yaml(const armor_msgs::msg::ArmorDetection & msg)
{
  return armor_msgs::msg::to_yaml(msg);
}

template<>
inline const char * data_type<armor_msgs::msg::ArmorDetection>()
{
  return "armor_msgs::msg::ArmorDetection";
}

template<>
inline const char * name<armor_msgs::msg::ArmorDetection>()
{
  return "armor_msgs/msg/ArmorDetection";
}

template<>
struct has_fixed_size<armor_msgs::msg::ArmorDetection>
  : std::integral_constant<bool, false> {};

template<>
struct has_bounded_size<armor_msgs::msg::ArmorDetection>
  : std::integral_constant<bool, false> {};

template<>
struct is_message<armor_msgs::msg::ArmorDetection>
  : std::true_type {};

}  // namespace rosidl_generator_traits

#endif  // ARMOR_MSGS__MSG__DETAIL__ARMOR_DETECTION__TRAITS_HPP_
