# 门槛考核：实物目标板识别与相机系位姿解算

本目录是培训仓库中为门槛考核新建的 ROS 2 包 `target_board_pose`，实现：

- 实时识别给定黑白方块目标板；
- 用 PnP（OpenCV IPPE）解算目标板相对相机光学系的位置与姿态；
- 发布 `geometry_msgs/PoseStamped` 和带检测框/重投影坐标轴的调试图；
- 提供离线单帧工具与合成数据验证脚本。

![检测与重投影坐标轴示例](docs/demo_debug_crop.jpg)

> 上图为用本机 `camera.yml` 和给定目标板图片生成的合成立体场景（1.1 m、偏转），
> 绿色为外黑框、黄色为内白框、红/绿/蓝为物体系 X/Y/Z 轴。

## 1. 目标板几何与实物尺寸

给定图片：`target_board/target.png`（2362 × 2362，300 dpi，按 300 dpi 打印为
200 × 200 mm 整页）。按像素边界实测：

| 图案 | 像素边长/直径 | 按 300 dpi 的实物尺寸 |
|:---:|:---:|:---:|
| 整张图片（含白边） | 2362 | 200.0 mm |
| 外黑框 | 1772 | 150.0 mm |
| 内白框 | 1346 | 114.0 mm |
| 中心黑圆 | 568 | 48.1 mm |

按图片设计值，外黑框 `0.150 m`、内白框 `0.114 m`。本次打印后实测外黑框约 154 mm、内白框约 118 mm，所以 `config/target_pose.yaml` 当前使用 `0.154/0.118`；如果重新按 100% 打印，改回 `0.150/0.114`。目标板被裁剪成外黑框大小、
放在深色背景上时外框会与背景粘连，此时检测器自动退化为只用内白框，仍能输出正确尺度。

## 2. 实现说明

### 2.1 检测

检测在 `src/board_detector.cpp` 中完成，不依赖 ROS 2：

1. 灰度化后以 Otsu 阈值分割黑色区域；若只找到内白框或没有找到外框，再用
   固定阈值和自适应阈值兜底。
2. `findContours` 找四边形轮廓，做面积、凸性、边长比筛选。
3. 把候选四边形透视变换到 200×200 规范图像，用四个区域验证图案：
   - 中心 `r ≤ 0.20`：黑圆，要求暗；
   - `r = 0.22~0.28`：仍在黑圆内，要求暗。这一条专门排除用背景大方块
     冒充目标板（此时黑圆相对候选框会太小）；
   - `r = 0.38~0.52`：白色区域，要求亮；
   - `r = 0.82~0.94` 的四条轴向带：外黑框应为黑、内白框应为白。
4. 同时保留外黑框与内白框候选；`cornerSubPix` 做亚像素角点精化。
   外框与内框都检测到且同心关系一致时，用 8 个角点一起解 PnP。

### 2.2 PnP 与坐标系

- 物体系：原点在目标板中心，x 向右、y 向下、z 垂直板面向里（右手系）。
  正对相机时 `rvec ≈ 0`，z 轴与相机光轴近似同向。
- 使用 `cv::solvePnPGeneric(..., SOLVEPNP_IPPE)` 求平面目标候选解，
  再用 `solvePnPRefineLM` 精化；用“板面法线指向相机到目标的方向”排除镜像解。
- 输出 `PoseStamped`：位置是板中心在相机光学系下的 `(X,Y,Z)`（米），
  姿态是物体系到相机系的旋转四元数，`frame_id` 默认沿用图像头
  （相机节点为 `camera_optical_frame`）。
- 目标板本身是 4 重旋转对称图形，单帧无法区分绕法线 90° 整数倍的旋转。
  检测器固定以“图像左上角”作为第 0 角点，使画面内不出现 90° 跳变。
- 节点用上一帧姿态在两个 IPPE 候选解中保持分支连续，并做轻量时间平滑
  （位置/四元数 Slerp）。丢帧超过 `smoothing_reset_sec` 后自动重置。

## 3. 构建

```bash
cd ~/armor_ws
source /opt/ros/jazzy/setup.bash
colcon build --symlink-install --packages-select target_board_pose
source install/setup.bash
```

本包只依赖 ROS 2 Jazzy 自带的 `rclcpp`、`sensor_msgs`、`geometry_msgs`、
`cv_bridge` 和系统 OpenCV，不需要重新编译仓库里的其他包。

## 4. 运行

### 4.1 相机

沿用第三讲的相机节点（独立相机工作空间）：

```bash
cd ~/ros2_cam_ws && source install/setup.bash
ros2 run camera_publisher camera_node --ros-args --params-file ~/cam.yaml
```

`camera_publisher` 默认发布 `camera/image_raw`，QoS 为 best_effort。
本节点使用 `SensorDataQoS` 订阅，可与之匹配。

### 4.2 目标板位姿节点

