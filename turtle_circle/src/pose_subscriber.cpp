#include <rclcpp/rclcpp.hpp>
#include <turtlesim/msg/pose.hpp>
#include <cmath>
class PoseSubscriber : public rclcpp::Node
{
public:
PoseSubscriber() : Node("pose_subscriber")
 {
subscription_ = this->create_subscription<turtlesim::msg::Pose>(
"/turtle1/pose",10,
std::bind(&PoseSubscriber::pose_callback, this,std::placeholders::_1));
RCLCPP_INFO(this->get_logger(),"位姿订阅节点已启动");
 }
private:
void pose_callback(const turtlesim::msg::Pose::SharedPtr msg)
{

const double CX = 5.544444561004639;   
const double CY = 7.544444561004639;   
const double R  = 2.0;                 

    double d   = std::sqrt((msg->x - CX)*(msg->x - CX) + (msg->y - CY)*(msg->y - CY));
double err = d - R;

if (err > 0.3) { RCLCPP_WARN(this->get_logger(),
                "【偏外】x=%.2f y=%.2f 距圆心=%.2f 偏差=+%.2f -> 需内收(减小角速度或增大线速度)",
                msg->x, msg->y, d, err);
    
} 
else if (err < -0.3) {      RCLCPP_WARN(this->get_logger(),
                "【偏内】x=%.2f y=%.2f 距圆心=%.2f 偏差=%.2f -> 需外扩(增大角速度或减小线速度)",
                msg->x, msg->y, d, err);
    
} 
else {
      RCLCPP_INFO(this->get_logger(),
                "【正常】x=%.2f y=%.2f theta=%.2f 距圆心=%.2f 偏差=%.2f",
                msg->x, msg->y, msg->theta, d, err);
}
}
rclcpp::Subscription<turtlesim::msg::Pose>::SharedPtr subscription_;
};

int main(int argc, char ** argv)
{
rclcpp::init(argc,argv);
auto node = std::make_shared<PoseSubscriber>();
rclcpp::spin(node);
rclcpp::shutdown();
return 0;

}