#include <rclcpp/rclcpp.hpp>
#include <rcl_interfaces/msg/set_parameters_result.hpp>
#include <turtle_circle/msg/robot_status.hpp>

#include <chrono>
#include <cmath>
#include <functional>
#include <memory>
#include <random>
#include <vector>


class StatusPublisher : public rclcpp::Node
{
public:
  StatusPublisher() : Node("status_publisher")
  {
  
    publish_rate_  = this->declare_parameter("publish_rate", 10.0);
    max_linear_v_  = this->declare_parameter("max_linear_speed", 1.0);
    max_angular_v_ = this->declare_parameter("max_angular_speed", 1.0);

    // ---------- ② 创建发布者 ----------
    pub_ = this->create_publisher<turtle_circle::msg::RobotStatus>(
      "/robot_status", 10);

    // ---------- ③ 创建定时器（频率来自参数）----------
    create_timer();

    // ---------- ④ 注册参数更新回调 ----------
    param_cb_ = this->add_on_set_parameters_callback(
      std::bind(&StatusPublisher::on_parameters_set, this,
                std::placeholders::_1));

    // ---------- ⑤ 随机数 + 计时 ----------
    gen_.seed(std::random_device{}());
    last_time_ = this->now();

    RCLCPP_INFO(this->get_logger(),
      "状态发布者已启动 | 频率 %.1f Hz | 线速度上限 %.2f m/s | 角速度上限 %.2f rad/s",
      publish_rate_, max_linear_v_, max_angular_v_);
  }

private:
  // 按当前 publish_rate_ 创建（或重建）定时器
  void create_timer()
  {
    const auto period =
      std::chrono::duration_cast<std::chrono::nanoseconds>(
      std::chrono::duration<double>(1.0 / publish_rate_));

    timer_ = this->create_wall_timer(
      period, std::bind(&StatusPublisher::publish_status, this));
  }

  // 定时器回调：生成带噪声的模拟位姿并发布
  void publish_status()
  {
    const rclcpp::Time now = this->now();
    const double dt = (now - last_time_).seconds();
    last_time_ = now;

    // ---------- 1. 真值：绕圆运动 ----------
    t_ += omega_ * dt;
    const double true_x   = cx_ + radius_ * std::cos(t_);
    const double true_y   = cy_ + radius_ * std::sin(t_);
    const double true_yaw = normalize_angle(t_ + M_PI_2);
    const double true_v   = std::min(radius_ * omega_, max_linear_v_);
    const double true_w   = std::min(omega_, max_angular_v_);

    // ---------- 2. 叠加噪声 ----------
    turtle_circle::msg::RobotStatus msg;
    msg.x         = true_x  + noise_(gen_);
    msg.y         = true_y  + noise_(gen_);
    msg.yaw       = normalize_angle(true_yaw + noise_(gen_) * 0.5);
    msg.linear_v  = true_v  + std::fabs(noise_(gen_));
    msg.angular_v = true_w  + std::fabs(noise_(gen_));

    // ---------- 3. 发布 ----------
    pub_->publish(msg);

    // ---------- 4. 每 10 次打印一次 ----------
    ++count_;
    if (count_ % 10 == 0) {
      RCLCPP_INFO(this->get_logger(),
        "真值(%.2f, %.2f) → 发布(%.3f, %.3f) | 本次噪声 %.4f",
        true_x, true_y, msg.x, msg.y, msg.x - true_x);
    }
  }

  // 参数更新回调：改了频率就重建定时器
  rcl_interfaces::msg::SetParametersResult on_parameters_set(
    const std::vector<rclcpp::Parameter> & params)
  {
    rcl_interfaces::msg::SetParametersResult result;
    result.successful = true;

    for (const auto & p : params) {
      if (p.get_name() == "publish_rate") {
        if (p.as_double() <= 0.0) {
          result.successful = false;
          result.reason = "publish_rate 必须大于 0";
          return result;
        }
        publish_rate_ = p.as_double();
        create_timer();                     // 重建定时器
        RCLCPP_INFO(this->get_logger(),
          "发布频率已更新为 %.2f Hz", publish_rate_);

      } else if (p.get_name() == "max_linear_speed") {
        max_linear_v_ = p.as_double();
        RCLCPP_INFO(this->get_logger(),
          "线速度上限已更新为 %.2f m/s", max_linear_v_);

      } else if (p.get_name() == "max_angular_speed") {
        max_angular_v_ = p.as_double();
        RCLCPP_INFO(this->get_logger(),
          "角速度上限已更新为 %.2f rad/s", max_angular_v_);
      }
    }
    return result;
  }

  // 角度归一化到 [-π, π]
  static double normalize_angle(double a)
  {
    while (a > M_PI) {a -= 2.0 * M_PI;}
    while (a < -M_PI) {a += 2.0 * M_PI;}
    return a;
  }

  // ---------- 参数 ----------
  double publish_rate_  = 10.0;
  double max_linear_v_  = 1.0;
  double max_angular_v_ = 1.0;

  // ---------- 真值状态 ----------
  double t_      = 0.0;
  double cx_     = 5.5;
  double cy_     = 5.5;
  double radius_ = 3.0;
  double omega_  = 0.5;
  rclcpp::Time last_time_{0, 0, RCL_ROS_TIME};

  // ---------- 噪声 ----------
  std::mt19937 gen_;
  std::normal_distribution<double> noise_{0.0, 0.02};

  int count_ = 0;

  // ---------- ROS 接口 ----------
  rclcpp::Publisher<turtle_circle::msg::RobotStatus>::SharedPtr pub_;
  rclcpp::TimerBase::SharedPtr timer_;
  OnSetParametersCallbackHandle::SharedPtr param_cb_;
};


int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<StatusPublisher>());
  rclcpp::shutdown();
  return 0;
}
