/*
    需求：订阅发布方发布的学生消息，并输出到终端。
    流程：
        1. 包含头文件
        2. 初始化 ROS2 客户端
        3. 自定义节点类
            3-1.创建订阅方
            3-2.处理订阅到的消息
        4. 调用 spin() 函数，并传入节点对象指针
        5. 释放资源
*/

// 1. 包含头文件
#include "rclcpp/rclcpp.hpp"
#include "interfaces/msg/student.hpp"

// 使用已定义好的消息类型
using interfaces::msg::Student;

// 3. 自定义节点类
class Subscriber: public rclcpp::Node{

public:

    Subscriber(): Node("subscriber"){

        // 3-1.创建订阅方
        subscriber_ = this->create_subscription<Student>(
            "chatter_student", // 话题名称
            10, // 消息缓存队列长度
            [this](const Student& msg){ // 回调函数绑定
                
                subscription_callback(msg);

            }
        );

        RCLCPP_INFO(this->get_logger(),"subscriber 节点已成功创建！");

    }

private:

    void subscription_callback(const Student& msg){

        // 3-2.处理订阅到的消息
        RCLCPP_INFO(
            this->get_logger(), 
            "订阅的学生消息：姓名=%s, 年龄=%d, 身高=%.2f", 
            msg.name.c_str(),
            msg.age, 
            msg.height
        );

    }

    rclcpp::Subscription<Student>::SharedPtr subscriber_;

};

int main(int argc, char const *argv[]){

    // 2. 初始化 ROS2 客户端
    rclcpp::init(argc, argv);

    // 4. 调用 spin() 函数，并传入节点对象指针
    rclcpp::spin(std::make_shared<Subscriber>());

    // 5. 释放资源
    rclcpp::shutdown();

    return 0;

}