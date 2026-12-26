#!/usr/bin/env python3
"""用已知位姿合成目标板图像，批量验证离线 PnP 的距离与姿态精度。

依赖：python3-opencv、numpy。脚本用提供的 target.png 和 camera.yml 生成
带镜头畸变的合成场景，再调用编译好的 offline_target_pose 输出结果。

示例（在培训仓库根目录执行）：
  python3 src/target_board_pose/test/synthetic_validate.py \
    --target target_board/target.png \
    --camera config/camera.yml \
    --exe install/target_board_pose/lib/target_board_pose/offline_target_pose
"""

from __future__ import annotations

import argparse
import math
import subprocess
import tempfile
from pathlib import Path

import cv2
import numpy as np

PAGE_SIZE_M = 0.200  # target.png 是 2362 px @ 300 dpi = 200 mm 正方形整页


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument('--target', default='target_board/target.png')
    parser.add_argument('--camera', default='config/camera.yml')
    parser.add_argument(
        '--exe',
        default='install/target_board_pose/lib/target_board_pose/offline_target_pose')
    parser.add_argument('--backgrounds', default='white,dark,noise')
    parser.add_argument('--distances', default='0.8,1.5,2.5')
    parser.add_argument(
        '--rolls', default='0',
        help='逗号分隔的滚转角；负数请写成 --rolls=-30,0,30')
    parser.add_argument('--blur', type=float, default=0.0,
                        help='额外高斯模糊核大小，0 表示不模糊')
    parser.add_argument('--noise', type=float, default=2.0)
    parser.add_argument('--keep-images', default='')
    return parser.parse_args()


def load_camera(path: str):
    fs = cv2.FileStorage(path, cv2.FILE_STORAGE_READ)
    if not fs.isOpened():
        raise RuntimeError(f'无法打开 {path}')
    camera_matrix = fs.getNode('camera_matrix').mat()
    distortion = fs.getNode('distortion_coefficients').mat().reshape(-1)
    width = int(fs.getNode('image_width').real())
    height = int(fs.getNode('image_height').real())
    fs.release()
    return camera_matrix, distortion, width, height


def rotation_from_angles(yaw: float, pitch: float, roll: float) -> np.ndarray:
    ry = cv2.Rodrigues(np.array([0.0, yaw, 0.0], np.float64))[0]
    rx = cv2.Rodrigues(np.array([pitch, 0.0, 0.0], np.float64))[0]
    rz = cv2.Rodrigues(np.array([0.0, 0.0, roll], np.float64))[0]
    return rz @ rx @ ry


