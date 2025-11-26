# FYT Logger

基于 fmt 的轻量日志库，提供与 ROS2 日志类似的宏接口：
- 指定日志名称、输出文件与日志级别，支持同时输出到控制台与文件。
- 通过 `FYT_REGISTER_LOGGER(name, path, level)` 初始化。
- 使用 `FYT_INFO/WARN/ERROR` 等宏记录运行状态，已在自瞄与能量机关模块广泛使用。
