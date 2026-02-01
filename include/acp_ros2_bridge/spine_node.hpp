#ifndef ACP_ROS2_BRIDGE__SPINE_NODE_HPP_
#define ACP_ROS2_BRIDGE__SPINE_NODE_HPP_

#include "rclcpp/rclcpp.hpp"
#include "rclcpp_lifecycle/lifecycle_node.hpp"
#include "acp_ros2_bridge/msg/acp_command.hpp"
#include "acp_ros2_bridge/msg/system_status.hpp"

namespace acp_bridge {

class SpineNode : public rclcpp_lifecycle::LifecycleNode {
public:
  // [수정 포인트 1] 생성자 시그니처 단순화
  explicit SpineNode(const std::string & node_name, const rclcpp::NodeOptions & options = rclcpp::NodeOptions());

  // [수정 포인트 2] 리턴 타입을 최신 표준(CallbackReturn)으로 변경
  using CallbackReturn = rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn;

  CallbackReturn on_configure(const rclcpp_lifecycle::State & state) override;
  CallbackReturn on_activate(const rclcpp_lifecycle::State & state) override;
  CallbackReturn on_deactivate(const rclcpp_lifecycle::State & state) override;
  CallbackReturn on_cleanup(const rclcpp_lifecycle::State & state) override;

  // (아래는 기존과 동일)
private:
  void command_callback(const acp_ros2_bridge::msg::ACPCommand::SharedPtr msg);
  void publish_status();

  rclcpp::Subscription<acp_ros2_bridge::msg::ACPCommand>::SharedPtr command_sub_;
  rclcpp_lifecycle::LifecyclePublisher<acp_ros2_bridge::msg::SystemStatus>::SharedPtr status_pub_;
  rclcpp::TimerBase::SharedPtr timer_;

  const double MIN_RELIABILITY = 0.7;
};

} // namespace acp_bridge

#endif // ACP_ROS2_BRIDGE__SPINE_NODE_HPP_