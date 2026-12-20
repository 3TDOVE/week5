# 一帧所有有效位姿
std_msgs/Header header   # stamp 沿用原图采集时间；frame_id 标明相机光学系
ArmorPose[] poses        # 本帧所有有效位姿；无目标或无可用解时为空数组
