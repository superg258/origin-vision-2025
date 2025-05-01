// Created by Chengfu Zou
// Copyright (C) FYT Vision Group. All rights reserved.

// std
#include <chrono>
#include <condition_variable>
#include <future>
#include <memory>
#include <opencv2/calib3d.hpp>
#include <rclcpp/executors.hpp>
#include <thread>
// ros2
#include <tf2_ros/transform_broadcaster.h>

#include <geometry_msgs/msg/transform_stamped.hpp>
#include <rclcpp/logging.hpp>
#include <rclcpp/node_options.hpp>
#include <rclcpp/rclcpp.hpp>
#include <tf2_geometry_msgs/tf2_geometry_msgs.hpp>
// project
#include "rm_interfaces/msg/serial_receive_data.hpp"
#include "rm_interfaces/msg/gimbal.hpp"  // 新增消息头文件
#include "rm_interfaces/srv/set_mode.hpp"
#include "rm_utils/logger/log.hpp"
#include "rm_utils/math/utils.hpp"
#include "rm_utils/heartbeat.hpp"

namespace fyt::serial_driver {
class VirtualSerialNode : public rclcpp::Node {
  struct SetModeClient {
    SetModeClient(rclcpp::Client<rm_interfaces::srv::SetMode>::SharedPtr p) : ptr(p) {}
    std::atomic<bool> on_waiting = false;
    std::atomic<int> mode = 0;
    rclcpp::Client<rm_interfaces::srv::SetMode>::SharedPtr ptr;
  };

public:
  explicit VirtualSerialNode(const rclcpp::NodeOptions &options) : Node("serial_driver", options) {
    FYT_REGISTER_LOGGER("serial_driver", "~/fyt2024-log", INFO);
    FYT_INFO("serial_driver", "Starting VirtualSerialNode!");

    serial_receive_data_pub_ =
      this->create_publisher<rm_interfaces::msg::SerialReceiveData>("serial/receive", 10);

    has_rune_ = this->declare_parameter("has_rune", true);

    // Heartbeat
    heartbeat_ = HeartBeatPublisher::create(this);

    // 创建服务客户端
    auto autoaim_set_mode_client_1 =
      this->create_client<rm_interfaces::srv::SetMode>("armor_detector/set_mode");
    set_mode_clients_.emplace(autoaim_set_mode_client_1->get_service_name(),
                              autoaim_set_mode_client_1);
    auto autoaim_set_mode_client_2 =
      this->create_client<rm_interfaces::srv::SetMode>("armor_solver/set_mode");
    set_mode_clients_.emplace(autoaim_set_mode_client_2->get_service_name(),
                              autoaim_set_mode_client_2);
    if (has_rune_) {
      auto client1 = this->create_client<rm_interfaces::srv::SetMode>("rune_detector/set_mode");
      set_mode_clients_.emplace(client1->get_service_name(), client1);
      auto client2 = this->create_client<rm_interfaces::srv::SetMode>("rune_solver/set_mode");
      set_mode_clients_.emplace(client2->get_service_name(), client2);
    }

    // 新增gimbal_status订阅
    gimbal_status_sub_ = this->create_subscription<rm_interfaces::msg::Gimbal>(
      "/gimbal_status", 10,
      [this](const rm_interfaces::msg::Gimbal::SharedPtr msg) {
        int mode = msg->mode;
        serial_receive_data_msg_.mode = mode;  // 更新消息中的模式字段

        for (auto &[service_name, client] : set_mode_clients_) {
          if (client.mode.load() != mode && !client.on_waiting.load()) {
            setMode(client, mode);
          }
        }
      });

    // 保留定时器仅用于数据发布
    timer_ = this->create_wall_timer(std::chrono::milliseconds(1), [this]() {
      serial_receive_data_msg_.header.stamp = this->now();
      serial_receive_data_pub_->publish(serial_receive_data_msg_);
    });
  }

  void setMode(SetModeClient &client, const uint8_t mode) {
    using namespace std::chrono_literals;

    std::string service_name = client.ptr->get_service_name();
    while (!client.ptr->wait_for_service(1s)) {
      if (!rclcpp::ok()) {
        FYT_ERROR(
          "serial_driver", "Interrupted while waiting for the service {}. Exiting.", service_name);
        return;
      }
      FYT_INFO("serial_driver", "service {} not available, waiting again...", service_name);
    }
    if (!client.ptr->service_is_ready()) {
      FYT_WARN("serial_driver", "Service: {} is not available!", service_name);
      return;
    }
    auto req = std::make_shared<rm_interfaces::srv::SetMode::Request>();
    req->mode = mode;
    client.on_waiting.store(true);
    auto result = client.ptr->async_send_request(
      req, [mode, &client](rclcpp::Client<rm_interfaces::srv::SetMode>::SharedFuture result) {
        client.on_waiting.store(false);
        if (result.get()->success) {
          client.mode.store(mode);
        }
      });
  }

private:
  // 成员变量
  HeartBeatPublisher::SharedPtr heartbeat_;
  rclcpp::Publisher<rm_interfaces::msg::SerialReceiveData>::SharedPtr serial_receive_data_pub_;
  rclcpp::Subscription<rm_interfaces::msg::Gimbal>::SharedPtr gimbal_status_sub_;  // 新增订阅器
  rclcpp::TimerBase::SharedPtr timer_;
  rm_interfaces::msg::SerialReceiveData serial_receive_data_msg_;
  geometry_msgs::msg::TransformStamped transform_stamped_;

  bool has_rune_;
  std::unordered_map<std::string, SetModeClient> set_mode_clients_;
};
}  // namespace fyt::serial_driver

#include "rclcpp_components/register_node_macro.hpp"
RCLCPP_COMPONENTS_REGISTER_NODE(fyt::serial_driver::VirtualSerialNode)