# 单个装甲板的单目位姿（相机光学系 C）
# rvec: 物体系 O -> 相机光学系 C 的旋转向量（Rodrigues），单位 rad
# tvec: 物体系原点（装甲板中心）在 C 系中的位置，单位 m
uint8 RED=0
uint8 BLUE=1

uint8 color
geometry_msgs/Vector3 rvec
geometry_msgs/Vector3 tvec
float64 reprojection_rms_px   # 四个端点重投影的 RMS，单位 px
