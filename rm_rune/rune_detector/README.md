# rune_detector

能量机关识别节点，从图像中定位能量机关的 5 个关键点。延续 FYT24 的 OpenVINO 推理管线，并补充与自瞄一致的调试接口。

## fyt::rune::RuneDetectorNode
订阅图像话题，调用 OpenVINO 进行网络推理，定位待击打扇叶与 R 标。

### 发布话题
- `rune_target` (`rm_interfaces/msg/RuneTarget`)：识别到的待击打能量机关关键点。
- `rune_detector/debug` (`sensor_msgs/msg/Image`)：调试图像，绘制识别结果与 R 标二值化 ROI。

### 订阅话题
- `image_raw` (`sensor_msgs/msg/Image`)：工业相机图像。
- （可选）`camera_info` 用于矫正。

### 参数
- `detector.model` (string, default: "yolox_rune.onnx")：训练好的网络权重。
- `detector.device_type` (string, default: CPU)：推理设备，可选 CPU/GPU/AUTO。
- `debug` (bool, default: true)：是否开启调试模式。
- `requests_limit` (int, default: 5)：异步推理队列长度，大于 0 时提高吞吐。
- `detect_r_tag` (bool, default: true)：是否使用传统方法识别 R 标（稳定性更高）。
- 图像预处理阈值、最小/最大面积等几何参数：用于筛选扇叶候选，默认与上一赛季一致。

OpenVINO 推理部分参考 [rm_vision-OpenVINO](https://github.com/Ericsii/rm_vision-OpenVINO)。
