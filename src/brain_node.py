#!/usr/bin/env python3
import rclpy
from rclpy.node import Node
from acp_ros2_bridge.msg import ACPCommand, SystemStatus
import random
import json
from pydantic import BaseModel, Field, ValidationError

# 1. [검문소] Pydantic 모델 정의
class LLMResponse(BaseModel):
    action: str = Field(..., min_length=1, description="수행할 동작 이름")
    confidence: float = Field(..., ge=0.0, le=1.0, description="AI의 확신도")
    estimated_cost: float = Field(..., gt=0.0, description="에너지 비용")

class BrainNode(Node):
    def __init__(self):
        super().__init__('brain_node')
        self.cmd_pub = self.create_publisher(ACPCommand, 'acp_command', 10)
        self.status_sub = self.create_subscription(
            SystemStatus, 'system_status', self.status_callback, 10)
        
        self.timer = self.create_timer(0.1, self.process_llm_thought)
        self.get_logger().info("🧠 Neuro-Symbolic Gatekeeper Initialized.")

    def status_callback(self, msg):
        pass

    def mock_llm_generation(self) -> str:
        dice = random.random()
        if dice > 0.9:
            return '{"action": "run", "confidence": 0.9, "estimated_cost": ... ERROR ...'
        elif dice > 0.8:
            return '{"action": "jump", "confidence": 0.5}'
        elif dice > 0.6:
            return json.dumps({"action": "fly_to_mars", "confidence": 0.8, "estimated_cost": 500.0})
        else:
            return json.dumps({"action": "move_forward", "confidence": random.uniform(0.8, 1.0), "estimated_cost": random.uniform(10.0, 50.0)})

    def process_llm_thought(self):
        raw_text = self.mock_llm_generation()
        try:
            data_dict = json.loads(raw_text)
            validated_data = LLMResponse(**data_dict)
            
            msg = ACPCommand()
            msg.command = validated_data.action
            msg.reliability_score = validated_data.confidence
            msg.cost_limit = validated_data.estimated_cost
            
            self.get_logger().info(f"✅ [Valid Logic] Sending: {msg.command}")
            self.cmd_pub.publish(msg)

        except json.JSONDecodeError:
            self.get_logger().error(f"🗑️ [Syntax Error] Gibberish: {raw_text[:20]}...")
        except ValidationError as e:
            self.get_logger().warn(f"🛡️ [Logic Guard] Invalid Data: {e.errors()[0]['msg']}")

# [중요] 여기부터는 들여쓰기가 없어야 합니다! (Global Scope)
def main(args=None):
    rclpy.init(args=args)
    node = BrainNode()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        rclpy.shutdown()

if __name__ == '__main__':
    main()