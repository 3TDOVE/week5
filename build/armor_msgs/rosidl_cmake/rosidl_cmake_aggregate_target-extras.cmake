# generated from rosidl_cmake/cmake/rosidl_cmake_aggregate_target-extras.cmake.in

# Create a convenience aggregate target armor_msgs::armor_msgs
# that links all generated interface targets, so downstream packages can use
# a single modern CMake target name instead of ${armor_msgs_TARGETS}.
if(armor_msgs_TARGETS AND NOT TARGET armor_msgs::armor_msgs)
  add_library(armor_msgs::armor_msgs INTERFACE IMPORTED)
  set_target_properties(armor_msgs::armor_msgs PROPERTIES
    INTERFACE_LINK_LIBRARIES "${armor_msgs_TARGETS}")
endif()
