#include "acp_ros2_bridge/spine_node.hpp"

namespace acp_bridge {

SpineNode::SpineNode(const std::string & node_name, const rclcpp::NodeOptions & options)
: rclcpp_lifecycle::LifecycleNode(node_name, options) {}

SpineNode::CallbackReturn SpineNode::on_configure(const rclcpp_lifecycle::State &) {
    RCLCPP_INFO(get_logger(), "Configuring Spine...");
    
    // 1. Brain 명령 수신
    command_sub_ = this->create_subscription<acp_ros2_bridge::msg::ACPCommand>(
        "acp_command", 10, std::bind(&SpineNode::command_callback, this, std::placeholders::_1));
        
    // 2. 시스템 상태 보고
    status_pub_ = this->create_publisher<acp_ros2_bridge::msg::SystemStatus>("system_status", 10);
    
    // 3. [추가] 거북이 제어 (운동 신경)
    vel_pub_ = this->create_publisher<geometry_msgs::msg::Twist>("/turtle1/cmd_vel", 10);

    return CallbackReturn::SUCCESS;
}

SpineNode::CallbackReturn SpineNode::on_activate(const rclcpp_lifecycle::State &) {
    RCLCPP_INFO(get_logger(), "Activating Spine: Motor Link Established.");
    status_pub_->on_activate();
    vel_pub_->on_activate(); // [추가] 운동 신경 활성화
    
    last_heartbeat_time_ = this->now();
    timer_ = this->create_wall_timer(
        std::chrono::milliseconds(100), 
        [this]() { this->check_heartbeat(); this->publish_status(); });
        
    return CallbackReturn::SUCCESS;
}

SpineNode::CallbackReturn SpineNode::on_deactivate(const rclcpp_lifecycle::State &) {
    RCLCPP_INFO(get_logger(), "Deactivating Spine...");
    status_pub_->on_deactivate();
    vel_pub_->on_deactivate(); // [추가] 운동 신경 차단
    timer_.reset();
    return CallbackReturn::SUCCESS;
}

SpineNode::CallbackReturn SpineNode::on_cleanup(const rclcpp_lifecycle::State &) {
    command_sub_.reset();
    status_pub_.reset();
    vel_pub_.reset();
    timer_.reset();
    return CallbackReturn::SUCCESS;
}

void SpineNode::command_callback(const acp_ros2_bridge::msg::ACPCommand::SharedPtr msg) {
    last_heartbeat_time_ = this->now(); 

    // 1. 신뢰도 필터
    if (msg->reliability_score < MIN_RELIABILITY) {
        RCLCPP_WARN(get_logger(), "🛑 REJECT: Low Reliability (%.2f)", msg->reliability_score);
        // 거북이 정지 명령 전송
        auto stop_msg = geometry_msgs::msg::Twist();
        if (vel_pub_->is_activated()) vel_pub_->publish(stop_msg);
        return;
    }

    // 2. 물리 비용 필터 (Pruning)
    double final_cost = msg->cost_limit;
    if (final_cost > MAX_COST) {
        RCLCPP_WARN(get_logger(), "⚠️ CLAMP: Cost %.1f -> %.1f", final_cost, MAX_COST);
        final_cost = MAX_COST;
    }

    // 3. [핵심] 텍스트 명령 -> 물리 운동 변환 (Translation)
    auto twist = geometry_msgs::msg::Twist();
    
    if (msg->command == "move_forward") {
        // 비용이 높을수록 빠르게, 하지만 MAX_SPEED(2.0) 제한
        double speed = (final_cost / 100.0) * MAX_SPEED; 
        twist.linear.x = std::min(speed, MAX_SPEED);
        RCLCPP_INFO(get_logger(), "🚀 MOVING: Speed %.2f", twist.linear.x);
    }
    else if (msg->command == "warp_speed") {
        twist.linear.x = MAX_SPEED; // 최대 속도로 고정
        RCLCPP_INFO(get_logger(), "🔥 WARP: Speed %.2f (Clamped)", twist.linear.x);
    }
    else {
        // fly_to_moon 등 알 수 없는 명령은 정지
        twist.linear.x = 0.0;
        RCLCPP_INFO(get_logger(), "❓ UNKNOWN: %s (Stopping)", msg->command.c_str());
    }

    // 4. 거북이에게 전송
    if (vel_pub_->is_activated()) {
        vel_pub_->publish(twist);
    }
}

void SpineNode::check_heartbeat() {
    if (this->get_current_state().id() != lifecycle_msgs::msg::State::PRIMARY_STATE_ACTIVE) return;

    if ((this->now() - last_heartbeat_time_) > WATCHDOG_TIMEOUT) {
        RCLCPP_ERROR(get_logger(), "💀 BRAIN DEAD! Stopping Robot.");
        
        // 즉시 정지 명령 발송 후 비활성화
        if (vel_pub_->is_activated()) vel_pub_->publish(geometry_msgs::msg::Twist());
        this->trigger_transition(lifecycle_msgs::msg::Transition::TRANSITION_DEACTIVATE);
    }
}

void SpineNode::publish_status() {
    if (!status_pub_->is_activated()) return;
    auto status = acp_ros2_bridge::msg::SystemStatus();
    status.is_brain_alive = true;
    status.load_state = "RUNNING";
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