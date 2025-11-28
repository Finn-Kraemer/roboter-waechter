from launch import LaunchDescription
from launch.actions import IncludeLaunchDescription, ExecuteProcess
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.actions import TimerAction
from launch_ros.actions import Node
import os

# Launchfile für startenden Roboter (also mit automatischem setzen von goal-Pose direkt nach dem Start vom nav2 / nach 40sec)
def generate_launch_description():
    # Pfad zur bringup launch
    nav2_launch_file = '/opt/ros/humble/share/nav2_bringup/launch/bringup_launch.py'

    return LaunchDescription([
        # static_transform_publisher (map -> odom), um tf-Frame map für nav2 zu erstellen
        TimerAction( # Möglichkeit um Kommandos zu verzögern, vor allem wichtig für richtige Reihenfolge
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
        # Nav2 starten mit eigener Karte und unserer eigenen nav2_params file (für Roboter, der zuerst losfährt)
        TimerAction(
            period=2.0,
            actions=[
                IncludeLaunchDescription(
                    PythonLaunchDescriptionSource(nav2_launch_file),
                    launch_arguments={
                        'use_sim_time': 'false',
                        'map': './src/wachrobots/maps/map.yaml',
                        'params_file': './src/wachrobots/config/nav2_params1.yaml'
                    }.items()
                )
            ]
        ),
	    # goalPose an Roboter / Nav2 senden nach 40sec für genug Startzeit von Nav2 (im Durchschnitt 30sec)
        TimerAction(
            period=40.0,
            actions=[
		        Node(
                    package='wachrobots',
                    executable='goalPose1',
                    name='goalPose1',
                    output='screen'
                )
            ]
        )
    ])

