# rm_auto_aim

起源战队 2025 赛季的装甲板识别、跟踪与解算包。延续 FYT24 的接口与功能，同时在匀加速度卡尔曼滤波、延迟补偿和瞄准策略上做了重点增强。

## 组件概览
- **armor_detector**：灯条几何筛选 + CNN 数字分类，输出装甲板三维姿态与类别置信度。
- **armor_solver**：SORT 风格的目标关联 + 匀加速度 EKF，结合弹道/延迟补偿生成 `GimbalCmd`。
- **rm_utils** 复用：PnP 求解、日志/录像、心跳、补偿器均来自工具层，便于与能量机关共用。

## 数据流
`camera` → `armor_detector/armors` → `armor_solver/measurement & target` → `rm_serial_driver/cmd_gimbal`

## 匀加速度卡尔曼要点
- **状态设计**：\([p_x,p_y,p_z,v_x,v_y,v_z,\omega,r]^T\) 同时建模平移和旋转半径；半径维度用于跳板与转盘中心预测。
- **过程/观测噪声**：`sigma2_q_xyz`、`sigma2_q_yaw`、`sigma2_q_r` 控制模型先验，`r_xyz_factor`、`r_yaw_factor` 用于根据距离或角速度调整观测权重。
- **延迟补偿**：`prediction_delay`、`controller_delay` 拆分图像-解算与解算-下位机链路；飞行时间由弹道补偿器计算。
- **瞄准策略**：`max_tracking_v_yaw` 超限时瞄准转盘中心；`side_angle` 和 `max_match_yaw_diff` 控制跳板切换。

更多参数与调试细节见各子目录 README。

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
