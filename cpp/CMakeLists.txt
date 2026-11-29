cmake_minimum_required(VERSION 3.8)
project(turtle_circle)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ---------- 依赖 ----------
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(turtlesim REQUIRED)
find_package(rosidl_default_generators REQUIRED)   # 自定义消息要用

# ---------- 自定义消息接口 ----------
# 编译时会读 msg/RobotStatus.msg，生成 C++ / Python 的 RobotStatus 类
rosidl_generate_interfaces(${PROJECT_NAME}#包名
  "msg/RobotStatus.msg"
  "srv/Patrol.srv"#接口二
)

# ---------- 节点 1：画圆发布者 ----------
add_executable(circle_publisher src/circle_publisher.cpp)
ament_target_dependencies(circle_publisher
  rclcpp
  geometry_msgs
)

# ---------- 节点 2：位姿订阅者 ----------
add_executable(status_publisher src/status_publisher.cpp)
ament_target_dependencies(status_publisher rclcpp)

# ★ 用自定义消息必须链接 typesupport，否则 undefined reference
rosidl_get_typesupport_target(cpp_typesupport_target ${PROJECT_NAME} "rosidl_typesupport_cpp")
target_link_libraries(status_publisher "${cpp_typesupport_target}")

# ---------- 节点：状态订阅者 ----------
add_executable(status_subscriber src/status_subscriber.cpp)
ament_target_dependencies(status_subscriber rclcpp)
target_link_libraries(status_subscriber "${cpp_typesupport_target}")

# ---------- 节点：巡逻服务端 / 客户端 ----------
add_executable(patrol_server src/patrol_server.cpp)
ament_target_dependencies(patrol_server rclcpp geometry_msgs turtlesim)
target_link_libraries(patrol_server "${cpp_typesupport_target}")

add_executable(patrol_client src/patrol_client.cpp)
ament_target_dependencies(patrol_client rclcpp)
target_link_libraries(patrol_client "${cpp_typesupport_target}")

add_executable(pose_subscriber src/pose_subscriber.cpp)
ament_target_dependencies(pose_subscriber
  rclcpp
  turtlesim
)

# ---------- 安装（漏了这步 ros2 run 找不到程序）----------
install(TARGETS
  circle_publisher
  pose_subscriber
  status_publisher
  status_subscriber
  patrol_server
  patrol_client
  DESTINATION lib/${PROJECT_NAME}
)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  set(ament_cmake_copyright_FOUND TRUE)
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

# 让别的包能用我们的消息类型
ament_export_dependencies(rosidl_default_runtime)

ament_package()
