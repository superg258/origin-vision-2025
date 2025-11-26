# rm_upstart

看门狗程序及自启动服务，负责监控各节点的心跳并在异常时重启。

## 看门狗
- 每个节点以 1s 频率发布 heartbeat 话题（`rm_utils/heartbeat`）。
- `rm_watch_dog.sh` 通过 `ros2 topic echo` 监听这些话题，如果在 `TIMEOUT`（默认 10s）内没有更新则杀死所有节点并重新启动程序。
- 在脚本中修改 `NAMESPACE`、`NODE_NAMES`、`WORKING_DIR` 以匹配机器人命名空间和安装路径。

## 自启动
- 进入 `rm_upstart` 后运行：

```bash
sudo chmod +x ./register_service.sh
sudo ./register_service.sh
# 创建 /etc/systemd/system/rm.service、重载 daemon 并立即启动
```

- 常用操作：`systemctl status rm` 查看状态，`systemctl stop rm` 停止，`systemctl disable rm` 取消自启动。输出可在 `screen.output` 或 `~/fyt2024-log` 查看。
