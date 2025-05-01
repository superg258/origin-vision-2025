#include <rclcpp/rclcpp.hpp>
#include <rm_interfaces/msg/gimbal_cmd.hpp>
#include <rm_interfaces/msg/gimbal.hpp>
#include <std_msgs/msg/string.hpp>
#include <mutex>
#include <rclcpp/qos.hpp>

using namespace std::chrono_literals;

class GimbalProcessor : public rclcpp::Node {
public:
  GimbalProcessor() : Node("gimbal_processor") {
    // 订阅选择话题
    rclcpp::QoS sensor_qos = rclcpp::SensorDataQoS();
    rune_sub_ = create_subscription<rm_interfaces::msg::GimbalCmd>(
      "/rune_solver/cmd_gimbal", sensor_qos ,
      [this](const rm_interfaces::msg::GimbalCmd::SharedPtr msg) {
        std::lock_guard<std::mutex> lock(mutex_);
        rune_cmd_ = *msg;
      });

    // 订阅云台状态
    gimbal_status_sub_ = create_subscription<rm_interfaces::msg::Gimbal>(
      "/gimbal_status", 10,
      [this](const rm_interfaces::msg::Gimbal::SharedPtr msg) {
        std::lock_guard<std::mutex> lock(mutex_);
        last_gimbal_status_ = *msg;
      });

    // 订阅原始指令
    cmd_gimbal_sub_ = create_subscription<rm_interfaces::msg::GimbalCmd>(
      "/armor_solver/cmd_gimbal", sensor_qos,
      [this](const rm_interfaces::msg::GimbalCmd::SharedPtr msg) {
        processAndPublish(msg);
      });

    // 创建处理后的发布器
    processed_pub_ = create_publisher<rm_interfaces::msg::GimbalCmd>("process_gimbal", sensor_qos);
  }

private:
void processAndPublish(const rm_interfaces::msg::GimbalCmd::SharedPtr input) {
  
  std::lock_guard<std::mutex> lock(mutex_);
  auto output = std::make_unique<rm_interfaces::msg::GimbalCmd>(*input);
  int vision_mode = last_gimbal_status_.mode;
  if (vision_mode >1) {
     auto output = std::make_unique<rm_interfaces::msg::GimbalCmd>(rune_cmd_);
  }

  // 发布处理后的指令
  processed_pub_->publish(std::move(output));
}

  // ROS 组件
  rclcpp::Subscription<rm_interfaces::msg::GimbalCmd>::SharedPtr rune_sub_;
  rclcpp::Subscription<rm_interfaces::msg::Gimbal>::SharedPtr gimbal_status_sub_;
  rclcpp::Subscription<rm_interfaces::msg::GimbalCmd>::SharedPtr cmd_gimbal_sub_;
  rclcpp::Publisher<rm_interfaces::msg::GimbalCmd>::SharedPtr processed_pub_;

  // 共享数据
  std::mutex mutex_;
  rm_interfaces::msg::Gimbal last_gimbal_status_;
  rm_interfaces::msg::GimbalCmd rune_cmd_;
};

int main(int argc, char** argv) {
  rclcpp::init(argc, argv);
  auto node = std::make_shared<GimbalProcessor>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}