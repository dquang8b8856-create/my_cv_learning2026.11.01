cmake_minimum_required(VERSION 3.8)
project(turtle_circle)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(turtlesim REQUIRED)

# ===== 节点 1：画圆发布者 =====
add_executable(circle_publisher src/circle_publisher.cpp)
ament_target_dependencies(circle_publisher
  rclcpp
  geometry_msgs
)

# ===== 节点 2：位姿订阅者 =====
add_executable(pose_subscriber src/pose_subscriber.cpp)
ament_target_dependencies(pose_subscriber
  rclcpp
  turtlesim
)

# ===== 安装（漏了这步 ros2 run 找不到程序）=====
install(TARGETS
  circle_publisher
  pose_subscriber
  DESTINATION lib/${PROJECT_NAME}
)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  set(ament_cmake_copyright_FOUND TRUE)
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()
