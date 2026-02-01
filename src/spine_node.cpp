#include "acp_ros2_bridge/spine_node.hpp"

namespace acp_bridge {

// [수정 포인트 1] 생성자에서 부모 클래스(LifecycleNode) 호출 시그니처 수정
SpineNode::SpineNode(const std::string & node_name, const rclcpp::NodeOptions & options)
: rclcpp_lifecycle::LifecycleNode(node_name, options) {}

// [수정 포인트 2] 리턴 타입 및 리턴 값 변경 (rcl_lifecycle_... -> CallbackReturn::SUCCESS)
SpineNode::CallbackReturn SpineNode::on_configure(const rclcpp_lifecycle::State &) {
  RCLCPP_INFO(get_logger(), "Configuring ACP Spine Node...");
  
  command_sub_ = this->create_subscription<acp_ros2_bridge::msg::ACPCommand>(
    "acp_command", 10, std::bind(&SpineNode::command_callback, this, std::placeholders::_1));
    
  status_pub_ = this->create_publisher<acp_ros2_bridge::msg::SystemStatus>("system_status", 10);
  
  timer_ = this->create_wall_timer(
    std::chrono::seconds(1), std::bind(&SpineNode::publish_status, this));

  return CallbackReturn::SUCCESS;
}

SpineNode::CallbackReturn SpineNode::on_activate(const rclcpp_lifecycle::State &) {
  RCLCPP_INFO(get_logger(), "Activating Spine: Safety Filter Online.");
  status_pub_->on_activate();
  return CallbackReturn::SUCCESS;
}

SpineNode::CallbackReturn SpineNode::on_deactivate(const rclcpp_lifecycle::State &) {
  RCLCPP_INFO(get_logger(), "Deactivating Spine...");
  status_pub_->on_deactivate();
  return CallbackReturn::SUCCESS;
}

SpineNode::CallbackReturn SpineNode::on_cleanup(const rclcpp_lifecycle::State &) {
  RCLCPP_INFO(get_logger(), "Cleaning up Spine...");
  // 여기서 타이머나 퍼블리셔를 리셋할 수 있습니다.
  return CallbackReturn::SUCCESS;
}

void SpineNode::command_callback(const acp_ros2_bridge::msg::ACPCommand::SharedPtr msg) {
  // ACP 비용 보존 및 신뢰도 필터링 로직
  if (msg->reliability_score < MIN_RELIABILITY) {
    RCLCPP_WARN(get_logger(), "Command Rejected: Low Reliability (%.2f)", msg->reliability_score);
    return;
  }
  RCLCPP_INFO(get_logger(), "Executing Command: %s (Cost: %.2f)", msg->command.c_str(), msg->cost_limit);
}

void SpineNode::publish_status() {
  auto status = acp_ros2_bridge::msg::SystemStatus();
  status.is_brain_alive = true;
  status.load_state = "OPTIMAL";
  status_pub_->publish(status);
}

} // namespace acp_bridge

int main(int argc, char ** argv) {
  rclcpp::init(argc, argv);
  rclcpp::NodeOptions options;
  auto node = std::make_shared<acp_bridge::SpineNode>("spine_node", options);
  rclcpp::spin(node->get_node_base_interface());
  rclcpp::shutdown();
  return 0;
}