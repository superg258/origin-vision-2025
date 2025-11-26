# rm_serial_driver

FYT/Origin 视觉赛季串口通信模块，负责与下位机的姿态、射击模式和控制指令交互，支持仿真串口。

## fyt::SerialDriverNode
串口驱动节点。

### 发布话题
- `serial/receive` (`rm_interfaces/msg/SerialReceiveData`)：下位机发送到上位机的数据。
- `tf` (`geometry_msgs/msg/TransformStamped`)：云台的 TF 变换。

### 订阅话题
- `cmd_gimbal` (`rm_interfaces/msg/GimbalCmd`)：云台控制信息。
- `cmd_chassis` (`rm_interfaces/msg/ChassisCmd`)：底盘控制信息。

### 参数
- `target_frame` (string, default: "odom")：下位机欧拉角的相对坐标系。
- `timestamp_offset` (double, default: 0.0)：TF 数据的时间戳补偿。
- `port_name` (string, default: "/dev/ttyUART")：串口设备文件名。
- `protocol` (string, default: "infantry")：协议类型。
- `enable_data_print` (bool, default: false)：是否打印串口原始数据。

## fyt::VirtualSerial
仿真串口驱动节点，用于无硬件调试。

### 发布话题
- `serial/receive` (`rm_interfaces/msg/SerialReceiveData`)：固定的下位机数据。
- `tf` (`geometry_msgs/msg/TransformStamped`)：固定 TF。

### 参数
- `pitch` (double, default: 0.0)：固定 pitch 角。
- `yaw` (double, default: 0.0)：固定 yaw 角。
- `vision_mode` (int, default: 0)：视觉模式。
