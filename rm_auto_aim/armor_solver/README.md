# armor_solver

装甲板跟踪与解算节点，负责坐标变换、状态估计、弹道补偿、目标选择与云台控制输出。本赛季重点升级为匀加速度卡尔曼模型，同时保留 FYT24 的接口与调试参数。

## 节点接口

### 发布话题
- `armor_solver/target` (`rm_interfaces/msg/Target`)：滤波后的整车估计状态（位置、速度、角速度、半径）。
- `armor_solver/measurement` (`rm_interfaces/msg/Measurement`)：滤波器输入观测量，便于可视化与录包复现。
- `armor_solver/cmd_gimbal` (`rm_interfaces/msg/GimbalCmd`)：云台控制指令。

### 订阅话题
- `armor_detector/armors` (`rm_interfaces/msg/Armors`)：识别到的装甲板信息。
- TF：`/tf`、`/tf_static`（将装甲板位姿转换到目标坐标系，默认 `odom`）。

## 关键参数
- 调试与坐标：`debug`、`target_frame`。
- 过程噪声：`ekf.sigma2_q_xyz`、`ekf.sigma2_q_yaw`、`ekf.sigma2_q_r`。
- 测量噪声：`r_xyz_factor`、`r_yaw_factor`，可按距离/角速度缩放。
- 跟踪器关联：`tracker.max_match_distance`、`tracker.max_match_yaw_diff`、`tracker.tracking_thres`、`tracker.lost_thres`。
- 预测与延迟：`prediction_delay`、`controller_delay`、`solver.max_tracking_v_yaw`、`solver.max_accel`、`solver.side_angle`。
- 弹道补偿：`solver.compensator_type`、`solver.bullet_speed`、`solver.gravity`、`solver.resistance`、`solver.angle_offset`。

## 工作流程
1. **观测构建**：将 `armor_detector` 输出通过 TF 变换到 `target_frame`，得到 \([p_x,p_y,p_z,\mathrm{yaw},r]\)。
2. **匀加速度 EKF**：
   - 状态 \(x = [p_x,p_y,p_z,v_x,v_y,v_z,\omega,r]^T\)，转移矩阵基于 \(\Delta t\) 构造，默认假设平移加速度恒定、角速度恒定、半径缓变。
   - 预测使用过程噪声 `sigma2_q_*`；更新阶段按 `r_*` 因子调整观测协方差，避免近距或高速时过度信任单帧观测。
3. **数据关联与跳板处理**：按 SORT 思路计算匈牙利匹配，`side_angle` 与 `max_match_yaw_diff` 控制装甲板切换；丢失超过 `lost_thres` 时重置滤波。
4. **延迟/弹道补偿**：
   - `prediction_delay` 处理图像到解算延迟；`controller_delay` 处理解算到下位机延迟。
   - 弹道补偿器基于 `bullet_speed` 估算飞行时间，结合 `gravity`/`resistance` 计算俯仰修正。
5. **瞄准策略与输出**：若 |\(\omega\)| 超过 `max_tracking_v_yaw`，瞄准点改为转盘中心；否则输出装甲板瞄准点的 `GimbalCmd`。

## 调试建议
- 使用录制的 rosbag 重放时，可在 `debug` 模式下查看测量、预测与弹道补偿后的姿态，快速验证噪声与延迟参数。
- 如出现高速抖动，先提高 `r_yaw_factor` 或 `max_tracking_v_yaw`，再适当增大 `sigma2_q_yaw`/`sigma2_q_r`。
- 跳板识别不稳定时调小 `max_match_yaw_diff` 并增大 `side_angle`，必要时开启瞄准转盘中心模式。
