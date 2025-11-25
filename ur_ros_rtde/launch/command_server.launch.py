from launch import LaunchDescription
from launch_ros.actions import Node
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration

def generate_launch_description():

    ip_arg = DeclareLaunchArgument(
        "robot_ip", 
        default_value="172.17.0.2", # Valor por defecto si no se le pasa nada
        description="IP address of the UR robot"
    )
    
    ######################
    #### CHANGE HERE #####
    
    command_server_params = {
        "robot_ip": LaunchConfiguration("robot_ip"), # robot ip 172.17.0.2 192.168.1.12
        "command_server.plugins_blacklist": [
            "SgGrip",
            "SgRelease",
            "SgGetWidth"
        ]
    }

    ######################
    #### DO NOT TOUCH ####

    nodes = []

    nodes.append(
        Node(
            package="ur_ros_rtde",
            executable="command_server",
            namespace="ur_ros_rtde",
            output="screen",
            parameters=[
                command_server_params,
            ],
        )
    )

    return LaunchDescription([ip_arg] + nodes)
