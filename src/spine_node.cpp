#include "acp_ros2_bridge/spine_node.hpp"

namespace acp_bridge {

SpineNode::SpineNode(const std::string & node_name, const rclcpp::NodeOptions & options)
: rclcpp_lifecycle::LifecycleNode(node_name, options) {}

SpineNode::CallbackReturn SpineNode::on_configure(const rclcpp_lifecycle::State &) {
    RCLCPP_INFO(get_logger(), "Configuring ACP Spine Node...");
    
    // 1. 구독자 생성
    command_sub_ = this->create_subscription<acp_ros2_bridge::msg::ACPCommand>(
        "acp_command", 10, std::bind(&SpineNode::command_callback, this, std::placeholders::_1));
        
    // 2. 발행자 생성 (아직 활성화 안 됨)
    status_pub_ = this->create_publisher<acp_ros2_bridge::msg::SystemStatus>("system_status", 10);
    
    // *주의: 여기서 타이머를 만들지 않습니다. 활성화될 때 만듭니다.*

    return CallbackReturn::SUCCESS;
}

SpineNode::CallbackReturn SpineNode::on_activate(const rclcpp_lifecycle::State &) {
    RCLCPP_INFO(get_logger(), "Activating Spine: Safety Filter Online.");
    
    // 1. 발행자 활성화 (필수)
    status_pub_->on_activate();
    
    // 2. 생존 신고 시간 초기화
    last_heartbeat_time_ = this->now();
    
    // 3. 통합 타이머 시작 (0.1초 주기)
    // - 이 타이머 안에서 '감시(Watchdog)'와 '상태 보고(Status)'를 모두 수행합니다.
    timer_ = this->create_wall_timer(
        std::chrono::milliseconds(100), 
        [this]() {
            this->check_heartbeat();
            this->publish_status();
        }
    );
        
    return CallbackReturn::SUCCESS;
}

SpineNode::CallbackReturn SpineNode::on_deactivate(const rclcpp_lifecycle::State &) {
    RCLCPP_INFO(get_logger(), "Deactivating Spine...");
    
    // 1. 발행자 비활성화
    status_pub_->on_deactivate();
    
    // 2. 타이머 파괴 (리소스 회수)
    timer_.reset();
    
    return CallbackReturn::SUCCESS;
}

SpineNode::CallbackReturn SpineNode::on_cleanup(const rclcpp_lifecycle::State &) {
    RCLCPP_INFO(get_logger(), "Cleaning up Spine...");
    
    // 모든 포인터 초기화
    command_sub_.reset();
    status_pub_.reset();
    timer_.reset();
    
    return CallbackReturn::SUCCESS;
}

void SpineNode::command_callback(const acp_ros2_bridge::msg::ACPCommand::SharedPtr msg) {
    // 1. 생존 신고 갱신 (뇌가 살아있음!)
    last_heartbeat_time_ = this->now(); 

    // 2. 신뢰도 필터
    if (msg->reliability_score < MIN_RELIABILITY) {
        RCLCPP_WARN(get_logger(), "⚠️ [Reliability Filter] Rejected: Score %.2f < %.2f", 
                    msg->reliability_score, MIN_RELIABILITY);
        return;
    }

    // 3. 물리적 비용 필터 (Pruning)
    double final_cost = msg->cost_limit;
    if (final_cost > MAX_COST) {
        RCLCPP_WARN(get_logger(), "✂️ [Cost Filter] Cost too high! Pruning %.2f -> %.2f", 
                    final_cost, MAX_COST);
        final_cost = MAX_COST;
    }

    // 4. 실행 로직 (모터 제어 등)
    RCLCPP_INFO(get_logger(), "✅ [Execution] Cmd: %s | Final Cost: %.2f", 
                msg->command.c_str(), final_cost);
}

void SpineNode::check_heartbeat() {
    // 현재 상태가 'ACTIVE'가 아니면 검사하지 않음
    if (this->get_current_state().id() != lifecycle_msgs::msg::State::PRIMARY_STATE_ACTIVE) {
        return;
    }

    auto time_diff = this->now() - last_heartbeat_time_;
    
    // 0.5초(WATCHDOG_TIMEOUT) 이상 신호가 없으면 사망 처리
    if (time_diff > WATCHDOG_TIMEOUT) {
        RCLCPP_ERROR(get_logger(), "💀 BRAIN DEAD DETECTED! (%.2fs silence) EMERGENCY STOP!", time_diff.seconds());
        this->trigger_transition(lifecycle_msgs::msg::Transition::TRANSITION_DEACTIVATE);
    }
}

void SpineNode::publish_status() {
    // 퍼블리셔가 활성화 상태일 때만 발행
    if (!status_pub_->is_activated()) {
        return;
    }

    auto status = acp_ros2_bridge::msg::SystemStatus();
    status.is_brain_alive = true;
    status.load_state = "OPTIMAL";
    status.entropy_level = 0.0;
    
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