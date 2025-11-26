# rm_robot_description

RoboMaster 视觉自瞄系统所需的 URDF 描述，默认以云台中心为惯性系 `odom`。单位与方向遵循 ROS REP-103。

主要坐标系：
- `odom`：以云台中心为原点的惯性系。
- `yaw_joint`：描述云台 yaw 轴与惯性系的旋转关系。
- `pitch_joint`：描述云台 pitch 轴与惯性系的旋转关系。
- `camera_joint`：描述相机到惯性系的变换关系。
- `camera_optical_joint`：将相机坐标系旋转到光学坐标系（z 前方 → x 前方）。

使用方法：修改 [urdf/rm_gimbal.urdf.xacro](urdf/rm_gimbal.urdf.xacro) 中的 `gimbal_camera_transfrom`，将 xyz 与 rpy 替换为实测相机相对云台的平移与旋转（可由机械图纸或现场测量获得）。
