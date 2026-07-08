"""
    需求：以某个固定频率发送文"Hello World"，每发布一条，文本后缀 + 1
    流程：
        1. 导包
        2. 初始化 ROS2 底层通信环境
        3. 自定义节点类
            3-1. 创建消息发布方
            3-2. 创建定时器
            3-3. 组织发布消息
        4. 调用 spin 函数，传入自定义类对象
        5. 释放资源
"""

# 1. 导包
import rclpy
from rclpy.node import Node
from std_msgs.msg import String

# 3. 自定义节点类
class PublisherNode(Node):

    def __init__(self):
        
        # 调用父类的初始化函数
        super().__init__("publisher_node")

        # 以日志形式打印消息发布器的创建信息
        self.get_logger().info("发布节点已成功创建！")

        # 3-1. 创建消息发布方
        # 参数：
        # 1. 消息类型：String
        # 2. 会话名称："chatter"
        # 3. 队列长度：10
        # 返回值：发布方对象
        self.publisher = self.create_publisher(String, "chatter", 10)

        # 3-2. 创建定时器
        # 参数：
        # 1. 定时周期
        # 2. 回调函数
        # 返回值：定时器对象
        self.timer = self.create_timer(1.0, self.time_callback)

        # 计数器
        self.counter = 0

    # 回调函数
    def time_callback(self):

        # 3-3. 组织发布消息
        message = String()

        message.data = "Hello, World " + str(self.counter)

        self.publisher.publish(message)

        self.counter += 1

        self.get_logger().info(f"发布的数据：{message.data}")

def main():

    # 2. 初始化 ROS2 底层通信环境
    rclpy.init()

    # 4. 调用 spin 函数，传入自定义类对象
    rclpy.spin(PublisherNode())

    # 5. 释放资源
    rclpy.shutdown()

if __name__ == '__main__':

    main()