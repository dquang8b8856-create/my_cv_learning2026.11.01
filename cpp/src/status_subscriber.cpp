// ============================================================
//  status_subscriber.cpp
//  任务 1：自定义通信接口 —— 订阅端
//
//  功能：订阅 /robot_status，把收到的 5 个字段打印出来
// ============================================================

#include <rclcpp/rclcpp.hpp>
#include <turtle_circle/msg/robot_status.hpp>

#include <functional>
#include <memory>


class StatusSubscriber : public rclcpp::Node
{
public:
  StatusSubscriber() : Node("status_subscriber")
  {
    sub_ = this->create_subscription<turtle_circle::msg::RobotStatus>(
      "/robot_status", 10,
      std::bind(&StatusSubscriber::on_status, this, std::placeholders::_1));

    RCLCPP_INFO(this->get_logger(), "状态订阅者已启动，等待 /robot_status ...");
  }

private:
  void on_status(const turtle_circle::msg::RobotStatus::SharedPtr msg)
  {
    ++count_;
    RCLCPP_INFO(this->get_logger(),
      "[%3d] x=%7.3f  y=%7.3f  yaw=%7.3f  v=%.3f  w=%.3f",
      count_, msg->x, msg->y, msg->yaw, msg->linear_v, msg->angular_v);
  }

  rclcpp::Subscription<turtle_circle::msg::RobotStatus>::SharedPtr sub_;
  int count_ = 0;
};


int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<StatusSubscriber>());
  rclcpp::shutdown();
  return 0;
}
