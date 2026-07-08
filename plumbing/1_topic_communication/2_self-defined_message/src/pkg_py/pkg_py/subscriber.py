"""
    需求：订阅发布方发布的学生消息，并输出到终端。
    流程：
        1. 包含头文件
        2. 初始化 ROS2 客户端
        3. 自定义节点类
            3-1.创建订阅方
            3-2.处理订阅到的消息
        4. 调用 spin() 函数，并传入节点对象指针
        5. 释放资源
"""

# 1. 导包
import rclpy
from rclpy.node import Node
from interfaces.msg import Student

# 3. 自定义节点类
class Subscriber(Node):

    def __init__(self):

        super().__init__("subscriber")

        # 3-1.创建订阅方
        self.subscriber = self.create_subscription(
            Student,
            "chatter_student",
            self.subscription_callback,
            10
        )

        self.get_logger().info("subscriber 节点已成功创建！")

    def subscription_callback(self, msg):

        # 3-2.处理订阅到的消息
        self.get_logger().info(
            f"已接收到学生消息：姓名={msg.name}, 年龄={msg.age}, 身高={msg.height}"
        ) 

def main():

    # 2. 初始化 ROS2 客户端
    rclpy.init()

    # 4. 调用 spin() 函数，并传入节点对象指针
    rclpy.spin(Subscriber())

    # 5. 释放资源
    rclpy.shutdown()


if __name__ == "__main__":

    main()