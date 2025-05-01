cmake_minimum_required(VERSION 3.8)
project(gimbal_process)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(rm_interfaces REQUIRED)
find_package(sensor_msgs REQUIRED)

add_executable(gimbal_process 
  src/gimbal_process.cpp
  
)
target_include_directories(gimbal_process PRIVATE
  include
)
ament_target_dependencies(gimbal_process
  rclcpp
  std_msgs
  rm_interfaces
  sensor_msgs
)

install(TARGETS
  gimbal_process
  DESTINATION lib/${PROJECT_NAME}
)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  set(ament_cmake_copyright_FOUND TRUE)
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()