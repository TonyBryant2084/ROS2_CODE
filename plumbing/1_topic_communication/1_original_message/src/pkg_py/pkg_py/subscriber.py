"""
    需求：订阅发布方发布的消息，并在终端输出
    流程：
        1. 导包
        2. 初始化 ROS2 底层通信环境
        3. 自定义节点类
            3-1. 创建订阅方
            3-2. 解析并输出数据
        4. 调用 spin 函数，并传入节点对象指针
        5. 释放资源
"""

# 1. 导包
import rclpy
from rclpy.node import Node
from std_msgs.msg import String

# 3. 自定义节点类
class SubscriberNode(Node):

    def __init__(self):

        super().__init__("subscriber_node")

        self.get_logger().info("订阅节点已成功创建！")

        # 3-1. 创建订阅方
        # 参数：
        # 1. 消息类型：String
        # 2. 会话名称："chatter"
        # 3. 回调函数：self.subscription_callback
        # 4. 队列长度：10
        # 返回值：订阅对象
        self.subscriber = self.create_subscription(String, "chatter", self.subscription_callback, 10)

    # 回调函数
    def subscription_callback(self, message):

        # 3-2. 解析并输出数据
        self.get_logger().info(f"订阅的数据：{message.data}")

def main():

    # 1. 初始化 ROS2 底层通信环境
    rclpy.init()

    # 4. 调用 spin 函数，传入节点对象指针
    rclpy.spin(SubscriberNode())

    # 5. 释放资源
    rclpy.shutdown()


if __name__ == "__main__":

    main()