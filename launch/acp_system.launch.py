from launch import LaunchDescription
from launch_ros.actions import Node, LifecycleNode
from launch.actions import TimerAction, ExecuteProcess

def generate_launch_description():
    # 1. 척수 노드 (Lifecycle)
    spine_node = LifecycleNode(
        package='acp_ros2_bridge',
        executable='spine_node',
        name='spine_node',
        namespace='',
        output='screen'
    )

    # 2. [수정] 척수 구성 (Configure) - 시작 2초 후
    configure_spine = TimerAction(
        period=2.0,
        actions=[
            ExecuteProcess(
                cmd=['ros2', 'lifecycle', 'set', '/spine_node', 'configure'], 
                output='screen'
            ),
        ]
    )

    # 3. [수정] 척수 활성화 (Activate) - 시작 4초 후 (안전하게 2초 간격 둠)
    activate_spine = TimerAction(
        period=4.0,
        actions=[
            ExecuteProcess(
                cmd=['ros2', 'lifecycle', 'set', '/spine_node', 'activate'], 
                output='screen'
            ),
        ]
    )

    # 4. 뇌 노드 (Python)
    brain_node = Node(
        package='acp_ros2_bridge',
        executable='brain_node.py',
        name='brain_node',
        output='screen'
    )

    return LaunchDescription([
        spine_node,
        configure_spine, # 순차적 실행을 위해 분리
        activate_spine,
        brain_node
    ])