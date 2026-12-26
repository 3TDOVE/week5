"""门槛考核目标板位姿节点启动文件。

用法：
  ros2 launch target_board_pose target_pose.launch.py
  ros2 launch target_board_pose target_pose.launch.py \
      camera_yml:=/path/to/camera.yml image_rotate:=1
  ros2 launch target_board_pose target_pose.launch.py \
      image_topic:=/camera/image_raw publish_debug_image:=false
"""

from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.actions import Node
from launch_ros.parameter_descriptions import ParameterValue
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    params_file = PathJoinSubstitution(
        [FindPackageShare('target_board_pose'), 'config', 'target_pose.yaml'])

    arguments = [
        DeclareLaunchArgument(
            'camera_yml',
            default_value='~/armor_ws/config/camera.yml',
            description='相机标定文件 camera.yml'),
        DeclareLaunchArgument(
            'image_topic',
            default_value='camera/image_raw',
            description='输入图像话题'),
        DeclareLaunchArgument(
            'image_rotate',
            default_value='1',
            description='图像旋转 0/1/2/3'),
        DeclareLaunchArgument(
            'publish_debug_image',
            default_value='true',
            description='是否发布带检测框和坐标轴的调试图'),
    ]

    return LaunchDescription(arguments + [
        Node(
            package='target_board_pose',
            executable='target_pose_node',
            name='target_pose_node',
            output='screen',
            parameters=[
                params_file,
                {
                    'camera_yml': LaunchConfiguration('camera_yml'),
                    'image_topic': LaunchConfiguration('image_topic'),
                    'image_rotate': ParameterValue(
                        LaunchConfiguration('image_rotate'), value_type=int),
                    'publish_debug_image': ParameterValue(
                        LaunchConfiguration('publish_debug_image'),
                        value_type=bool),
                },
            ],
        )
    ])
