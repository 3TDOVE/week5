# 标定结果目录

本目录中的 `camera.yml` 和 `calibration_report.txt` 由真实相机标定生成，**不要手工填写**。

生成命令见仓库根目录 `README.md` 的 §11.3 / §11.8：

```bash
ros2 run camera_calib_tool calibrate_camera \
  --images ~/calibration/images3 \
  --holdout ~/calibration/holdout \
  --output ~/armor_ws/config/camera.yml \
  --report ~/armor_ws/config/calibration_report.txt \
  --reproj-dir ~/armor_ws/config/reproj
```

`camera.yml` 至少包含：

- `image_width` / `image_height`（与检测节点转正后的图像一致）；
- `camera_matrix`（3×3 内参 K）；
- `distortion_coefficients`（plumb_bob 五系数 D）；
- `board`（9×6 内角点、25 mm）；
- `calibration`（逐图标定 RMS、采集范围）；
- `holdout`（至少 3 张留出图的逐图重投影误差）。

本目录已放入本机真实标定生成的 `camera.yml`、`calibration_report.txt`，
留出图对照图在 `reproj/`；`config/README.md` 只是说明，不是标定结果。
