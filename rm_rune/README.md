# rm_rune

FYT/Origin 视觉赛季能量机关识别和预测算法包。保留上一赛季的节点接口，并补充本赛季与自瞄一致的参数/日志风格。

- `rune_detector`：图像预处理 + OpenVINO 推理，输出待击打扇叶的关键点。
- `rune_solver`：卡尔曼滤波、曲线拟合与弹道补偿，输出云台控制指令。
- 支持异步推理、自动大小符判断与可配置的弹道模型，便于不同枪口速度与延迟场景下快速调参。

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
