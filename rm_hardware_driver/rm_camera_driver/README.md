# rm_camera_driver

FYT/Origin 视觉赛季工业相机驱动模块，默认适配大恒相机，发布原始图像与相机内参。

## fyt::DahengCameraNode
大恒相机驱动节点。

### 发布话题
- `image_raw` (`sensor_msgs/msg/Image`)：相机采集到的图像。
- `camera_info` (`sensor_msgs/msg/CameraInfo`)：相机内参。

### 参数
- `camera_info_url` (string, default: "package://rm_bringup/config/camera_info.yaml")：标定文件路径。
- `exposure_time` (int, default: 2000)：曝光时间。
- `gain` (double, default: 15.0)：增益。
- `resolution_width` (int, default: 1280)：图像宽。
- `resolution_height` (int, default: 1024)：图像高。
- `recording` (bool, default: false)：是否录制视频。

参数可在 `rm_bringup` 启动文件中覆盖，录像路径与日志保持一致（`~/fyt2024-log/`）。
