#!/usr/bin/env bash
# 一键启动：相机节点 + 目标板位姿节点
# 用法：
#   bash run_target_pose.sh hikvision
#   bash run_target_pose.sh mindvision

set -e

MODE="${1:-hikvision}"
source /opt/ros/jazzy/setup.bash
source /home/dove/ros2_cam_ws/install/setup.bash
source /home/dove/armor_ws/install/setup.bash

case "$MODE" in
  hikvision|hik)
    CAMERA_TYPE=hikvision
    CAM_NODE=camera_hikvision
    IMAGE_TOPIC=/camera/image_raw
    CAMERA_YML=/home/dove/armor_ws/config/camera.yml
    IMAGE_ROTATE=1
    HIK_USB=$(lsusb 2>/dev/null | grep -i -E 'MV-CA013|MV-CS016' || true)
    HIK_COUNT=$(printf '%s\n' "$HIK_USB" | grep -c . || true)
    if [ "${HIK_COUNT:-0}" -gt 1 ]; then
      echo "检测到多台海康相机（MV-CA013/MV-CS016），请只接一台再运行。"
      echo "$HIK_USB"
      exit 1
    fi
    if echo "$HIK_USB" | grep -qi 'MV-CS016'; then
      CAMERA_YML=/home/dove/armor_ws/config/camera_hikvision_mvcs016.yml
      echo "检测到海康 MV-CS016-10UC，使用 1080x1440 旧标定。"
    elif echo "$HIK_USB" | grep -qi 'MV-CA013'; then
      CAMERA_YML=/home/dove/armor_ws/config/camera.yml
      echo "检测到海康 MV-CA013-21UC，使用 1280x1024 新标定。"
    else
      echo "警告：没有从 lsusb 识别到 MV-CA013/MV-CS016，仍按当前 camera.yml 启动。"
    fi
    ;;
  mindvision|mind)
    CAMERA_TYPE=mindvision
    CAM_NODE=camera_mindvision
    IMAGE_TOPIC=/camera/mindvision/image_raw
    CAMERA_YML=/home/dove/armor_ws/config/camera_mindvision.yml
    IMAGE_ROTATE=0
    ;;
  *)
    echo "用法: bash run_target_pose.sh hikvision|mindvision"
    exit 2
    ;;
esac

echo "== 目标板启动: ${MODE} =="
echo "标定文件: ${CAMERA_YML}"
echo "图像话题: ${IMAGE_TOPIC}, image_rotate=${IMAGE_ROTATE}"
echo "先按 Ctrl-C 结束，脚本会同时停掉相机节点。"
echo

ros2 run camera_publisher camera_node --ros-args \
  -r __node:=$CAM_NODE \
  -p camera_type:=$CAMERA_TYPE \
  -p topic:=$IMAGE_TOPIC \
  -p frame_id:=camera_optical_frame \
  -p auto_exposure:=true \
  -p auto_gain:=true &
CAM_PID=$!

cleanup() {
  kill "$CAM_PID" 2>/dev/null || true
  wait "$CAM_PID" 2>/dev/null || true
}
trap cleanup EXIT INT TERM

sleep 2

ros2 launch target_board_pose target_pose.launch.py \
  camera_yml:=$CAMERA_YML \
  image_topic:=$IMAGE_TOPIC \
  image_rotate:=$IMAGE_ROTATE
