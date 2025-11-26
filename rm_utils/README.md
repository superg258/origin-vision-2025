# rm_utils

通用工具库，供自瞄与能量机关模块复用。保持 FYT24 的功能列表与示例，同时记录本赛季的改动。

## 1. 能力
- **ExtendedKalmanFilter**：支持自定义状态/观测维度。本赛季新增匀加速度模型示例，可直接用于装甲板/能量机关跟踪。
- **PnPSolver**：封装多种 OpenCV PnP 求解方法（IPPE/EPnP 等），用于装甲板与符的位姿求解。
- **TrajectoryCompensator**：理想/阻力模型，支持迭代补偿与时间估计，供 `armor_solver`、`rune_solver` 共享。
- **Logger**：基于 fmt 的轻量日志，统一输出到文件与控制台。
- **URLResolver**：解析 `package://` 与 `file://` 路径，加载模型/配置文件。
- **HeartBeatPublisher**：周期性心跳发布，供看门狗监测。

## 2. 使用示例
### 2.0 扩展卡尔曼滤波
参考 `rm_auto_aim/armor_solver/src/armor_solver_node.cpp`。

### 2.1 PnP 解算
```cpp
#include "rm_utils/math/pnp_solver.hpp"
// 创建 PnP 解算器
auto pnp_solver = PnPSolver(camera_matrix, distortion_coefficients);
// 设置物体坐标系
std::vector<cv::Point3f> object_points = {
    { -1.0f, 1.0f, 0.0f }, { 1.0f, 1.0f, 0.0f },
    {  1.0f,-1.0f, 0.0f }, { -1.0f,-1.0f, 0.0f }
};
pnp_solver.setObjectPoints(object_points, "object_frame");
// 求解位姿
auto [rvec, tvec] = pnp_solver.solvePnP(image_points, "object_frame");
```

### 2.2 弹道补偿
```cpp
#include "rm_utils/math/trajectory_compensator.hpp"
auto compensator = CompensatorFactory::createCompensator("ideal");
double pitch = 0;
Eigen::Vector3d p = {1.0, 0, 0};
double temp_pitch = pitch;
if (compensator->compensate(p, temp_pitch)) {
    pitch = temp_pitch;
}
```

### 2.3 Eigen 和 cv::Mat 转换
```cpp
#include "rm_utils/math/utils.hpp"
cv::Mat mat = cv::Mat::eye(3, 3, CV_32FC1);
Eigen::Matrix3f eigen_mat = utils::cvToEigen(mat);
cv::Mat mat2 = utils::eigenToCv(eigen_mat);
```

### 2.4 FYT 日志库
```cpp
#include "rm_utils/logger/log.hpp"
// 初始化：日志名、路径、级别
FYT_REGISTER_LOGGER("test_logger", "/tmp/test_logger.log", INFO);
// 使用
FYT_INFO("test_logger", "This is a test log");
int a = 1;
FYT_WARN("test_logger", "a = {}", a);
```

### 2.5 URL Resolver
```cpp
#include "rm_utils/url_resolver.hpp"
namespace fs = std::filesystem;
fs::path model_path = utils::URLResolver::getResolvedPath(
    "package://armor_detector/model/lenet.onnx");
```

### 2.6 HeartBeatPublisher
```cpp
#include "rm_utils/heartbeat.hpp"
class TestNode : public rclcpp::Node {
public:
  TestNode(const rclcpp::NodeOptions& options) : Node("test", options) {
    heartbeat_ = HeartBeatPublisher::create(this);
  }
private:
  HeartBeatPublisher::SharedPtr heartbeat_;
};
```