```bash
cd ~/armor_ws && source install/setup.bash
# 当前海康实机图像 1280x1024、标定文件为 1024x1280 时，image_rotate=1（默认）
ros2 launch target_board_pose target_pose.launch.py \
  camera_yml:=~/armor_ws/config/camera.yml \
  image_rotate:=1
```

也可以直接运行节点并使用参数文件：

```bash
ros2 run target_board_pose target_pose_node \
  --ros-args --params-file ~/armor_ws/src/target_board_pose/config/target_pose.yaml
```

已旋转成 1024×1280 的离线图像/视频流请令 `image_rotate:=0`。

**使用迈德威视**：仓库已生成单独标定 `config/camera_mindvision.yml`（1280×1024，
20 张 9×6 棋盘格，RMS 0.386 px，`image_rotate=0`）。相机节点需显式指定：

```bash
cd ~/ros2_cam_ws
source /opt/ros/jazzy/setup.bash
source install/setup.bash
ros2 run camera_publisher camera_node --ros-args \
  -r __node:=camera_mindvision \
  -p camera_type:=mindvision \
  -p topic:=/camera/mindvision/image_raw \
  -p frame_id:=camera_optical_frame
```

目标板位姿节点：

```bash
cd ~/armor_ws
source install/setup.bash
ros2 launch target_board_pose target_pose.launch.py \
  camera_yml:=~/armor_ws/config/camera_mindvision.yml \
  image_topic:=/camera/mindvision/image_raw \
  image_rotate:=0
```

海康和迈德威视的 `camera.yml`/`camera_mindvision.yml` 不能混用。

### 4.2.1 一键启动（推荐现场用）

在仓库根目录已经放了 `run_target_pose.sh`，会自动设置相机节点、标定文件、图像话题和 `image_rotate`：

```bash
# 海康：脚本会用 lsusb 自动识别 MV-CA013-21UC / MV-CS016-10UC 并选对应标定
bash ~/armor_ws/run_target_pose.sh hikvision

# 迈德威视
bash ~/armor_ws/run_target_pose.sh mindvision
```

按 `Ctrl-C` 会同时结束相机节点。

当前两份海康标定：

| 相机型号 | 标定文件 | 分辨率（正立） |
|:---|:---|:---:|
| MV-CA013-21UC | `config/camera.yml` | 1024×1280 |
| MV-CS016-10UC | `config/camera_hikvision_mvcs016.yml` | 1080×1440 |

只接一台海康；两台同时接时脚本会直接提示退出。

### 4.3 查看结果

```bash
ros2 topic echo /target_board/pose
ros2 topic hz /target_board/pose
ros2 run rqt_image_view rqt_image_view /target_board/debug_image
```

话题：

| 话题 | 类型 | 说明 |
|:---|:---|:---|
| `target_board/pose` | `geometry_msgs/PoseStamped` | 仅检测与 PnP 成功时发布，相机光学系 |
| `target_board/debug_image` | `sensor_msgs/Image` | 检测框、角点、重投影 X/Y/Z 轴和距离/RMS |
| `camera/image_raw` | `sensor_msgs/Image` | 输入图像 |

`debug_image` 上：绿色外框、黄色内框、红 X / 绿 Y / 蓝 Z 轴；
左上角显示距离、深度、重投影 RMS 和使用到的模型。

## 5. 参数

参数文件：`config/target_pose.yaml`。常用项：

| 参数 | 默认 | 说明 |
|:---|:---:|:---|
| `camera_yml` | `~/armor_ws/config/camera.yml` | 标定文件 |
| `image_rotate` | `1` | 0/1/2/3，分别是不转/顺 90°/180°/逆 90° |
| `outer_size_m` | `0.154` | 当前打印实物外黑框边长，米；设计值为 0.150 |
| `inner_size_m` | `0.118` | 当前打印实物内白框边长，米；设计值为 0.114 |
| `use_inner_square` | `true` | 内外框同时用于 PnP |
| `max_reproj_rms_px` | `3.0` | 重投影 RMS 门限，0 表示不过滤 |
| `min_area_fraction` | `0.0005` | 最小轮廓面积占整幅比例 |
| `min_contrast` | `45.0` | 白环减黑圆中心的最小灰度差 |
| `min_white_level` / `max_center_level` | `90 / 130` | 亮度门限 |
| `smoothing_alpha_position` / `_rotation` | `0.6 / 0.4` | 时间平滑系数，越大越跟手 |
| `smoothing_reset_sec` | `0.5` | 丢帧多久后重置平滑 |
| `publish_debug_image` | `true` | 是否发布调试图 |

远距离（2.5 m 附近）目标板在 1024×1280 图像中外框约 60 px，若现场曝光差、
图案偏小，可先把 `min_area_fraction` 调低到 `0.0002` 再重试。

## 6. 离线单帧工具

```bash
ros2 run target_board_pose offline_target_pose \
  /path/to/frame.png \
  --camera ~/armor_ws/config/camera.yml \
  --rotate 0 \
  --debug /tmp/target_debug.png
```

