from launch import LaunchDescription
from launch.actions import IncludeLaunchDescription, ExecuteProcess
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.actions import TimerAction
from launch_ros.actions import Node
import os

# Launchfile für wartenden Roboter (also ohne goalPose, die bekommt er nur wenn Access Denied wird und er zur Polizei fährt)
def generate_launch_description():
	# Pfad zur bringup launch
    nav2_launch_file = '/opt/ros/humble/share/nav2_bringup/launch/bringup_launch.py'

    return LaunchDescription([
        # static_transform_publisher (map -> odom), um tf-Frame map für nav2 zu erstellen
        TimerAction(
            period=1.0,
            actions=[
				ExecuteProcess(
					cmd=[
						'ros2', 'run', 'tf2_ros', 'static_transform_publisher',
						'0', '0', '0', '0', '0', '0', 'map', 'odom'
					],
					output='screen'
				)
			]
		),
        # Nav2 starten mit eigener Karte und unserer eigenen nav2_params file (für Roboter, der potentiell zur Poilzei fährt)
        TimerAction(
            period=2.0,
            actions=[
				IncludeLaunchDescription(
					PythonLaunchDescriptionSource(nav2_launch_file),
					launch_arguments={
						'use_sim_time': 'false',
						'map': './src/wachrobots/maps/map.yaml',
						'params_file': './src/wachrobots/config/nav2_params2.yaml'
					}.items()
				)
			]
		)
    ])

