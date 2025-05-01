cmake_minimum_required(VERSION 3.8)
project(angle_converter)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(tf2_ros REQUIRED)
find_package(tf2_geometry_msgs REQUIRED)
find_package(rm_interfaces REQUIRED)
find_package(rm_utils REQUIRED)
find_package(message_filters REQUIRED)

add_executable(angle_converter_node 
  src/angle_converter_node.cpp
)

ament_target_dependencies(angle_converter_node
  rclcpp
  sensor_msgs
  geometry_msgs
  tf2_ros
  tf2_geometry_msgs
  rm_interfaces
  rm_utils
  message_filters
)

install(TARGETS angle_converter_node
  DESTINATION lib/${PROJECT_NAME}
)

ament_package()