输出 `found`、`model`、`rvec`、`tvec`、`distance_m`、`reproj_rms_px` 等字段。
`--rotate 1` 用于 1280×1024 的原始相机图像。`--no-inner` 可关闭内框参与 PnP。

## 7. 验证

### 7.1 合成数据验证

合成脚本用给定的 `target.png`、真实 `camera.yml` 的 K/D、带镜头畸变的渲染生成
已知位姿图像，再调用离线工具。覆盖：

- 距离 0.8 / 1.5 / 2.5 m；
- yaw、pitch 各 -30° / 0° / +30°；
- 背景 white / gray / dark / noise / checker；
- 共 135 组（5 背景 × 3 距离 × 9 姿态）。

运行：

```bash
cd ~/armor_ws
source install/setup.bash
python3 src/target_board_pose/test/synthetic_validate.py \
  --target target_board/target.png \
  --camera config/camera.yml \
  --exe install/target_board_pose/lib/target_board_pose/offline_target_pose
```

旧海康 MV-CS016-10UC（1080×1440，fx≈1845）标定下的历史结果：

| 指标 | 结果 |
|:---|:---:|
| 有效解 / 总组数 | 135 / 135 |
| 距离相对误差 平均 / 最大 | 0.142% / 0.354% |
| 位置欧氏误差 平均 / 最大 | 2.6 mm / 8.8 mm |
| 法线角误差 平均 / 最大 | 0.41° / 6.05° |
| 坐标轴误差（模 90°）平均 / 最大 | 0.42° / 6.05° |
| 重投影 RMS 平均 / 最大 | 0.23 px / 0.33 px |

另加 `--blur 7`（7×7 高斯模糊）重跑同一 135 组：全部有效，距离最大相对误差
0.692%、位置最大误差 17.3 mm、法线最大误差 5.56°。

**当前双相机补跑（2026-12-26，3 种背景）：**

| 相机 | 距离覆盖 | 有效 / 总数 | 距离最大相对误差 | 法线最大误差 |
|:---|:---:|:---:|:---:|:---:|
| 海康 MV-CA013（1024×1280，当前 camera.yml） | 0.8 / 1.5 m | 54 / 54 | 0.72% | 1.33° |
| 海康 MV-CA013 | 2.5 m | 27 / 27 | 1.27% | 3.49° |
| 迈德威视（1280×1024，camera_mindvision.yml） | 2.5 m | 27 / 27 | 0.33% | 2.83° |

新海康三距离合计 81/81 有效。

再把 roll 也扩展到 -30° / 0° / +30°（`--rolls=-30,0,30`，共 405 组）：
全部有效，距离最大相对误差 0.590%、位置最大误差 14.7 mm、法线最大误差 6.05°。

> 法线最大误差出现在近距离正对（yaw=pitch=0）附近。平面目标在正对时存在
> 固有的二义性，两个 IPPE 解只有很小的倾角差；实时节点会用上一帧分支保持
> 连续，静态视频中表现为稳定的一支，不会逐帧跳动。

### 7.2 实机验收建议

按考核条件摆位，卷尺量目标板中心到相机光心的距离，并分别测试：

1. 距离 0.8 m / 1.5 m / 2.5 m；
2. yaw、pitch 各 0° / ±30°；
3. 记录 `distance_m` 与卷尺值的相对误差，观察 `debug_image` 上 X/Y 轴是否
   始终贴着板面边缘、Z 轴是否垂直板面；
4. 同时用 `ros2 topic hz /target_board/pose` 和串口/视频观察是否持续输出、
   有无明显跳变。

节点日志每秒打印一次距离、深度、`tvec`、重投影 RMS 和单帧处理耗时。
本机合成数据下，关闭/开启调试图的单帧处理耗时约 5~8 ms / 11~19 ms。

## 8. 代码结构

```text
src/target_board_pose/
├── CMakeLists.txt
├── package.xml
├── README.md
├── config/target_pose.yaml
├── launch/target_pose.launch.py
├── include/target_board_pose/
│   ├── board_detector.hpp
│   ├── camera_model.hpp
│   ├── pose_estimator.hpp
│   └── visualization.hpp
├── src/
│   ├── board_detector.cpp
│   ├── camera_model.cpp
│   ├── pose_estimator.cpp
│   ├── visualization.cpp
│   ├── target_pose_node.cpp
│   └── offline_pose.cpp
├── test/synthetic_validate.py
└── docs/demo_debug_crop.jpg
```

## 9. 已知限制

- 目标板图案本身是旋转对称的，绕法线 90° 整数倍的绝对朝向不可恢复；
  对“板面法线方向 + 板面内坐标轴贴着板边”的验收目标没有影响。
- 正对时平面 PnP 存在小角度二义性，单帧法线可能偏几度；实时节点通过
  时间分支保持缓解。
- 检测假设目标板完整进入画面且四边可见；如果外框被画面裁掉，会退化为
  内白框检测（需要内白框完整）。
- 现场若换相机/换镜头，必须先重新标定并更新 `config/camera.yml`，
  不要沿用当前文件的 K/D。
