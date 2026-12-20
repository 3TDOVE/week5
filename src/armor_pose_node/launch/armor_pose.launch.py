"""第四讲（上）位姿节点启动文件。

用法：
  ros2 launch armor_pose_node armor_pose.launch.py
  ros2 launch armor_pose_node armor_pose.launch.py camera_yml:=/path/to/camera.yml
  ros2 launch armor_pose_node armor_pose.launch.py armor_width_m:=0.135 armor_height_m:=0.055
"""

from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.actions import Node
from launch_ros.parameter_descriptions import ParameterValue
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    params_file = PathJoinSubstitution(
        [FindPackageShare('armor_pose_node'), 'config', 'pose.yaml'])

    arguments = [
        DeclareLaunchArgument(
            'camera_yml',
            default_value='~/armor_ws/config/camera.yml',
            description='相机标定文件 camera.yml'),
        DeclareLaunchArgument(
            'armor_width_m', default_value='0.135',
            description='两灯条中心线间距，单位 m'),
        DeclareLaunchArgument(
            'armor_height_m', default_value='0.055',
            description='单根灯条长度，单位 m'),
        DeclareLaunchArgument(
            'log_pose', default_value='true',
            description='是否逐帧打印位姿'),
    ]

    return LaunchDescription(arguments + [
        Node(
            package='armor_pose_node',
            executable='pose_node',
            name='armor_pose_node',
            output='screen',
            parameters=[
                params_file,
                {
                    'camera_yml': LaunchConfiguration('camera_yml'),
                    'armor_width_m': ParameterValue(
                        LaunchConfiguration('armor_width_m'), value_type=float),
                    'armor_height_m': ParameterValue(
                        LaunchConfiguration('armor_height_m'), value_type=float),
                    'log_pose': ParameterValue(
                        LaunchConfiguration('log_pose'), value_type=bool),
                },
            ],
        )
    ])
