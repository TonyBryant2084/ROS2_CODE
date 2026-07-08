"""
    需求：编写客户端，发送两个 int32 类型的整数作为请求数据，并处理服务器返回的响应数据
    流程：
        前提：main 函数中需要判断提交的参数是否正确
        1. 导包
        2. 前置校验
            2-1. 请求数据个数校验
            2-2. 请求数据类型校验
        3. 初始化 ROS2 客户端
        4. 自定义节点类
            4-1. 创建客户端对象
            4-2. 连接服务器（连接到服务器后在进行请求操作，若连接不上，则不发送请求）
            4-3. 发送请求
        5. 创建客户端对象，进行连接服务器和发送请求，客户端不需要 spin() 函数
            5-1. 连接服务器
            5-2. 查看连接情况，做出判断
                 1. 连接上服务器则发送请求，并处理服务器响应结果
                 2. 连接失败，则退出
        6. 释放资源
"""

# 1. 导包
import rclpy
from rclpy.node import Node
from rclpy.logging import get_logger
import sys # 获取 argc, argv
from interfaces.srv import AddInt32

# 4. 自定义节点类
class Client(Node):

    def __init__(self):

        super().__init__("client")

        # 4-1. 创建客户端对象
        self.client = self.create_client(AddInt32, "add_int32")
        
        self.get_logger().info("client 节点已成功创建！")

    # 4-2. 连接服务器（连接到服务器后在进行请求操作，若连接不上，则不发送请求）
    # 1. C++
    # rclcpp::wait_for_service 底层 ROS 阻塞，ctrl + c 仅置 rclcpp::ok()=false，不抛异常，单靠 rclcpp::ok() 即可完整拦截
    # 2. Python Humble
    # wait_for_service 内部是 time.sleep()，休眠时按 ctrl + c：抛KeyboardInterrupt，必须try-except捕获
    def connect_server(self):
        # 以 2s 为周期，进行服务器连接
        while True:

            try:
                # wait_for_service 内部sleep休眠，休眠时按ctrl + c会抛出KeyboardInterrupt
                result = self.client.wait_for_service(2.0)

                if result:

                    self.get_logger().info("服务器连接成功！")

                    return True
                
            except KeyboardInterrupt:

                # 休眠过程按下ctrl + c，捕获异常，优雅退出
                get_logger("rclpy").error("已强行终止客户端！")

                return False

            # 休眠结束，未连上服务，先判断是否触发ctrl + c
            if not rclpy.ok():

                get_logger("rclpy").error("已强行终止客户端！")

                return False
            
            self.get_logger().info("服务器连接中 ~")

    # 4-3. 发送请求
    def send_request(self, num1: int, num2: int):
        
        # 组织请求数据
        request = AddInt32.Request()
        request.num1 = num1
        request.num2 = num2

        # 发送异步请求
        return self.client.call_async(request)


def main():

    # 2. 前置校验
    
    # 2-1. 请求数据个数校验：判断是不是有两个输入：num1, num2
    if len(sys.argv) != 3:

        get_logger("rclpy").error("请提交两个 int32 类型的数据！")

        return 
    # 举例：
    # bash：ros2 run pkg_cpp client 10 20
    # 1. sys.argc = 3：表示有 3 段参数
    # 2. sys.argv = ["client", "10", "20"]

    # 2-2. 请求数据类型校验：校验输入是否为合法整数（提前校验，不创建节点浪费资源）
    # int("abc") 会主动抛出 ValueError，所以用 try-except 捕获非法字符串
    try:
        num1 = int(sys.argv[1])
        num2 = int(sys.argv[2])
    
    except ValueError:

        get_logger("rclpy").error("输入参数必须是 int32 整数！")

        return

    # 3. 初始化 ROS2 客户端
    rclpy.init()

    # 5. 创建客户端对象，进行连接服务器和发送请求，客户端不需要 spin() 函数
    client = Client()

    # 5-1. 连接服务器
    flag = client.connect_server()

    # 5-2. 查看连接情况，做出判断
    if flag:

        # 发起异步服务调用
        # call_async() 不会阻塞当前线程，会立即返回 Future 对象
        # Future 用于保存未来服务器返回的响应结果
        future = client.send_request(num1, num2)


        # 等待 Future 完成
        #
        # 功能：
        #     阻塞当前线程，直到：
        #     1. 服务端返回响应，Future 完成
        #     2. 客户端 ctrl + c，ROS2 Context 关闭标志开启
        #
        # 注意：
        #     Python 的 spin_until_future_complete()
        #     与 C++ 不同，不返回 FutureReturnCode 状态码
        #     （例如 SUCCESS、INTERRUPTED）
        rclpy.spin_until_future_complete(client, future)

        # 阻塞结束，说明：客户端出发 ctrl + c，终止了请求 或者 服务端完成了响应（可能是空响应） 

        # 1. 客户端出发 ctrl + c，终止了请求
        if not rclpy.ok():

            get_logger("rclpy").error("客户端出发 ctrl + c，终止了请求")

        # 2. 服务端完成了响应（可能是空响应）
        else:

            response = future.result()

            if response is not None:

                client.get_logger().info(f"响应成功！sum = {response.sum}")
            
            else:

                client.get_logger().error("收到空响应，服务端异常！")

    else:

        # ctrl + c 后，ROS2 Context 关闭标志开启
        # 此时节点通信功能不可用，因此不能使用：
        #     client.get_logger()
        #
        # 使用全局 Logger 输出错误信息
        get_logger("rclpy").error("服务器连接失败，程序退出！")


    # 6. 释放资源
    # 1. C++：Ctrl+C 仅标记 rclcpp::ok() = false，不会自动 shutdown context，shutdown 必须你手动调用。
    # 2. Python Humble：Ctrl+C 自动执行底层 context shutdown，同时 rclpy.ok() = false，不能重复调用 shutdown。
    if rclpy.ok():

        rclpy.shutdown()


if __name__ == "__main__":

    main()