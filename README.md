# <center>实时装甲板识别与单目位姿解算</center>
## 1. 目标与干扰分析
**识别装甲板可利用的性质**
- 1.高亮度：灯条中央为高亮区域，蓝色发白，红色发粉，可调整明度阀值识别;
- 2.色相纯：纯红与纯蓝，饱和度高，可在HSV空间用色相与饱和度识别;
- 3.细长：单根矩形灯条长宽比>=2，性状特征明显;
- 4.成对平行：两灯条平行，两灯条间距与灯条长度成比例约2.45，可以用几何约束配对;
- 5.形状比例不随距离变化：近大远小但长宽比例不变，运用比例筛选，而非绝对像素数。
  

**相机画面中的实际干扰物**
- 1.青色假灯条（图10实测）：颜色与形状同蓝灯条相似，能通过L1~L5；但两灯条之间没有白色数字，被L6末级判别拒绝;
- 2.数字2下方的横置干扰条（图10实测）：亮度与灯条相似，且与右灯条粘连破坏其轮廓；靠蓝色专用纵向开运算（1×5）抹掉横向结构后分离;
- 3.实机画面干扰物（基地实拍）：环境中的红/蓝色高亮点（灯光、屏幕反光）形成大量小连通域，但形状与几何关系不符，被 L4/L5 筛选掉（实测 L2 红连通域 52~68，L4 后仅剩个位数）;
- 4.灯条过曝光晕（实测灯条旁出现 (255,255,255) 饱和区）：曝光偏高时与灯条粘连成长宽比失效的粗块，被 L4 拒绝（见第 5 节）；曝光降到 2000us 后消除。
## 2. 成像策略与实测对比
**相机**：海康 MV-CA013-21UC（USB3，1.3MP）；第四讲实机留样显示当前相机为
**MV-CS016-10UC（USB3，1440×1080）**，请以实际连接型号为准。
**手动曝光 2000us、增益 0**（第三讲历史值；第四讲标定前请按实际相机固定曝光、
增益和对焦，并把实际值记录到本 README / `camera.yml`）。
理由：灯条为自发光目标（课程 2.2），短曝光让背景反射光大幅减弱、灯条自身辐射保持高亮度——先在成像端拉开信噪比。3000us 时灯条旁出现饱和光晕并与灯条粘连，故降到 2000us。

**两组不同曝光下的实测读数对比**（pixel_probe 实测，BGR）

|曝光设置|灯条区域均值|背景区域均值|
|:---:|:---:|:---:|
|2000 us|(13,49,255)|(2,4,4)，V≈4|
|3000 us|(17,39,255)|(8,8,18)，V≈17|
> 注：离线图与实机曝光不同，两者使用独立参数文件
> （`offline.params` / `camera.params`）。上表是第三讲历史相机/样件的实测值；
> 换相机后需按同样的方法重新测至少两组曝光并更新本表。
## 3. 分割依据与分布测量

**分割依据特征**
- HSV空间（色相H+饱和度S+明度V）
- 色相与亮度解耦，光照变化主要影响V，阈值更稳

**分割规则**
- 红色：HSV 色相在色相环两端，两段合并：H∈[0,12] ∪ [168,180]，S≥90，V≥90；
- 蓝色：通道差判据（实测发现蓝色灯条过曝、灯芯发白，HSV 的 H/S 判据抓不到灯芯，改用 B−G / B−R / V）：B−G≥80 且 B−R≥95 且 V≥110；
- 形态学：纵向闭运算（1×5，连接断裂灯条），蓝色纵向开运算（1×5，抹掉横向桥接与横置干扰条、解放被粘连灯条），核宽恒为 1 像素，不碰灯条宽度。

**目标与背景的实测数值：**
（`pixel_probe` 工具实测，离线图 720x432）

|类别|实测值|判决|
|:---:|:---:|:---:|
|蓝灯条核心|B−G 84~130，B−R 95~141，V 131~221|进掩码|
|数字2（白偏紫）|B−G≈48，B−R≈90，V≈203|被B−G≥80排除|
|暗蓝背景|B−G 10~46，V≤90|被V≥110排除|
|红灯条|H∈[0,12]∪[168,180]，S≥90，V≥90|进掩码|

## 4. 检测流程与逐级通过表

**检测流程：**
（每级对应代码 `detector.cpp` 中的一处实现）

|级|名称|处理内容|
|:---:|:---:|:---:|
|L0|输入|原图检查（空图/通道数异常直接返回空结果）|
|L1|颜色分割|红：BGR→HSV，两段inRange合并；蓝：B−G/B−R 通道差 + V（实测判据）|
|L2|形态学|纵向闭运算连接断裂灯条；蓝色再加纵向开运算切断粘连；统计连通域数|
|L3|连通域|findContours(RETR_EXTERNAL) |
|L4|灯条筛选|面积 + 长宽比 + 倾斜角；长轴取"相邻边较长者"（不能取最远顶点，对角线更长）|
|L5|配对|同色两两组合：y 差/间距比例/夹角差 + 配对分数上限（同高先验）；贪心消解冲突|
|L6|末级判别|两灯条之间"白色数字"证据：相对亮度判定（数字比本区域平均亮 + 余量），排除灯柱等假配对|
|L7|输出|4端点排序：0=左灯条上端 1=右灯条上端 2=右灯条下端 3=左灯条下端；浮点像素坐标+颜色|

**逐级通过表：**
（统一离线图 720x432 上统计，剩余候选数由程序打印，"真目标数"人工核对）

|级|剩余候选数|其中真目标数|本级的损失/误增|
|:---:|:---:|:---:|:---:|
|L2红掩码连通域|21|红灯条2|噪点19|
|L2蓝掩码连通域|8|蓝灯条2|噪点+碎片6 |
|L4灯条|12|真灯条4（红2+蓝2）|蓝碎片1根、红噪点7根|
|L5配对|2|真配对2（红1+蓝1）|分数上限0.12拦掉全部假对|
|L6末级判别|2|2|红数字占比0.645、蓝0.227，均通过|
|L7输出|2|2|红4+蓝2|

