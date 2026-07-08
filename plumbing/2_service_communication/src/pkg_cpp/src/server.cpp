/*
    需求：编写服务端，等待客户端的请求，并返回响应（两个 int32 之和）。
    流程：
        1. 包含头文件
        2. 初始化 ROS2 客户端
        3. 自定义节点类
            3-1. 创建服务端
            3-2. 处理请求，并返回响应
        4. 调用 spin() 函数，并传入节点对象指针
        5. 释放资源
*/

// 1. 包含头文件
#include "rclcpp/rclcpp.hpp"
#include "interfaces/srv/add_int32.hpp"

using AddInt32 = interfaces::srv::AddInt32;

// 3. 自定义节点类
class Server: public rclcpp::Node{

public:

    Server(): Node("server") {

      // 3-1. 创建服务端
      server_ = this->create_service<AddInt32>(
        "add_int32", 
        [this](
          const AddInt32::Request::SharedPtr req,
          const AddInt32::Response::SharedPtr res
        ){
          add_int32_callback(req, res);
        }
      );

      RCLCPP_INFO(this->get_logger(), "server 节点已成功创建！");

    }

private:

    rclcpp::Service<AddInt32>::SharedPtr server_;

    // 3-2. 处理请求，并返回响应
    void add_int32_callback(
      const AddInt32::Request::SharedPtr req,
      const AddInt32::Response::SharedPtr res
    ){

        // 3-2. 处理请求，并返回响应
        res->sum = req->num1 + req->num2;

        RCLCPP_INFO(
          this->get_logger(),
          "接收到客户端请求：num1 = %d, num2 = %d, 返回响应：sum = %d",
          req->num1,
          req->num2,
          res->sum
        );

    }

};

int main(int argc, char const *argv[]){

    // 2. 初始化 ROS2 客户端
    rclcpp::init(argc, argv);

    // 4. 调用 spin() 函数，并传入节点对象指针
    rclcpp::spin(std::make_shared<Server>());

    // 5. 释放资源
    rclcpp::shutdown();

    return 0;

}