def make_background(mode: str, width: int, height: int) -> np.ndarray:
    if mode == 'white':
        return np.full((height, width, 3), 245, np.uint8)
    if mode == 'gray':
        return np.full((height, width, 3), 120, np.uint8)
    if mode == 'dark':
        return np.full((height, width, 3), 35, np.uint8)
    if mode == 'noise':
        return np.random.default_rng(0).integers(
            60, 200, (height, width, 3), dtype=np.uint8)
    if mode == 'checker':
        image = np.zeros((height, width, 3), np.uint8)
        for y in range(0, height, 80):
            for x in range(0, width, 80):
                image[y:y + 80, x:x + 80] = (
                    200 if (x // 80 + y // 80) % 2 == 0 else 60)
        return image
    raise ValueError(f'未知背景: {mode}')


def build_undistort_map(camera_matrix: np.ndarray,
                        distortion: np.ndarray,
                        width: int,
                        height: int):
    yy, xx = np.mgrid[0:height, 0:width]
    points = np.stack([xx.ravel(), yy.ravel()], axis=-1).astype(
        np.float32).reshape(-1, 1, 2)
    # 输入的是畸变图像像素，输出是理想像素；正好用于把理想图“变畸变”。
    ideal = cv2.undistortPoints(points, camera_matrix, distortion,
                                P=camera_matrix)
    map_x = ideal[:, 0, 0].reshape(height, width).astype(np.float32)
    map_y = ideal[:, 0, 1].reshape(height, width).astype(np.float32)
    return map_x, map_y


def render(board: np.ndarray,
           rotation: np.ndarray,
           translation: np.ndarray,
           camera_matrix: np.ndarray,
           distortion: np.ndarray,
           background: str,
           map_x: np.ndarray,
           map_y: np.ndarray,
           noise: float,
           blur: float):
    board_height, board_width = board.shape[:2]
    width = map_x.shape[1]
    height = map_x.shape[0]

    source = np.float32([[0, 0], [board_width, 0],
                         [board_width, board_height],
                         [0, board_height]])
    object_points = np.float32([
        [-PAGE_SIZE_M / 2, -PAGE_SIZE_M / 2, 0],
        [PAGE_SIZE_M / 2, -PAGE_SIZE_M / 2, 0],
        [PAGE_SIZE_M / 2, PAGE_SIZE_M / 2, 0],
        [-PAGE_SIZE_M / 2, PAGE_SIZE_M / 2, 0],
    ])
    projected, _ = cv2.projectPoints(
        object_points, cv2.Rodrigues(rotation)[0],
        translation.reshape(3, 1), camera_matrix, np.zeros(5))
    destination = projected.reshape(-1, 2).astype(np.float32)
    homography = cv2.getPerspectiveTransform(source, destination)

    warped = cv2.warpPerspective(
        board, homography, (width, height), flags=cv2.INTER_LINEAR,
        borderMode=cv2.BORDER_CONSTANT, borderValue=(0, 0, 0))
    mask = cv2.warpPerspective(
        np.full((board_height, board_width), 255, np.uint8), homography,
        (width, height), flags=cv2.INTER_NEAREST)
    image = make_background(background, width, height)
    image[mask > 0] = warped[mask > 0]

    if np.any(distortion != 0):
        image = cv2.remap(image, map_x, map_y, cv2.INTER_LINEAR,
                          borderMode=cv2.BORDER_CONSTANT, borderValue=(0, 0, 0))
    if blur > 0:
        kernel = int(round(blur))
        if kernel % 2 == 0:
            kernel += 1
        image = cv2.GaussianBlur(image, (kernel, kernel), 0)
    if noise > 0:
        rng = np.random.default_rng(1)
        image = np.clip(image.astype(np.float32) +
                        rng.normal(0, noise, image.shape), 0, 255).astype(
                            np.uint8)
    return image


def parse_output(text: str) -> dict:
    result = {}
    for line in text.splitlines():
        if '=' not in line:
            continue
        key, value = line.split('=', 1)
        result[key.strip()] = value.strip()
    return result


def rotation_angle_deg(a: np.ndarray, b: np.ndarray) -> float:
    relative = a.T @ b
    trace = (np.trace(relative) - 1.0) * 0.5
    return math.degrees(math.acos(max(-1.0, min(1.0, trace))))


def main() -> int:
    args = parse_args()
    board = cv2.imread(args.target, cv2.IMREAD_COLOR)
    if board is None:
        raise RuntimeError(f'无法读取目标板图片: {args.target}')
    camera_matrix, distortion, width, height = load_camera(args.camera)
    map_x, map_y = build_undistort_map(camera_matrix, distortion, width,
                                       height)
    backgrounds = [item for item in args.backgrounds.split(',') if item]
    distances = [float(item) for item in args.distances.split(',')]
    rolls = [float(item) for item in args.rolls.split(',')]

    output_dir = Path(tempfile.mkdtemp(prefix='target_board_validate_'))
    if args.keep_images:
        output_dir = Path(args.keep_images)
        output_dir.mkdir(parents=True, exist_ok=True)

    rows = []
    failures = []
    for background in backgrounds:
        for distance in distances:
            for yaw_deg in (-30, 0, 30):
                for pitch_deg in (-30, 0, 30):
                    for roll_deg in rolls:
                        rotation = rotation_from_angles(
                            math.radians(yaw_deg), math.radians(pitch_deg),
                            math.radians(roll_deg))
                        translation = np.array([0.0, 0.0, distance])
                        image = render(board, rotation, translation,
                                       camera_matrix, distortion, background,
                                       map_x, map_y, args.noise, args.blur)
                        image_path = output_dir / (
                            f'{background}_{distance:.2f}_{yaw_deg}_{pitch_deg}_'
                            f'roll{roll_deg}.png')
                        cv2.imwrite(str(image_path), image)
                        result = subprocess.run(
                            [args.exe, str(image_path), '--camera',
                             args.camera],
                            capture_output=True, text=True)
                        parsed = parse_output(result.stdout)
                        if result.returncode != 0 or \
                                parsed.get('found') != '1' or \
                                parsed.get('pose_valid') != '1':
                            failures.append(
                                (background, distance, yaw_deg, pitch_deg,
                                 roll_deg, result.returncode,
                                 result.stderr[-200:]))
                            continue
                        tvec = np.array([
                            float(item) for item in parsed['tvec'].split(',')
                        ])
                        rvec = np.array([
                            float(item) for item in parsed['rvec'].split(',')
                        ])
                        rotation_est = cv2.Rodrigues(rvec)[0]
                        distance_error = abs(
                            np.linalg.norm(tvec) - distance) / distance
                        translation_error = np.linalg.norm(
                            tvec - translation)
                        normal_error = math.degrees(math.acos(
                            max(-1.0, min(1.0, np.dot(
                                rotation[:, 2], rotation_est[:, 2])))))
                        axes_error = min(
                            rotation_angle_deg(
                                rotation_est,
                                rotation @ cv2.Rodrigues(
                                    np.array([0, 0, k * math.pi / 2],
                                             np.float64))[0])
                            for k in range(4))
                        rows.append((background, distance, yaw_deg, pitch_deg,
                                     roll_deg, distance_error,
                                     translation_error, normal_error,
                                     axes_error,
                                     float(parsed['reproj_rms_px'])))

    if rows:
        distance_errors = np.array([row[5] for row in rows])
        translation_errors = np.array([row[6] for row in rows])
        normal_errors = np.array([row[7] for row in rows])
        axes_errors = np.array([row[8] for row in rows])
        reproj_errors = np.array([row[9] for row in rows])
        print(f'cases={len(rows) + len(failures)} valid={len(rows)} '
              f'failed={len(failures)}')
        print(f'distance_rel_error: mean={distance_errors.mean():.4%} '
              f'max={distance_errors.max():.4%}')
        print(f'translation_error_m: mean={translation_errors.mean():.4f} '
              f'max={translation_errors.max():.4f}')
        print(f'normal_error_deg: mean={normal_errors.mean():.3f} '
              f'max={normal_errors.max():.3f}')
        print(f'axes_error_deg_mod90: mean={axes_errors.mean():.3f} '
              f'max={axes_errors.max():.3f}')
        print(f'reproj_rms_px: mean={reproj_errors.mean():.3f} '
              f'max={reproj_errors.max():.3f}')
        print('worst distance errors:')
        for row in sorted(rows, key=lambda item: item[5], reverse=True)[:5]:
            print(' ', row[:9])
    if failures:
        print('failures:')
        for failure in failures:
            print(' ', failure)
    if args.keep_images:
        print(f'images: {output_dir}')
    return 0 if not failures else 1


if __name__ == '__main__':
    raise SystemExit(main())
