// ============================================================
//  patrol_server.cpp
//  任务 2：服务通信 —— 服务端（巡逻海龟）
//
//  设计要点（很重要的一个思想）：
//    服务回调里【不能】阻塞等海龟走到目标点，否则客户端会超时、
//    整个节点会卡死。所以拆成两部分：
//        handle_patrol()  → 只记录目标，立刻返回
//        control_loop()   → 定时器里比例控制，慢慢把海龟开过去
// ============================================================

#include <rclcpp/rclcpp.hpp>
#include <geometry_msgs/msg/twist.hpp>
#include <turtlesim/msg/pose.hpp>
#include <turtle_circle/srv/patrol.hpp>

#include <cmath>
#include <functional>
#include <memory>

using namespace std::chrono_literals;
using Patrol = turtle_circle::srv::Patrol;


class PatrolServer : public rclcpp::Node
{
public:
  PatrolServer() : Node("patrol_server")
  {
    // ---------- 参数 ----------
    max_linear_v_  = this->declare_parameter("max_linear_speed", 1.5);
    max_angular_v_ = this->declare_parameter("max_angular_speed", 2.0);
    arrive_thr_    = this->declare_parameter("arrive_threshold", 0.10);
    angle_tol_     = this->declare_parameter("angle_tolerance", 0.10);

    // ---------- ① 服务端 ----------
    srv_ = this->create_service<Patrol>(
      "/patrol",
      std::bind(&PatrolServer::handle_patrol, this,
                std::placeholders::_1, std::placeholders::_2));

    // ---------- ② 订阅海龟位姿 ----------
    pose_sub_ = this->create_subscription<turtlesim::msg::Pose>(
      "/turtle1/pose", 10,
      std::bind(&PatrolServer::on_pose, this, std::placeholders::_1));

    // ---------- ③ 发布速度指令 ----------
    cmd_pub_ = this->create_publisher<geometry_msgs::msg::Twist>(
      "/turtle1/cmd_vel", 10);

    // ---------- ④ 控制定时器（10 Hz）----------
    timer_ = this->create_wall_timer(
      100ms, std::bind(&PatrolServer::control_loop, this));

    RCLCPP_INFO(this->get_logger(),
      "巡逻服务端已启动 | 服务 /patrol | 到达阈值 %.2f m | 对准阈值 %.2f rad", arrive_thr_, angle_tol_);
  }

private:
  // ============ 收到位姿 ============
  void on_pose(const turtlesim::msg::Pose::SharedPtr msg)
  {
    x_ = msg->x;
    y_ = msg->y;
    yaw_ = msg->theta;
    pose_ready_ = true;
  }

  // ============ 服务回调：只设目标，立刻返回 ============
  void handle_patrol(
    const std::shared_ptr<Patrol::Request> req,
    std::shared_ptr<Patrol::Response> res)
  {
    if (!pose_ready_) {
      res->reached = false;
      res->remaining_distance = -1.0;
      RCLCPP_WARN(this->get_logger(), "还没收到海龟位姿，无法巡逻");
      return;
    }

    // 海龟画布范围是 0 ~ 11.09
    if (req->x < 0.0 || req->x > 11.09 || req->y < 0.0 || req->y > 11.09) {
      res->reached = false;
      res->remaining_distance = -1.0;
      RCLCPP_WARN(this->get_logger(),
        "目标 (%.2f, %.2f) 超出画布范围 [0, 11.09]", req->x, req->y);
      return;
    }

    target_x_ = req->x;
    target_y_ = req->y;
    has_target_ = true;

    const double dist = std::hypot(target_x_ - x_, target_y_ - y_);
    res->reached = (dist < arrive_thr_);
    res->remaining_distance = dist;

    RCLCPP_INFO(this->get_logger(),
      "收到巡逻目标 (%.2f, %.2f) | 当前位置 (%.2f, %.2f) | 距离 %.2f m",
      target_x_, target_y_, x_, y_, dist);
  }

  // ============ 定时器：真正驱动海龟 ============
  void control_loop()
  {
    if (!has_target_ || !pose_ready_) {
      return;
    }

    const double dx = target_x_ - x_;
    const double dy = target_y_ - y_;
    const double dist = std::hypot(dx, dy);

    // ---------- 到达判定 ----------
    if (dist < arrive_thr_) {
      publish_stop();
      has_target_ = false;
      RCLCPP_INFO(this->get_logger(),
        "✅ 已到达目标 (%.2f, %.2f)，剩余 %.3f m，停止", target_x_, target_y_, dist);
      return;
    }

    // ---------- 角度误差 ----------
    const double target_yaw = std::atan2(dy, dx);
    const double err = normalize_angle(target_yaw - yaw_);

    geometry_msgs::msg::Twist cmd;

    // ---- 两段式控制：先"转正"，再"直行" ----
    if (std::fabs(err) > angle_tol_) {
      // ① 朝向不对：原地转向，绝不前进（否则会画弧）
      cmd.linear.x = 0.0;
      cmd.angular.z = clamp(3.0 * err, -max_angular_v_, max_angular_v_);
    } else {
      // ② 已对准：直行，只做很小的方向修正
      cmd.linear.x = clamp(1.2 * dist, 0.15, max_linear_v_);
      cmd.angular.z = clamp(1.2 * err, -0.5 * max_angular_v_, 0.5 * max_angular_v_);
    }

    cmd_pub_->publish(cmd);

    // 每秒打一次进度
    ++tick_;
    if (tick_ % 10 == 0) {
      RCLCPP_INFO(this->get_logger(),
        "巡逻中... 剩余 %.2f m | 朝向误差 %.2f rad", dist, err);
    }
  }

  void publish_stop()
  {
    geometry_msgs::msg::Twist stop;
    stop.linear.x = 0.0;
    stop.angular.z = 0.0;
    cmd_pub_->publish(stop);
    tick_ = 0;
  }

  static double normalize_angle(double a)
  {
    while (a > M_PI) {a -= 2.0 * M_PI;}
    while (a < -M_PI) {a += 2.0 * M_PI;}
    return a;
  }

  static double clamp(double v, double lo, double hi)
  {
    return v < lo ? lo : (v > hi ? hi : v);
  }

  // ---------- 参数 ----------
  double max_linear_v_  = 1.5;
  double max_angular_v_ = 2.0;
  double arrive_thr_    = 0.10;
  double angle_tol_     = 0.10;

  // ---------- 当前位姿 ----------
  double x_ = 0.0;
  double y_ = 0.0;
  double yaw_ = 0.0;
  bool pose_ready_ = false;

  // ---------- 目标 ----------
  double target_x_ = 0.0;
  double target_y_ = 0.0;
  bool has_target_ = false;
  int tick_ = 0;

  // ---------- ROS 接口 ----------
  rclcpp::Service<Patrol>::SharedPtr srv_;
  rclcpp::Subscription<turtlesim::msg::Pose>::SharedPtr pose_sub_;
  rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr cmd_pub_;
  rclcpp::TimerBase::SharedPtr timer_;
};


int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<PatrolServer>());
  rclcpp::shutdown();
  return 0;
}