各级中间结果图（掩码/轮廓）可由 `debug_dir` 参数导出。

## 5. 失效模式与边界分析

|失效场景|失效级|机制|验证方法|
|:---:|:---:|:---:|:---:|
|距离过远（灯条过小）|L4|轮廓面积低于 `min_area` 被筛掉，漏检|样件拉远，观察丢检距离|
|滚转/倾斜（实测）|L4|**实测：滚转 <10° 即丢框**。倾斜改变反光角度，灯条与过曝光晕粘连成长宽比≈1.99 的粗块（逼近 min_ratio=2.0 边界），被筛掉|样件绕镜头轴旋转，记录丢框角度|
|过曝|L1|蓝色灯芯趋白、HSV 饱和度骤降，纯 HSV 判据漏掉灯芯，已改用 B−G/B−R 通道差解决|图10中蓝2为过曝实例，检出正常|
|类灯条干扰物|L5/L6|高亮细长干扰物混入配对，由配对分数上限（同高先验+数字证据）拦下|图10中青色假灯条被L6拒绝|

## 6. 检测消息与话题

**消息定义：**
（`armor_msgs` 包，四个文件）`msg/Armor.msg`（单个实例）：
```
uint8 RED=0
uint8 BLUE=1
uint8 color                   # 目标颜色
geometry_msgs/Point32[4] corners  # 四点定长有序(0~3)；原图像素浮点坐标；z 填 0
```

`msg/ArmorDetection.msg`（一帧一条）：
```
std_msgs/Header header   # 透传原图 header（时间戳+frame_id）
Armor[] armors           # 本帧实例列表；有效帧无目标时为空数组
```

