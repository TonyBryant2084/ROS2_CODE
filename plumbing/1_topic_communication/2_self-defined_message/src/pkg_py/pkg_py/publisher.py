"""
    需求：以某个固定频率发送文本学生信息，包含学生的姓名、年龄、身高等数据
    流程：
        1. 包含头文件
        2. 初始化 ROS2 客户端
        3. 自定义节点类
            3-1.创建发布方
            3-2.创建定时器
            3-3.组织消息并发布
        4. 调用 spin() 函数，并传入节点对象指针
        5. 释放资源
"""

# 1. 导包
import rclpy
from rclpy.node import Node

from interfaces.msg import Student

# 3. 自定义节点类
class Publisher(Node):

    def __init__(self):

        super().__init__("publisher")

        # 3-1.创建发布方
        self.publisher_ = self.create_publisher(
            Student, 
            "chatter_student", 
            10
        ) 

        self.get_logger().info("publisher 节点已成功创建！")

        # 3-2.创建定时器
        self.timer_ = self.create_timer(
            1.0, 
            self.time_callback
        )

        self.counter = 0

    def time_callback(self):
        # 3-3.组织消息并发布
        student = Student()
        student.name = "Tony Bryant"
        student.age = self.counter
        self.counter += 1
        student.height = 178.0

        self.publisher_.publish(student)
        self.get_logger().info(
            f"已发布学生消息：姓名={student.name}, 年龄={student.age}, 身高={student.height}"
        )

def main():

    # 2. 初始化 ROS2 客户端
    rclpy.init()

    # 4. 调用 spin() 函数，并传入节点对象指针
    rclpy.spin(Publisher())

    # 5. 释放资源
    rclpy.shutdown()


if __name__ == "__main__":

    main()