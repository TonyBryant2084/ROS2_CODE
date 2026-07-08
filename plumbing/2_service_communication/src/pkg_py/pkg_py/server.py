"""
    需求：创建服务端，解析客户端请求，返回响应结果
    流程：
        1. 包含头文件
        2. 初始化 ROS2 客户端
        3. 自定义节点类
            3-1. 创建服务端
            3-2. 编写回调函数，处理请求，返回响应
        4. 调用 spin() 函数，并传入节点对象指针
        5. 释放资源
"""

# 1. 导包
import rclpy
from rclpy.node import Node
from interfaces.srv import AddInt32

# 3. 自定义节点类
class Server(Node):

    def __init__(self):

        super().__init__("server")

        # 3-1. 创建服务端
        self.create_service(AddInt32, "add_int32", self.add_int32_callback)

        self.get_logger().info("server 节点已成功创建！")

    # 3-2. 编写回调函数，处理请求，返回响应
    def add_int32_callback(self, request, response):

        response.sum = request.num1 + request.num2

        # 打印日志
        self.get_logger().info(
            f"接收到客户端请求：num1 = {request.num1}, num2 = {request.num2}, 返回响应：sum = {response.sum}"
        )

        return response

def main():

    # 2. 初始化 ROS2 客户端
    rclpy.init()

    # 4. 调用 spin() 函数，并传入节点对象指针
    rclpy.spin(Server())

    # 5. 释放资源
    rclpy.shutdown()


if __name__ == "__main__":

    main()