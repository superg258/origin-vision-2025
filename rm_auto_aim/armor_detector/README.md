# armor_detector

订阅相机图像与相机内参，完成装甲板的检测、角点校准与数字分类，并输出三维位姿（通常是相机坐标系）。流程与 FYT24 赛季一致，补充了本赛季的调试与鲁棒性改进。

## 处理流程
1. **预处理**：颜色/灰度二值化、噪声抑制，保留了传统二值化+阈值的说明，方便在不同光照下快速调整。
2. **灯条提取与配对**：按颜色筛选、长宽比/倾角约束，防止包含关系；使用 PCA 矫正角点以提升 PnP 精度。
3. **数字识别**：使用 LeNet-5 结构的 ONNX 模型，训练时加入椒盐噪声以增强暗光表现，阈值/忽略类别可配置。
4. **PnP 解算**：结合 `rm_utils` 的 PnP 求解器输出相机系下的三维位姿，支持 IPPE/EPnP 等多种方法。

## fyt::ArmorDetectorNode
装甲板识别节点。

### 发布话题
- `armor_detector/armors` (`rm_interfaces/msg/Armors`)：识别到的装甲板信息。
- 调试话题：`armor_detector/debug_lights`、`armor_detector/debug_armors`、`armor_detector/result_img`、`armor_detector/binary_img`、`armor_detector/number_img`。

### 订阅话题
- `image_raw` (`sensor_msgs/msg/Image`)：相机图像。
- `camera_info` (`sensor_msgs/msg/CameraInfo`)：相机参数。

### 服务
- `armor_detector/set_mode` (`rm_interfaces/srv/SetMode`)：切换识别模式。

### 关键参数
- `debug` (`bool`, default: false)：是否开启调试模式。
- `classify_threshold` (`double`, default: 0.8)：数字分类阈值。
- `ignore_class` (`vector<string>`, default: ["negative"])：跳过的类别。
- 二值化与几何阈值：`binary_thres`、`light.min_ratio`、`light.max_ratio`、`light.max_angle`、`light.color_diff_thresh`。
- 装甲板几何约束：`armor.min_light_ratio`、`armor.min_small_center_distance`、`armor.max_small_center_distance`、`armor.min_large_center_distance`、`armor.max_large_center_distance`、`armor.max_angle`。

示例配置可参考 `rm_bringup/config/launch_params.yaml`。

## 角点矫正与 BA 说明
- 仍提供 PCA 角点矫正描述，确保在不同阈值/光照下角点稳定，与 types.hpp 中装甲板模型一致。
- 原 rm_vision 中的 BA 优化推导保持在 docs 中，可用于需要进一步优化装甲板 Yaw 的场景（依赖 G2O）。
