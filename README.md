# Origin Vision 2025

华东理工大学起源战队在 RoboMaster 2025 赛季使用的自瞄与视觉感知程序，继承 FYT2024 的完整功能并在模型、参数和工程化上做了深度升级。
本文档在原有说明的基础上，更细致地解释方法、技术栈与调试要点，尤其强调匀加速度卡尔曼滤波在自瞄管线中的作用。

## 本赛季要点

- **匀加速度卡尔曼模型**
  - 状态向量包含 \[x,y,z,v_x,v_y,v_z,\omega, r\]（位置、速度、角速度、转盘半径），既能处理平移又能处理旋转跳板。
  - 过程噪声与测量噪声分离配置：`sigma2_q_xyz`、`sigma2_q_yaw`、`sigma2_q_r` 控制平移/旋转/半径不确定度，测量噪声通过 `r_xyz_factor` 与 `r_yaw_factor` 单独权衡。
  - 预测、控制延迟拆分；在 `max_tracking_v_yaw` 以上自动切换瞄准点到转盘中心，避免高速抖动。
- **弹道与延迟补偿**：飞行时间、控制环延迟、图像处理延迟按模块化参数独立调整；重力、阻力与零位偏置都保留上一赛季的开关与默认值。
- **完整的模块化感知链路**：装甲板检测/分类 → Kalman 跟踪解算 → 串口/云台控制，能量机关识别与预测复用同一数学/日志工具。
- **稳定运维**：`rm_bringup` 集中配置；`rm_upstart` 提供 systemd 自启动与心跳看门狗；`rm_utils` 内置日志、录像、心跳与数学工具，便于跨平台复用。

## 目录结构

`*` 表示仓库未内置但保留说明的可选模块：

```
.
├── rm_bringup             # 启动及参数文件
├── rm_robot_description   # 机器人 URDF，坐标系定义
├── rm_interfaces          # 自定义 msg/srv
├── rm_hardware_driver
│   ├── livox_ros_driver2  # *Livox 激光雷达驱动
│   ├── rm_camera_driver   # 工业相机驱动
│   └── rm_serial_driver   # 串口驱动 / 仿真串口
├── rm_auto_aim            # 自瞄算法（装甲板检测、跟踪、解算）
├── rm_rune                # 能量机关识别与预测
├── rm_localization        # *定位算法
├── rm_perception          # *其它感知算法
├── rm_navigation          # *导航算法
├── rm_decision            # *自主决策算法
├── rm_utils               # 工具包（数学、日志、心跳等）
└── rm_upstart             # 自启动与看门狗脚本
```

## 总体架构与数据流

1. **传感输入**：工业相机经 `rm_camera_driver` 输出图像；IMU/陀螺数据通过串口或预留接口同步到 TF 树。
2. **装甲板检测**（`rm_auto_aim/armor_detector`）：灯条几何筛选 + CNN 数字分类，输出装甲板 3D 位姿与置信度。
3. **状态估计与解算**（`rm_auto_aim/armor_solver`）：
   - 使用匀加速度 Kalman 预测目标轨迹，对多装甲板按 SORT 思路做数据关联。
   - 结合延迟、弹道、瞄准策略输出 `GimbalCmd`，并发布滤波后的 `Target` 状态用于上层决策。
4. **能量机关**（`rm_rune`）：识别大符/小符，使用 Ceres 拟合旋转轨迹，接口与自瞄保持一致方便切换。
5. **硬件输出**：`rm_serial_driver` 将 `GimbalCmd` 写入下位机，同时回传裁判系统/底盘状态。
6. **运维工具**：`rm_utils` 提供日志、录像、心跳；`rm_upstart` 负责 systemd 管理、挂死检测与重启。

下图式化概述：

```
Camera -> armor_detector -> armor_solver -> rm_serial_driver -> Gimbal / Chassis
                            |             -> rm_utils logging & heartbeat
                            -> rm_rune (parallel when启用能量机关)
```

## 核心算法与技术栈

### 装甲板检测
- **几何筛选 + PnP**：灯条轮廓过滤、匹配装甲板候选，然后用相机内外参求解 6DoF 位姿。
- **分类模型**：默认使用轻量级数字分类网络，可在 `rm_auto_aim/armor_detector/model/` 替换；推理框架与 FYT24 保持一致（OpenVINO / ONNXRuntime）。
- **坐标与时间同步**：依赖 TF 提供的云台/底盘姿态，实现装甲板坐标到惯性系（默认 `odom`）的转换。

### 匀加速度卡尔曼滤波
- **状态/观测建模**：
  - 状态 \(x = [p_x,p_y,p_z,v_x,v_y,v_z,\omega,r]^T\)，过程模型假设平移加速度恒定、角速度恒定，半径缓变。
  - 观测 \(z = [p_x,p_y,p_z,\mathrm{yaw},r]^T\) 由 PnP 与数字分类得到的 yaw 角和装甲半径构成。
- **转移与观测矩阵**：
  - 转移矩阵在 EKF 中按离散时间步长 \(\Delta t\) 构造，位置依赖速度与角速度；半径保持上一状态。
  - 观测矩阵直接选取对应状态维度，便于在不同摄像头帧率下替换或简化。