`msg/ArmorPose.msg` / `msg/ArmorPoseArray.msg` 是第四讲新增的位姿消息，
字段、话题和 QoS 见 [§11.5](#115-ros-2-位姿节点与消息)。

设计说明：
- 契约"一帧一条 + 透传 header"：每帧恰好一条消息，`out.header = msg->header` 原样复制；
- 契约"四点定长有序 + 浮点像素坐标"：每个实例的 corners 恒为定长 4（Point32，z=0），
  顺序语义 0=左灯条上端 1=右灯条上端 2=右灯条下端 3=左灯条下端（课程 1.2 节约定）；
- 契约"无目标发空数组"：n=0 时 `armors` 为空数组照常发布，不填 0、不设占位字段；
- 实例之间无先后（发布顺序按配对评分从优到差，不影响语义）。

**话题与 QoS**：

| 方向 | 话题 | 类型 | QoS |
|:---:|:---:|:---:|:---:|
| 订阅 | /camera/image_raw（相机节点 camera_publisher 发布） | sensor_msgs/msg/Image | SensorDataQoS().keep_last(1)，深度 1 |
| 发布 | armor_detection | armor_msgs/msg/ArmorDetection | keep_last(10)，深度 10 |
| 发布 | armor_detection/result_image | sensor_msgs/msg/Image | SensorDataQoS()（6.3 状态表要求的结果图话题）|

QoS 理由：订阅深度 1——只处理最新帧，宁可漏帧不可滞后（处理慢时陈旧帧积压会
导致标注滞后发散）；发布深度 10——给下游留少量缓冲又不至于占用过多内存。

## 7. 构建与运行
依赖（仅执行一次）：
```bash
sudo apt install -y ros-jazzy-cv-bridge python3-numpy
```

构建（armor_ws，六个包：检测核心库 / 位姿核心库 / 消息接口（检测+位姿）/ 检测节点 / 位姿节点 / 相机标定工具）：
```bash
cd ~/armor_ws
colcon build --symlink-install
source install/setup.bash
```

构建（相机包 ros2_cam_ws，camera_publisher）：
```bash
cd ~/ros2_cam_ws
source /opt/ros/jazzy/setup.bash
colcon build --packages-select camera_publisher
source install/setup.bash
```

离线检测（图 10）：
```bash
cd ~/armor_ws
source install/setup.bash
ros2 run armor_detector_core offline_detect <图10路径> src/armor_detector_core/config/offline.params
```

实机检测：
```bash
# 终端1：启动相机节点（camera_publisher 包，手动曝光 2000us）
cd ~/ros2_cam_ws && source install/setup.bash
ros2 run camera_publisher camera_node --ros-args --params-file ~/cam.yaml
# 终端2：启动检测节点（参数含 image_topic、rotate=1、camera.params 路径）
ros2 run armor_detect_node detect_node --ros-args --params-file ~/d.yaml
# 终端3：
ros2 topic echo armor_detection
```

（注：`~/cam.yaml` 与 `~/d.yaml` 为参数文件快捷方式，分别指向相机包
`config/camera.yaml` 与检测节点参数文件 `detect_node.yaml`；也可直接用完整路径。）

调参工具（图10/实机留样通用）：
```bash
# 像素探针：测某点 5x5 邻域的 BGR/HSV 真值
ros2 run armor_detector_core pixel_probe <图像路径> <x> <y>
# 全图扫描最红像素（快速定位灯条）
ros2 run armor_detector_core pixel_probe <图像路径> --scan
# 查看消息帧率 / 端到端延迟
ros2 topic hz armor_detection
ros2 topic delay armor_detection
```

节点交互：
- 窗口按 `s` 留样一帧（原图+结果图存 `save_dir`，并打印消息内容）；
- 或用服务留样（不依赖窗口焦点，演示更稳）：
  `ros2 service call /armor_detect_node/save_snapshot std_srvs/srv/Trigger`
- 按 `q` 退出。

第四讲新增包的编译依赖与前面相同（`rclcpp`、`cv_bridge`、`OpenCV`）；只改一个包时可用
`colcon build --symlink-install --packages-select <包名>` 加速。

第四讲的相机标定、位姿节点和离线复算完整命令见 [§11.8](#118-完整复现命令)。

## 8. 实测性能

| 指标 | 数值 | 测量方法 |
|:---:|:---:|:---:|
| 相机帧率 | ~97 Hz | `ros2 topic hz /camera/image_raw` |
| 结果帧率 | ~37 Hz | `ros2 topic hz armor_detection` |
| 单帧处理耗时（平均/最大） | ~27 ms（稳定 55ms 内，偶发 180ms） | 节点回调内计时，每 100 帧打印 |
| 端到端延迟 | 平均 50 ms（38~75ms） | `ros2 topic delay armor_detection`| 


## 9. 参数文件说明

离线与实机分辨率、曝光不同，使用独立参数文件
- `config/offline.params`（图 10）
- `config/camera.params`（实机）

  >格式一致：`键 值` 文本，支持 `#` 注释，未写项使用代码默认值。

|参数|离线值|实机值|改动理由| 
|:---:|:---:|:---:|:---:|  
|min_area|3（默认8）|3|远处蓝灯条灯芯仅 1 像素宽，contourArea≈4.5，默认值会误杀|  
| blue_b_g_min | 80（默认15） | 80 | 实测灯条核心 B−G 84~130，光晕 59~76、数字 48，80 切在中间|
| blue_b_r_min | 95（默认15）| 95 | 实测灯条核心 B−R 95~141 |                         
| v_min_blue | 110（默认跟 v_min=90） | 110 | 实测暗蓝背景 V≤90、灯条 V≥131 |           
| digit_ratio_min | 0.01（默认0.02） | 0（关闭） | 实机样件无数字，数字证据不适用 |           
| digit_v_margin | 20（默认35） | 20 | 远处数字与板面对比弱，35 会让门槛高过数字亮度 | 
| digit_s_max | 130（默认90） | 130 | 数字2白偏紫，S≈80~110 |                       
| enable_blue | 1（开） | 0（关蓝通道） | 实机场景无蓝板，关蓝减少误报 |
| rotate | 0 | 1（顺90°） | 相机横装，程序转正保证"灯条竖直"先验 |
| 相机曝光 | 自动 | 手动 2000us | 3000us 时灯条光晕饱和粘连（见 §2） |

位姿节点的参数在 `src/armor_pose_node/config/pose.yaml`；标定与位姿相关参数的说明见 §11。

## 10. 留样复跑一致性说明

- 演示中留样（窗口按 `s` 或调用 `/armor_detect_node/save_snapshot` 服务）：同一次回调内
  成对写出旋转后的原图 PNG（无损，JPG 会改像素，不用）+ 同帧结果图，并打印检测消息与 header；
- 用离线程序 + 同一份参数（camera.params，含 rotate=1）复跑该 PNG，输出与现场完全一致；
- 一致性来源：两条链路共用同一份无状态核心库，同样输入 → 同样输出。
- 第四讲位姿节点另有 `~/save_sample` 服务：保存同帧检测快照 `.detect`、结果图、
  检测点/重投影点对照图和实时位姿；离线复算命令见 §11.6。

## 11. 第四讲（上）作业：相机标定与单目位姿解算

### 11.1 新增工程结构

```
armor_ws/
├── config/
│   ├── camera.yml                 # 标定结果（由 calibrate_camera 生成，提交时必须有）
│   └── calibration_report.txt     # 标定集/留出图逐图重投影误差与采集范围
├── docs/
│   └── 标定板_9x6_25mm.pdf        # 配套棋盘格，A4 横向，100% 打印
└── src/
    ├── armor_msgs/                # 新增 ArmorPose.msg / ArmorPoseArray.msg
    ├── armor_pose_core/           # 无状态 PnP 核心库 + 离线复算工具 offline_pose
    ├── armor_pose_node/           # ROS 2 位姿节点（订阅检测结果，发布位姿与调试图）
    ├── camera_calib_tool/         # 棋盘格采集节点 + 离线标定工具
    └── （原有）armor_detector_core / armor_detect_node
```

分层与解耦：

- `armor_pose_core` 的 `armor_pose_core` 库只做数学：输入图像点、`K/D`、实物尺寸，输出位姿和重投影误差；
  不依赖 ROS 2，也不读文件。
- `armor_pose_io` 是库外 I/O 辅助：读 `camera.yml`、读写检测快照；节点和离线工具共用。
- `armor_pose_node` 负责订阅消息、读参数、调库、画图、留样；`offline_pose` 负责读同一份快照离线复算。
- 两条链路共用同一份 `armor_pose_core`，因此同一帧输入得到同一份位姿。

### 11.2 坐标系、实物尺寸与四点对应

**物体系 $O$**（与第三讲检测消息的 0~3 点序对齐）：

- 原点：装甲板中心；
- $x$ 轴：图像右方（左灯条指向右灯条）；
- $y$ 轴：图像下方（灯条上端指向下端）；
- $z$ 轴：垂直板面向里；正对相机时与相机光学系 $Z$ 同向，因此正对时 `rvec ≈ 0`。

**实物尺寸**（当前按标准小装甲板，单位 m）：

| 量 | 值 | 对应参数 |
|:---:|:---:|:---:|
| 两灯条中心线间距 | 0.135 m（135 mm） | `armor_width_m` |
| 单根灯条长度 | 0.055 m（55 mm） | `armor_height_m` |

> 这两个值必须用卡尺/卷尺实测样件后确认；若与 135/55 mm 不同，改
> `src/armor_pose_node/config/pose.yaml` 或启动参数，并重新做实物验证。

**四个端点的物坐标**（顺序与检测消息 0~3 完全一致）：

| 序号 | 语义 | 物坐标 $(x,y,z)$ / m |
|:---:|:---:|:---:|
| 0 | 左灯条上端 | $(-w/2,-h/2,0)$ |
| 1 | 右灯条上端 | $(+w/2,-h/2,0)$ |
| 2 | 右灯条下端 | $(+w/2,+h/2,0)$ |
| 3 | 左灯条下端 | $(-w/2,+h/2,0)$ |

其中 $w=0.135$，$h=0.055$。三维点列表第 $i$ 个必须和图像点列表第 $i$ 个是同一个物理端点；
点序错一位，即使四个点都看得准，`rvec` 也可能差半圈。

**两个距离要分开**：

- `tvec.z` / `depth_m`：装甲板中心沿光轴方向的深度 $Z_C$；
- `||tvec||` / `distance_m`：光心到装甲板中心的欧氏距离 $d=\sqrt{X_C^2+Y_C^2+Z_C^2}$。
- PnP 输出的是相机光学系 $C$ 下的位姿；`tvec` 是物体系原点（装甲板中心）在 $C$ 系的位置，单位 m。

**图像坐标系约定**：第三讲检测节点在 `camera.params` 中设 `rotate 1`，把相机原始图
（当前实机 1440×1080）顺 90° 转成正立图（1080×1440）后再检测。本作业沿用该正立图作为
相机成像坐标系：`camera.yml` 的 `image_width/image_height` 对应正立图；四个检测角点也直接
是正立图像素坐标。若把检测节点 `rotate` 改成 0，必须用原始图重新标定并把采集节点 `rotate` 也改成 0。

### 11.3 相机标定

**标定板**：`docs/标定板_9x6_25mm.pdf`，9×6 内角点，方格 25 mm，A4 横向。
打印时选“实际大小/100%”，禁止“适应页面”；打印后用尺量页脚标注的 50 mm 校验线。
（该文件来自组长仓库 `wzzzou/RM-ITL-Algorithm-Training` 的配套资料，已在本仓库留一份本地副本。）

**采集要点**：

1. 固定相机曝光、增益、对焦和白平衡；拍标定图期间不改这些设置，并记录实际值。
2. 用 `camera_calib_tool` 的采集节点，`rotate=1`，与检测节点保持一致。
3. 标定集建议 15~25 张：覆盖不同距离、不同倾斜角、画面不同区域；让角点尽量到过画面边缘，
   但不要裁掉棋盘格；避免拖影、反光和纸面翘曲。
4. 留出图至少 3 张：**不参与** `calibrateCamera`，只用于评估。可以另开目录采集，
   或者从已拍图片中事先挑出来不放进取标定目录。
5. 平面标定板在画面里要“斜着拍”和“拍到四角”都覆盖：前者提供不同透视，后者暴露边缘畸变。

本次实拍设置：曝光 **60000 us**、增益 **18 dB**、手动对焦固定；测距时再改回 2000 us / 0 dB。

**采集命令**（相机节点先按第三讲启动）：

```bash
cd ~/armor_ws
source install/setup.bash

# 采集标定集（本次实际用 images3）
ros2 run camera_calib_tool calibration_capture \
  --ros-args --params-file src/camera_calib_tool/config/calib_capture.yaml \
  -p save_dir:=~/calibration/images3

# 窗口看到 “BOARD OK” 后按s，或另开终端调用服务保存当前帧：
ros2 service call /calibration_capture/save std_srvs/srv/Trigger
```

拍完标定集后，把采集节点的 `save_dir` 改成留出图目录再拍 3 张以上，例如：

```bash
ros2 run camera_calib_tool calibration_capture \
  --ros-args --params-file src/camera_calib_tool/config/calib_capture.yaml \
  -p save_dir:=~/calibration/holdout
```

**离线标定命令**：

```bash
ros2 run camera_calib_tool calibrate_camera \
  --images  ~/calibration/images3 \
  --holdout ~/calibration/holdout \
  --output  ~/armor_ws/config/camera.yml \
  --report  ~/armor_ws/config/calibration_report.txt \
  --reproj-dir ~/armor_ws/config/reproj
```

- 采集节点保存的已经是转正图，所以命令行用默认 `--rotate 0`；
  若直接拿相机原始图（1440×1080）来标定，则加 `--rotate 1`，输出分辨率会变成 1080×1440。
- 棋盘格默认 9×6 内角点、方格 0.025 m；如果打印/实测不是 25 mm，用 `--square` 改成实测米数。
- `calibrate_camera` 输出 `camera.yml`（顶层 `camera_matrix`、`distortion_coefficients`、
  `image_width`、`image_height`）和文本报告；报告包含标定集逐图 RMS、留出图逐图 RMS、
  平均/最大 RMS、标定时的倾角/距离/角点覆盖范围。
- `--reproj-dir` 会为每张留出图保存“检测角点（红）/重投影角点（蓝）”对照图，作为标定证据。

**标定结果（2026-12-20 实拍）**：

| 项目 | 数值 |
|:---:|:---:|
| 相机型号 / 序列号 | 海康 MV-CS016-10UC / DB2383105 |
| 图像分辨率（正立） | 1080×1440（原始 1440×1080，检测节点 rotate=1） |
| 曝光 / 增益 / 对焦 | 60000 us / 18 dB / 手动对焦固定（标定期间） |
| 标定图数量 / 留出图数量 | 23 / 4 |
| 标定 RMS | 0.889820 px |
| 内参 `fx, fy, cx, cy` | 1845.391592, 1839.371366, 508.652432, 698.169501 |
| 畸变 `k1, k2, p1, p2, k3` | -0.103225, 0.181166, -0.001062, 0.005352, 0.104837 |
| 采集范围：倾角 / 距离 / 角点覆盖 | 倾角 3.37°~58.62°；距离 0.6536~1.2357 m；u 3.36%~99.02%，v 1.42%~99.56% |

**留出图重投影误差（4 张，不参与标定）**：

| 留出图 | 重投影 RMS / px |
|:---:|:---:|
| calib_001_1797738025_190255856.png | 0.347196 |
| calib_002_1797738078_999627432.png | 0.300037 |
| calib_003_1797738139_550391980.png | 0.956298 |
| calib_004_1797738152_852607366.png | 0.955595 |
| 平均 / 最大 | 0.639781 / 0.956298 |

> 标定 RMS 很小不代表标定一定准：检查留出图、特别是画面边缘的留出图。
> 本次 4 张留出图平均 **0.639781 px**、最大 **0.956298 px**，与标定集 0.889820 px 同量级，
> 没有出现边缘明显跳大的过拟合现象。数据来自 `config/calibration_report.txt`。

### 11.4 无状态 PnP 解算库

核心接口（`armor_pose_core/pose_solver.hpp`）：

```cpp
std::array<cv::Point3f, 4> armorObjectPoints(const ArmorGeometry&);
std::vector<PoseCandidate> solveArmorPoseCandidates(
    const std::array<cv::Point2f, 4>& image_points,
    const CameraModel& camera,
    const ArmorGeometry& geometry,
    std::string* error = nullptr);
bool solveArmorPose(...);
```

实现要点：

- 平面四点首选 `SOLVEPNP_IPPE`；它可能给出两个都说得通的姿态，函数会过滤“端点落到相机后方”的解，
  按四个端点重投影 RMS 从小到大排序；`solveArmorPose` 取 RMS 最小者。
- 重投影误差定义：四个端点各自“投影点与检测点”的欧氏距离，取
  `RMS = sqrt(sum_i ||p_i - p'_i||^2 / 4)`，单位 px；同时给出最大单点误差。
- 所有输出单位：`rvec` rad，`tvec` m，`depth_m = tvec.z`，`distance_m = ||tvec||`，
  `reproj_rms_px` px。
- 输入含 NaN/Inf、内参维度不对、实物尺寸非正、解出的点不在相机前方时，返回空候选并在 `error` 中说明。
- 平面四点存在 **IPPE 位姿歧义**：两个候选的重投影可能都很小，但姿态/深度不同。节点日志会打印
  `candidates=2`；离线工具加 `--print-candidates` 可以看第二个候选。判断“看起来正常但实际错了”
  时，先检查候选数、重投影误差、点序和实物尺寸，而不是只看 `tvec`。

其它容易“重投影很小但结果错”的情况：

- 实物尺寸填错：把大板尺寸填成小板，PnP 会把目标放到更远处，四个角仍能投回原位置；
- 点序错：四个角位置都对，但对应关系错半圈/错角，`rvec` 可能差 180°/90°；
- 用了错误的旋转约定：`rotate=1` 的角点配原始图内参；
- 标定参数在边缘外推不准：画面边缘的重投影小，但离轴深度误差大；
- 用 `tvec.z` 和卷尺的直线距离比较：离轴时两者不相等；
- 卷尺基准不是光心：镜头前表面到光心还有一段固定偏移。

### 11.5 ROS 2 位姿节点与消息

`armor_msgs` 新增：

```
# ArmorPose.msg
uint8 RED=0
uint8 BLUE=1
uint8 color
geometry_msgs/Vector3 rvec       # 物体系 O -> 相机光学系 C，rad
geometry_msgs/Vector3 tvec       # 物体系原点在 C 系的位置，m
float64 reprojection_rms_px      # 四个端点重投影 RMS，px
```

```
# ArmorPoseArray.msg
std_msgs/Header header           # stamp 沿用原图采集时间；frame_id 标明相机光学系
ArmorPose[] poses                # 本帧所有有效位姿；无目标/无可用解时为空数组
```

**话题与 QoS**：

| 方向 | 话题 | 类型 | QoS |
|:---:|:---:|:---:|:---:|
| 订阅 | `/armor_detection` | `armor_msgs/msg/ArmorDetection` | reliable，depth 10（匹配检测节点默认发布） |
| 订阅 | `/armor_detection/result_image` | `sensor_msgs/msg/Image` | SensorDataQoS / best_effort，depth 1 |
| 发布 | `/armor_pose` | `armor_msgs/msg/ArmorPoseArray` | reliable，depth 10 |
| 发布 | `/armor_pose/debug_image` | `sensor_msgs/msg/Image` | SensorDataQoS / best_effort |
| 服务 | `/armor_pose_node/save_sample` | `std_srvs/srv/Trigger` | 保存最近一次同帧样本 |

**发布行为**：

- 收到有效检测消息就发布一帧：有有效解则 `poses` 填有效项；`armors` 为空或全部无解时发布空数组；
- 没收到新检测消息不发布（节点没有定时器，不在回调外发消息）；
- 消息头复制检测消息的 `header`（`stamp` 即原图采集时间），`frame_id` 默认沿用；
  若相机节点的 `frame_id` 不是相机光学系，可在 `pose.yaml` 里用 `frame_id` 覆盖；
- 每个实例按检测消息里的顺序输出，但仅输出有效解；`color` 与检测颜色一致。

**调试图**：

- 位姿节点订阅 `/armor_detection/result_image`，用 `header` 时间戳和检测消息配对，确保是同一帧；
- 底图是检测节点同帧发布的 `result_image`（含检测框/编号的原图像素），不是另一帧；
- 红点 = 检测角点 0~3，蓝圈 = 重投影点，灰线连接对应点，并标注 `rms` 和 `distance_m`；
- 因为底图已有检测框，调试图同时保留了第三讲的检测上下文。若只看干净原图，可在检测节点
  的窗口/留样里看原始帧；本节点的同帧性由 header 保证。
- 实时查看：`ros2 run rqt_image_view rqt_image_view /armor_pose/debug_image`。

**同帧留样服务**：

```bash
ros2 service call /armor_pose_node/save_sample std_srvs/srv/Trigger
```

服务保存三件套到 `save_dir`：

- `sample_<sec>_<nanosec>.png`：同帧结果图（底图）；
- `sample_<sec>_<nanosec>_debug.png`：检测点/重投影点对照图；
- `sample_<sec>_<nanosec>.detect`：检测点、header、实时位姿的文本快照，供离线复算。

**节点参数**（`src/armor_pose_node/config/pose.yaml`）：

| 参数 | 默认 | 说明 |
|:---:|:---:|:---:|
| `camera_yml` | `~/armor_ws/config/camera.yml` | 标定文件；支持 `~` 展开 |
| `armor_width_m` | 0.135 | 两灯条中心线间距，m |
| `armor_height_m` | 0.055 | 单根灯条长度，m |
| `detection_topic` | `armor_detection` | 检测消息话题 |
| `detection_image_topic` | `armor_detection/result_image` | 同帧结果图话题 |
| `pose_topic` | `armor_pose` | 位姿数组话题 |
| `debug_image_topic` | `armor_pose/debug_image` | 调试图话题 |
| `frame_id` | `""` | 空 = 沿用检测 header；非空 = 强制覆盖 |
| `max_reproj_rms_px` | 0.0 | >0 时 RMS 超过该值不发布该实例；0 = 不过滤 |
| `log_pose` | true | 逐帧打印 rvec/tvec/深度/距离/RMS/候选数 |
| `log_ambiguity` | false | 额外打印 IPPE 第二候选 |
| `save_dir` | `~/armor_pose_samples` | 留样目录 |
| `image_rotate` | 1 | 仅写入快照元信息，记录检测节点旋转 |

> 实测时建议先用 `max_reproj_rms_px: 0.0` 记录全部结果；实时演示可设 5~10 px 过滤明显误检。
> 过滤阈值要记进 README，否则会无法解释“为什么这帧没输出”。

### 11.6 离线复算（同帧留样 → 离线）

节流过程：

```bash
# 1) 位姿节点运行中，触发留样
ros2 service call /armor_pose_node/save_sample std_srvs/srv/Trigger

# 2) 用同一份 camera.yml 和同一组实物尺寸离线复算
ros2 run armor_pose_core offline_pose \
  --camera ~/armor_ws/config/camera.yml \
  --snapshot ~/armor_pose_samples/sample_<sec>_<nanosec>.detect \
  --width 0.135 --height 0.055 \
  --print-candidates \
  --debug /tmp/replay_debug.png
```

`offline_pose` 会：

- 重新解算每个装甲板，打印全部候选（`--print-candidates`）和最优解的
  `rvec/tvec/depth/distance/rms/max`；
- 读取 `.detect` 里保存的实时位姿，逐项比较并打印
  `max|drvec| / max|dtvec| / max|drms| -> 一致 / 不一致`；
- 快照带 `image_file` 时，可用 `--debug` 生成与实时节点同口径的对照图。

`--max-rms` 要与节点的 `max_reproj_rms_px` 设成同一个值，否则“是否发布”的判断会不同；
位姿本身的比较不受影响。

如果离线结果与实时不一致，依次检查：`camera.yml` 路径/分辨率、`--width/--height`、
检测点序、检测节点 `rotate` 与标定时使用的图像方向、是否用了同一份 `camera.yml`。
同一输入、同一核心库时，两边应当是数值一致的（合成数据自测的最大差值在 1e-6 量级）。

### 11.7 实物验证（4 种情况）

**卷尺基准必须先写清楚**：

- 建议在相机镜头前端/机身前端标记一个固定参考点，卷尺从该参考点量到装甲板中心；
- PnP 的 `||tvec||` 是从**光心**算起，不是从镜头前表面算起；镜头前表面到光心有一段固定距离，
  这是一个系统性基准偏差。报告时写清参考点，能估出这段偏移就同时给出“原始误差”和
  “扣除基准偏移后的误差”；
- 装甲板中心可用两灯条中点/板面中心标记；卷尺拉直，量直线距离，不要量光轴方向深度；
- 对离轴目标，`||tvec||` 与 `tvec.z` 不相等，卷尺对应的是 `||tvec||`，不是 `tvec.z`。

**四种情况记录表**：

> 卷尺基准：**按镜头前端中心 → 装甲板中心记录**；读数单位 m，用户读数精度约 0.1 m。
> 用户反馈实际量距时未严格保持同一基准、卷尺也未严格拉直，因此 **6 cm 量级的差值可能主要来自量距误差**。
> PnP 的 `||tvec||` 从**光心**算起，因此两列存在系统性基准差。`距离误差 = PnP ||tvec|| - 卷尺读数`，正号表示 PnP 偏大。
> 测距时相机：曝光 2000 us、增益 0 dB；对焦与标定保持一致（标定时曝光 60000 us、增益 18 dB）。

| 情况 | 目标摆法 | 卷尺读数 / m | `tvec.z` / m | `tvec` 模长 / m | 距离误差 / m | 重投影 RMS / px | `rvec` / rad | 备注 |
|:----:|:---:|:---:|:---:|:---:|:---:|:---:|:---:|:---:|
| 近处正对 | 0.5 m，画面中心 | 0.50 | 0.558037 | 0.564425 | +0.064425 | 3.794677 | (0.513733, -0.025961, 0.011782) | 13:06；candidates=2 |
| 远处正对 | 1.0 m，画面中心 | 1.00 | 0.990002 | 0.997866 | -0.002134 | 6.456768 | (-0.481855, 0.077208, 0.030109) | 13:08；candidates=2 |
| 靠近画面边缘 | 0.8 m，靠上边缘 | 0.80 | 0.819196 | 0.869167 | +0.069167 | 1.247549 | (0.277997, 0.001379, 0.022747) | 13:21；两灯条完整；candidates=2 |
| 明显倾斜 | 1.0 m，明显倾斜 | 1.00 | 0.969377 | 0.977045 | -0.022955 | 15.755824 | (0.534779, -0.068158, 0.027664) | 13:20；右灯条被压短；candidates=2 |

- **绝对误差计算**：距离误差按`PnP ||tvec||-卷尺读数`计算；绝对误差分别为 **6.4 cm、0.2 cm、6.9 cm、2.3 cm**。
- 四组离线复算均得到 2 个 IPPE 候选，取 RMS 最小者；离线与实时的 rvec/tvec/RMS 最大差为 **0**（见 §11.6）。
- 四组距离误差都在 7 cm 内，均小于 0.1 m 读数精度；这些差值不能用来判断 PnP 的系统偏差。倾斜组的 RMS 15.756 px 与距离误差是两回事，RMS 仍说明该帧四角定位不可靠。
- 本表每工况为**单帧典型样本**（非多次平均）；因装甲板被征用，未能补测多次。
- 本次相机横装并带固定俯角，近处/远处两组 `rvec` 的模约 0.49~0.51 rad（约 28°~30°），主要是相机安装姿态造成的俯仰；表中保留原始 `rvec`，未做坐标变换。
- 节点 `max_reproj_rms_px` 为 0（不过滤），所以倾斜组虽然 RMS 15.76 px 仍会发布；若设 10 px 过滤，该帧会被判为不可用。

**误差现象分析**：

1. **重投影误差小不等于距离准**：
  边缘组 RMS 只有 1.248 px（四组最小），PnP 距离却比卷尺大 6.9 cm；近处组 RMS 3.795 px，也比卷尺大 6.4 cm。用户反馈量距时未严格按同一基准、卷尺也未严格拉直，这 6 cm 量级的差值可能主要来自量距误差；但即使部分归因于量距，也应同时报告 RMS 和卷尺误差，不能用 RMS 代替米制验证。这正是“重投影很小、结果仍可能错”的验收要点。
1. **倾斜时检测角点失真，RMS显著变大；距离误差小不代表姿态可靠**：
   倾斜组 RMS 15.756 px，距离误差为 -2.3 cm（在 0.1 m 读数精度内）。右灯条被透视压短/偏暗，四个端点定位不准，平面四点 PnP 的四角拟合质量已经很差；虽然该帧距离碰巧接近卷尺，但高 RMS 说明检测角点不可靠，不能据此认为倾斜姿态解算可靠。
2. **RMS 与距离误差不是单调关系**：
   远处组 RMS 6.457 px、距离误差 -0.2 cm；倾斜组 RMS 15.756 px、距离误差 -2.3 cm；边缘组 RMS 1.248 px、距离误差 +6.9 cm。高 RMS 不等于大的米制距离误差，低 RMS 也不等于距离一定准；验收时应同时报告两个量，不能只看 RMS。
3. **卷尺基准/量距误差是主要不确定度**：
   PnP 的 `||tvec||` 从光心算起，卷尺从镜头前端中心算起；近处/边缘的 +6.4/+6.9 cm 与镜头前端到光心的固定偏移方向一致，但用户自述量距未严格按同一基准、卷尺未严格拉直，且读数只到 0.1 m，因此这部分差值不能全部算作 PnP 误差。远处 -0.2 cm、倾斜 -2.3 cm 都在读数精度内，进一步说明 7 cm 以内的差值不足以判断 PnP 的系统偏差；真正能说明问题的是倾斜组的 RMS 15.756 px——它指向倾斜时角点检测失真，而不是米制距离误差。

### 11.8 完整复现命令

**构建**：

```bash
cd ~/armor_ws
source /opt/ros/jazzy/setup.bash
colcon build --symlink-install
source install/setup.bash
```

**相机标定**：

```bash
# 终端1：相机（标定用曝光60000us/增益18dB，手动对焦固定）
cd ~/ros2_cam_ws && source install/setup.bash
ros2 run camera_publisher camera_node --ros-args --params-file ~/cam.yaml \
  -p auto_gain:=false -p gain:=18.0 -p exposure_time_us:=60000.0

# 终端2：棋盘格采集
cd ~/armor_ws && source install/setup.bash
ros2 run camera_calib_tool calibration_capture \
  --ros-args --params-file src/camera_calib_tool/config/calib_capture.yaml \
  -p save_dir:=~/calibration/images3
# 版面OK后点击窗口并按s保存，或：
ros2 service call /calibration_capture/save std_srvs/srv/Trigger

# 拍完标定集后，改save_dir拍3张留出图（见 §11.3）

# 终端3：离线标定（终端 2 停止后）
ros2 run camera_calib_tool calibrate_camera \
  --images ~/calibration/images3 --holdout ~/calibration/holdout \
  --output ~/armor_ws/config/camera.yml \
  --report ~/armor_ws/config/calibration_report.txt \
  --reproj-dir ~/armor_ws/config/reproj
```

**实机位姿解算**：

```bash
# 终端1：相机（测距用 2000us / 增益 0dB；对焦保持和标定一致）
cd ~/ros2_cam_ws && source install/setup.bash
ros2 run camera_publisher camera_node --ros-args --params-file ~/cam.yaml \
  -p auto_gain:=false -p gain:=0.0 -p exposure_time_us:=2000.0

# 终端2：第三讲检测节点（rotate=1，与标定方向一致）
cd ~/armor_ws && source install/setup.bash
ros2 run armor_detect_node detect_node --ros-args --params-file ~/d.yaml

# 终端3：第四讲位姿节点
ros2 launch armor_pose_node armor_pose.launch.py \
  camera_yml:=~/armor_ws/config/camera.yml \
  armor_width_m:=0.135 armor_height_m:=0.055

# 终端4：看结果
ros2 topic echo /armor_pose
ros2 run rqt_image_view rqt_image_view /armor_pose/debug_image
```

**留样与离线复算**：

```bash
ros2 service call /armor_pose_node/save_sample std_srvs/srv/Trigger
ros2 run armor_pose_core offline_pose \
  --camera ~/armor_ws/config/camera.yml \
  --snapshot ~/armor_pose_samples/sample_<sec>_<nanosec>.detect \
  --width 0.135 --height 0.055 --print-candidates
```

**空帧/无目标验证**：

- 把装甲板移出画面：检测节点发布 `armors=[]`，位姿节点发布 `poses=[]`，不残留旧位姿；
- 没收到新检测消息：位姿节点不发布；
- 空图/损坏帧：检测节点记日志并跳过，不发布检测；位姿节点不因没有新检测而发旧位姿。

### 11.9 提交清单与当前状态

**提交内容**：

- `src/` 全部源码（检测、位姿、标定、消息）；
- `package.xml` / `CMakeLists.txt` / launch / config；
- `config/camera.yml`（**必须由本机真实相机标定生成**，不能用手工占位值）；
- `README.md`（本文件，含实测数据）；
- 可选：`config/calibration_report.txt`、留出图对照图、调试图、检测/位姿样本。
- 不含 `build/`、`install/`、`log/`。
- 本次已生成：`config/camera.yml`、`config/calibration_report.txt`、`config/reproj/`（4 张留出图对照图）。

**当前状态**：

- [x] `armor_msgs` 新增 `ArmorPose` / `ArmorPoseArray`；
- [x] 无状态 PnP 核心库 `armor_pose_core` 与离线工具 `offline_pose`；
- [x] 位姿节点 `armor_pose_node`：订阅检测结果、发布位姿、空数组、同帧调试图、留样服务；
- [x] 相机标定工具 `camera_calib_tool`：棋盘格采集节点 + 离线张正友标定；
- [x] 检测节点结果图发布改为 `unique_ptr` 发布路径，已与位姿节点的大图订阅联调；
- [x] 合成数据自测：标定、PnP、离线/实时一致性、空帧行为通过；
- [x] 真实相机标定图采集与 `camera.yml` 生成（23 张标定集 + 4 张留出图，RMS 0.889820 px）；
- [x] **4 种情况的卷尺实测与误差分析**（见 §11.7，2026-12-20 实测）；
- [x] 用实测数据替换 §11.7 中的“待填”（§11.3、§11.7 均已填）。

> 说明：§11.3 的标定结果和 §11.7 的四组测距均来自本机真实相机/装甲板，
> `camera.yml`、`calibration_report.txt`、留出图对照图和四组实测数据均已生成。
> 提交前请确认源码、`camera.yml`、README 齐全，并排除 `build/`、`install/`、`log/`。

## 12. 门槛考核：实物目标板识别与相机系位姿解算

新增目录：`src/target_board_pose/`（独立 ROS 2 包），目标板图片放在
`target_board/target.png`，详细说明见
[src/target_board_pose/README.md](src/target_board_pose/README.md)。

**实现内容**

- 目标板：2362×2362、300 dpi 的 `target.png`，整页 200 mm；按图片设计外黑框
  150 mm、内白框 114 mm、中心黑圆 48 mm。本次现场打印后实测外黑框约 154 mm、
  内白框约 118 mm，`config/target_pose.yaml` 已按实测值配置。
- 检测：Otsu / 兜底阈值 + 轮廓四边形筛选 + 规范正方形图案验证
  （中心黑圆、暗环、白色环、边缘黑/白环）+ 亚像素角点；
  外黑框与内白框同时检测到时用 8 个角点解 PnP。
- 位姿：OpenCV IPPE（`SOLVEPNP_IPPE`）+ LM 精化，物体系 x 向右、y 向下、
  z 垂直板面向里；输出相机光学系下的位置与四元数，帧率与时间平滑由节点参数配置。
- 输出：`/target_board/pose`（`geometry_msgs/PoseStamped`）和
  `/target_board/debug_image`（检测框、角点、重投影 X/Y/Z 轴）。
- 离线工具 `offline_target_pose` 与合成验证脚本
  `test/synthetic_validate.py`。
- 双相机标定：海康 `config/camera.yml`；迈德威视 `config/camera_mindvision.yml`
  （1280×1024，20 张 9×6 棋盘格，RMS 0.386 px）。迈德威视运行时用
  `image_rotate:=0`，图像话题 `/camera/mindvision/image_raw`。

**构建与运行**

```bash
cd ~/armor_ws
source /opt/ros/jazzy/setup.bash
colcon build --symlink-install --packages-select target_board_pose
source install/setup.bash

# 终端 1：相机（沿用第三讲 camera_publisher）
# 一键启动（推荐现场用）：bash ~/armor_ws/run_target_pose.sh hikvision
# 海康脚本会按 lsusb 自动识别 MV-CA013-21UC / MV-CS016-10UC 并选对应标定
# 或 bash ~/armor_ws/run_target_pose.sh mindvision

# 终端 2：目标板位姿节点（当前海康原始 1280x1024、标定为 1024x1280 时 rotate=1）
ros2 launch target_board_pose target_pose.launch.py \
  camera_yml:=~/armor_ws/config/camera.yml image_rotate:=1

# 终端 3：查看
ros2 topic echo /target_board/pose
ros2 run rqt_image_view rqt_image_view /target_board/debug_image
```

**合成验证结果**（下面是旧海康 MV-CS016-10UC、1080×1440、fx≈1845 标定下的历史结果；
当前海康是 MV-CA013-21UC、1280×1024、fx≈958，2026-12-26 的补跑结果见本节末尾。）

| 指标 | 平均 | 最大 |
|:---|:---:|:---:|
| 距离相对误差 | 0.142% | 0.354% |
| 位置欧氏误差 | 2.6 mm | 8.8 mm |
| 法线角误差 | 0.41° | 6.05° |
| 重投影 RMS | 0.23 px | 0.33 px |

135 组全部有效；另加重 7×7 高斯模糊后 135 组仍全部有效，距离最大相对误差
0.692%。把 roll 也扩展到 ±30°（405 组）后仍全部有效，距离最大相对误差
0.590%。实机按考核条件（0.8 / 1.5 / 2.5 m、±30°）进行卷尺复核即可。

**当前双相机补跑（2026-12-26，3 种背景 white/dark/noise）：**

- 海康 MV-CA013 新标定（1024×1280）：0.8/1.5 m 共 54/54 有效，距离最大误差 0.72%；2.5 m 共 27/27 有效，距离最大误差 1.27%，法线最大误差 3.49°。
- 迈德威视（1280×1024）：2.5 m 共 27/27 有效，距离最大误差 0.33%，法线最大误差 2.83°。
- 新海康 0.8/1.5/2.5 m 合计 81/81 有效。
