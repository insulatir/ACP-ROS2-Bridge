from launch import LaunchDescription
from launch_ros.actions import Node, LifecycleNode
from launch.actions import TimerAction, ExecuteProcess

def generate_launch_description():
    # 1. 거북이 시뮬레이터 (무대 설치)
    turtlesim = Node(
        package='turtlesim',
        executable='turtlesim_node',
        name='turtlesim',
        output='screen'
    )

    # 2. [순서 변경] 뇌 노드 먼저 실행 (미리 떠들게 둠)
    brain_node = Node(
        package='acp_ros2_bridge',
        executable='brain_node.py',
        name='brain_node',
        output='screen'
    )

    # 3. 척수 노드 실행 (아직 Unconfigured)
    spine_node = LifecycleNode(
        package='acp_ros2_bridge',
        executable='spine_node',
        name='spine_node',
        namespace='',
        output='screen'
    )

    # 4. 척수 구성 (Configure) - 시작 3초 후 (뇌가 부팅될 시간 벌기)
    configure_spine = TimerAction(
        period=3.0,
        actions=[ExecuteProcess(cmd=['ros2', 'lifecycle', 'set', '/spine_node', 'configure'], output='screen')]
    )

    # 5. 척수 활성화 (Activate) - 시작 5초 후
    # 이때는 이미 뇌가 0.1초마다 데이터를 쏘고 있으므로 Watchdog에 걸리지 않음!
    activate_spine = TimerAction(
        period=5.0,
        actions=[ExecuteProcess(cmd=['ros2', 'lifecycle', 'set', '/spine_node', 'activate'], output='screen')]
    )

    return LaunchDescription([
        turtlesim,
        brain_node,     # 뇌 먼저!
        spine_node,
        configure_spine,
        activate_spine
    ])