- **噪声与鲁棒性**：
  - 过程噪声通过 `sigma2_q_xyz`、`sigma2_q_yaw`、`sigma2_q_r` 配置；
  - 测量噪声因子 `r_xyz_factor`、`r_yaw_factor` 支持按距离或角速度动态放大；
  - 关联失败或 `lost_thres` 超限时重置滤波，防止旧状态污染。
- **延迟与瞄准策略**：
  - `prediction_delay`、`controller_delay` 分别处理图像到解算、解算到下位机的延迟；
  - 当 |\(\omega\)| 超过 `max_tracking_v_yaw` 时自动瞄准转盘中心，跳板间切换由 `side_angle`、`max_match_yaw_diff` 控制。

### 弹道补偿与外参
- **补偿模型**：支持重力与空气阻力两种模式；`bullet_speed`、`gravity`、`resistance`、`angle_offset` 可在 `launch_params.yaml` 中快速联调。
- **外参与 TF**：
  - 相机-云台外参放在 `rm_robot_description` 与 `rm_bringup/config/` 下，可通过标定结果直接替换。
  - 运行时依赖 `/tf` 与 `/tf_static`，如使用仿真串口可在 `rm_serial_driver` 中启用虚拟 IMU。

### 工程化工具
- **日志/录像**：`rm_utils/logger` 提供 fmt/spdlog 风格接口，日志与录像默认写入 `~/fyt2024-log/`，命名与 FYT24 保持一致。
- **心跳与看门狗**：`HeartBeatPublisher` 周期发布心跳；`rm_upstart/rm_watch_dog.sh` 监听心跳，超时（默认 10s）自动重启。
- **参数统一管理**：`rm_bringup/config/launch_params.yaml` 汇总自瞄、能量机关、硬件驱动参数，便于单点修改与版本对齐。

## 环境依赖

如不需要某些功能，可删除对应功能包；其余依赖可用 `rosdep` 自动安装。

### 基础
- Ubuntu 22.04
- ROS 2 Humble
- 大恒相机 SDK/驱动

### 自瞄
- fmt
- Sophus（G2O 依赖）
- G2O（用于装甲板 yaw 优化）
- 其他：`libeigen3-dev`、`libspdlog-dev`、`libsuitesparse-dev`

### 能量机关
- OpenVINO（识别网络推理）
- Ceres（旋转曲线拟合）

### 导航与扩展
- Livox SDK2（导航可选）
- Navigation2：`sudo apt install ros-humble-navigation2 ros-humble-nav2-bringup`
- PCL：`sudo apt install libpcl-dev`

缺失依赖可执行：

```bash
rosdep install --from-paths src --ignore-src -r -y
```

## 编译与运行

1. 配置启动参数：编辑 `rm_bringup/config/launch_params.yaml`，选择相机/串口、模式（自瞄/能量机关）、补偿参数与 TF 目标坐标系。
2. 编译：

```bash
colcon build --symlink-install --parallel-workers 4  # 仓库较大，可限制并行线程
source install/setup.bash
```

3. 启动：

```bash
ros2 launch rm_bringup bringup.launch.py
```

常用运行提示：
- 录制与日志默认写入 `~/fyt2024-log/`；`debug` 开关可输出中间可视化帧。
- 如仅调试装甲板检测，可单独运行 `armor_detector`，或在 `launch_params.yaml` 中关闭串口/能量机关。
- 若使用仿真串口或 bag，可在 `rm_serial_driver` 中切换端口并关闭硬件写入。

## 参数调优速查（卡尔曼相关）

- `armor_solver/params/*.yaml` 或 `rm_bringup/config/launch_params.yaml`：
  - **滤波鲁棒性**：`tracker.max_match_distance`、`tracker.max_match_yaw_diff`、`tracker.tracking_thres`、`tracker.lost_thres`。
  - **噪声与预测**：`ekf.sigma2_q_xyz`、`ekf.sigma2_q_yaw`、`ekf.sigma2_q_r`、`r_xyz_factor`、`r_yaw_factor`、`prediction_delay`、`controller_delay`。
  - **瞄准策略**：`max_tracking_v_yaw`、`max_accel`、`side_angle`、`target_frame`。
- 建议先在录制 rosbag 上调 `sigma2` 与延迟参数，再上线实车联调弹道补偿。

## 自启动与看门狗

- `rm_utils` 中的 `HeartBeatPublisher` 为各节点定时发布心跳。
- `rm_upstart/rm_watch_dog.sh` 监听心跳，若 `TIMEOUT`（默认 10s）内无更新则杀死并重启所有节点，防止进程卡死。
- 注册 systemd 服务：

```bash
cd rm_upstart
sudo chmod +x ./register_service.sh
sudo ./register_service.sh
# 创建 /etc/systemd/system/rm.service 并启动
```

常用操作：
- 查看状态：`systemctl status rm`
- 查看输出：`screen.output` 或 `~/fyt2024-log` 下日志
- 停止：`systemctl stop rm`
- 取消自启动：`systemctl disable rm`

如更换机器人，请同步修改 `rm_watch_dog.sh` 中的 `NAMESPACE`、`NODE_NAMES`、`WORKING_DIR`。

## 维护者及开源许可证

Maintainer: ECUST Origin Vision Group

```
Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

    http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.
```

## 致谢

感谢本赛季视觉组的所有成员，也感谢社区开源项目（rm_vision、rmoss、TUP、SJTU 等）的启发与贡献。
