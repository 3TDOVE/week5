# <center>实时装甲板识别</center>
## 1.运行代码
- 进入文件夹：`cd ~/armor_ws`
- 编译：`colcon build --symlink-install`
- 准备工具：`source install/setup.bash`
- 运行：`ros2 run armor_detector_core offline_detect ~/a.jpeg ~/p.params`
## 2.查看图片：
- 结果图：`xdg-open ~/a_result.png`
- 蓝掩码中间图：`xdg-open /tmp/armor_debug/L2_mask_blue.png`
- 灯条编号图：`xdg-open /tmp/armor_debug/L4_bars.png`
- 原图：`xdg-open ~/Pictures/ITL_L3B_10_armor_offline.jpeg`