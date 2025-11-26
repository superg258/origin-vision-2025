# rune_solver

能量机关预测与解算节点。保留 FYT24 的卡尔曼滤波、曲线拟合与弹道补偿流程，补充本赛季的延迟补偿与自动大小符判定说明。

## fyt::rune::RuneSolverNode
1. 计算能量机关三维坐标。
2. 对坐标进行卡尔曼滤波消除抖动。
3. 拟合角度变化曲线，预测 \(\Delta t\) 后的坐标（\(\Delta t = t_{bullet} + t_{comm} + predict\_time\)）。
4. 解算云台角度并发送给下位机。

### 发布话题
- `cmd_gimbal` (`rm_interfaces/msg/GimbalCmd`)：最终发送到下位机的角度信息与开火指令。
- `predict_target` (`geometry_msgs/msg/PointStamped`)：预测的靶心坐标。
- `observed_angle` (`rm_interfaces/msg/DebugRuneAngle`)：当前识别角度。
- `predict_angle` (`rm_interfaces/msg/DebugRuneAngle`)：预测角度。
- `markers` (`visualization_markers/msg/MarkerArray`)：用于 RViz 调试的坐标可视化。

### 订阅话题
- `rune_target` (`rm_interfaces/msg/RuneTarget`)：识别到的待击打关键点。

### 参数
- `debug` (bool, default: true)：是否开启调试模式。
- `predict_time` (double, default: 0.0)：额外预测时间补偿。
- `compensator_type` (string, default: resistance)：弹道补偿模型（理想/阻力）。
- `auto_type_determined` (bool, default: true)：自动判断大符或小符，false 时由串口模式决定。
- `ekf.q` / `ekf.r` (double[])：卡尔曼滤波状态转移/观测噪声。
- 旋转周期、提前量、滤波窗口与开火阈值：用于匹配实际轮盘速度，可在 `rm_bringup` 参数文件中调整。

该节点与 `armor_solver` 共享日志与数学工具，补偿器/模型与自瞄保持一致，便于统一维护。
