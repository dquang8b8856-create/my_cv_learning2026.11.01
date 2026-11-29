// ============================================================
//  patrol_client.cpp
//  任务 2：服务通信 —— 客户端
//
//  用法：
//    ros2 run turtle_circle patrol_client 8.0 8.0
// ============================================================

#include <rclcpp/rclcpp.hpp>
#include <turtle_circle/srv/patrol.hpp>

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <memory>

using Patrol = turtle_circle::srv::Patrol;


int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);

  if (argc < 3) {
    std::cout << "用法: ros2 run turtle_circle patrol_client <x> <y>" << std::endl;
    std::cout << "例如: ros2 run turtle_circle patrol_client 8.0 8.0" << std::endl;
    rclcpp::shutdown();
    return 1;
  }

  auto node = std::make_shared<rclcpp::Node>("patrol_client");
  auto client = node->create_client<Patrol>("/patrol");

  // ---------- ① 等服务器上线（最多 5 秒）----------
  RCLCPP_INFO(node->get_logger(), "等待 /patrol 服务...");
  if (!client->wait_for_service(std::chrono::seconds(5))) {
    RCLCPP_ERROR(node->get_logger(), "服务 /patrol 不存在，请先启动 patrol_server");
    rclcpp::shutdown();
    return 1;
  }

  // ---------- ② 组装请求 ----------
  auto request = std::make_shared<Patrol::Request>();
  request->x = std::atof(argv[1]);
  request->y = std::atof(argv[2]);

  RCLCPP_INFO(node->get_logger(),
    "发送巡逻目标: (%.2f, %.2f)", request->x, request->y);

  // ---------- ③ 发送请求 ----------
  auto future = client->async_send_request(request);

  // ---------- ④ 等应答 ----------
  if (rclcpp::spin_until_future_complete(node, future) ==
    rclcpp::FutureReturnCode::SUCCESS)
  {
    auto response = future.get();
    RCLCPP_INFO(node->get_logger(),
      "服务端应答 → 是否到达: %s | 剩余距离: %.3f m",
      response->reached ? "是" : "否",
      response->remaining_distance);
  } else {
    RCLCPP_ERROR(node->get_logger(), "调用服务失败");
  }

  rclcpp::shutdown();
  return 0;
}
