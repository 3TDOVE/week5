# 一帧一条检测消息（对应课程第 6.2 节参考设计）
std_msgs/Header header   # 契约A：直接透传输入图像 header（时间戳 + frame_id）
Armor[] armors           # 契约C：本帧检出的实例列表；有效帧无目标时为空数组（不填 0 占位）
                         # 实例之间无先后；实例内部 0~3 顺序固定（契约B，见 Armor.msg）
