// angle_converter_node.cpp
#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "rm_interfaces/msg/target.hpp"
#include "rm_interfaces/msg/gimbal_cmd.hpp"

class AngleConverter : public rclcpp::Node {
public:
  AngleConverter() : Node("angle_converter") {
    // 订阅原始话题
    target_sub_ = create_subscription<rm_interfaces::msg::Target>(
      "/armor_solver/target",
      rclcpp::SensorDataQoS(),
      [this](const rm_interfaces::msg::Target::SharedPtr msg) {
        auto converted = *msg;
        // 转换Target消息中的弧度值
        converted.yaw = rad2deg(converted.yaw);
        converted.v_yaw = rad2deg(converted.v_yaw);
        converted_target_pub_->publish(converted);
      });

    gimbal_sub_ = create_subscription<rm_interfaces::msg::GimbalCmd>(
      "/armor_solver/cmd_gimbal",
      rclcpp::SensorDataQoS(),
      [this](const rm_interfaces::msg::GimbalCmd::SharedPtr msg) {
        // 原始GimbalCmd已经是角度制，直接转发
        converted_gimbal_pub_->publish(*msg); 
      });

    // 创建发布者
    converted_target_pub_ = create_publisher<rm_interfaces::msg::Target>(
      "/converted/target", rclcpp::SensorDataQoS());
    converted_gimbal_pub_ = create_publisher<rm_interfaces::msg::GimbalCmd>(
      "/converted/gimbal_cmd", rclcpp::SensorDataQoS());
  }

private:
  double rad2deg(double radians) {
    return radians * 180.0 / M_PI;
  }

  // 成员变量
  rclcpp::Subscription<rm_interfaces::msg::Target>::SharedPtr target_sub_;
  rclcpp::Subscription<rm_interfaces::msg::GimbalCmd>::SharedPtr gimbal_sub_;
  rclcpp::Publisher<rm_interfaces::msg::Target>::SharedPtr converted_target_pub_;
  rclcpp::Publisher<rm_interfaces::msg::GimbalCmd>::SharedPtr converted_gimbal_pub_;
};

int main(int argc, char** argv) {
  rclcpp::init(argc, argv);
  auto node = std::make_shared<AngleConverter>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}