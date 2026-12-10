// generated from rosidl_generator_cpp/resource/idl__struct.hpp.em
// with input from armor_msgs:msg/Armor.idl
// generated code does not contain a copyright notice

// IWYU pragma: private, include "armor_msgs/msg/armor.hpp"


#ifndef ARMOR_MSGS__MSG__DETAIL__ARMOR__STRUCT_HPP_
#define ARMOR_MSGS__MSG__DETAIL__ARMOR__STRUCT_HPP_

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "rosidl_runtime_cpp/bounded_vector.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


// Include directives for member types
// Member 'corners'
#include "geometry_msgs/msg/detail/point32__struct.hpp"

#ifndef _WIN32
# define DEPRECATED__armor_msgs__msg__Armor __attribute__((deprecated))
#else
# define DEPRECATED__armor_msgs__msg__Armor __declspec(deprecated)
#endif

namespace armor_msgs
{

namespace msg
{

// message struct
template<class ContainerAllocator>
struct Armor_
{
  using Type = Armor_<ContainerAllocator>;

  explicit Armor_(rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->color = 0;
      this->corners.fill(geometry_msgs::msg::Point32_<ContainerAllocator>{_init});
    }
  }

  explicit Armor_(const ContainerAllocator & _alloc, rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  : corners(_alloc)
  {
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->color = 0;
      this->corners.fill(geometry_msgs::msg::Point32_<ContainerAllocator>{_alloc, _init});
    }
  }

  // field types and members
  using _color_type =
    uint8_t;
  _color_type color;
  using _corners_type =
    std::array<geometry_msgs::msg::Point32_<ContainerAllocator>, 4>;
  _corners_type corners;

  // setters for named parameter idiom
  Type & set__color(
    const uint8_t & _arg)
  {
    this->color = _arg;
    return *this;
  }
  Type & set__corners(
    const std::array<geometry_msgs::msg::Point32_<ContainerAllocator>, 4> & _arg)
  {
    this->corners = _arg;
    return *this;
  }

  // constant declarations
  static constexpr uint8_t RED =
    0u;
  static constexpr uint8_t BLUE =
    1u;

  // pointer types
  using RawPtr =
    armor_msgs::msg::Armor_<ContainerAllocator> *;
  using ConstRawPtr =
    const armor_msgs::msg::Armor_<ContainerAllocator> *;
  using SharedPtr =
    std::shared_ptr<armor_msgs::msg::Armor_<ContainerAllocator>>;
  using ConstSharedPtr =
    std::shared_ptr<armor_msgs::msg::Armor_<ContainerAllocator> const>;

  template<typename Deleter = std::default_delete<
      armor_msgs::msg::Armor_<ContainerAllocator>>>
  using UniquePtrWithDeleter =
    std::unique_ptr<armor_msgs::msg::Armor_<ContainerAllocator>, Deleter>;

  using UniquePtr = UniquePtrWithDeleter<>;

  template<typename Deleter = std::default_delete<
      armor_msgs::msg::Armor_<ContainerAllocator>>>
  using ConstUniquePtrWithDeleter =
    std::unique_ptr<armor_msgs::msg::Armor_<ContainerAllocator> const, Deleter>;
  using ConstUniquePtr = ConstUniquePtrWithDeleter<>;

  using WeakPtr =
    std::weak_ptr<armor_msgs::msg::Armor_<ContainerAllocator>>;
  using ConstWeakPtr =
    std::weak_ptr<armor_msgs::msg::Armor_<ContainerAllocator> const>;

  // pointer types similar to ROS 1, use SharedPtr / ConstSharedPtr instead
  // NOTE: Can't use 'using' here because GNU C++ can't parse attributes properly
  typedef DEPRECATED__armor_msgs__msg__Armor
    std::shared_ptr<armor_msgs::msg::Armor_<ContainerAllocator>>
    Ptr;
  typedef DEPRECATED__armor_msgs__msg__Armor
    std::shared_ptr<armor_msgs::msg::Armor_<ContainerAllocator> const>
    ConstPtr;

  // comparison operators
  bool operator==(const Armor_ & other) const
  {
    if (this->color != other.color) {
      return false;
    }
    if (this->corners != other.corners) {
      return false;
    }
    return true;
  }
  bool operator!=(const Armor_ & other) const
  {
    return !this->operator==(other);
  }
};  // struct Armor_

// alias to use template instance with default allocator
using Armor =
  armor_msgs::msg::Armor_<std::allocator<void>>;

// constant definitions
#if __cplusplus < 201703L
// static constexpr member variable definitions are only needed in C++14 and below, deprecated in C++17
template<typename ContainerAllocator>
constexpr uint8_t Armor_<ContainerAllocator>::RED;
#endif  // __cplusplus < 201703L
#if __cplusplus < 201703L
// static constexpr member variable definitions are only needed in C++14 and below, deprecated in C++17
template<typename ContainerAllocator>
constexpr uint8_t Armor_<ContainerAllocator>::BLUE;
#endif  // __cplusplus < 201703L

}  // namespace msg

}  // namespace armor_msgs

#endif  // ARMOR_MSGS__MSG__DETAIL__ARMOR__STRUCT_HPP_
