/*
    需求：订阅发布方发布的消息，并在终端输出
    流程：
        1. 包含头文件
        2. 初始化 ROS2 底层通信环境
        3. 自定义节点类
            3-1. 创建订阅方
            3-2. 解析并输出数据
        4. 调用 spin 函数，并传入节点对象指针
        5. 释放资源
*/

// 1. 包含头文件
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"

// 2. 自定义节点类
class SubscriberNode : public rclcpp::Node
{

public:
    SubscriberNode() : Node("subscriber_node")
    {

        // 发布订阅节点创建日志
        RCLCPP_INFO(this->get_logger(), "订阅节点已成功创建！");

        // 3-1. 创建订阅方
        // 1. create_subscription是Node父类提供的模板成员函数，用于创建话题订阅器；
        //    模板参数<std_msgs::msg::String> 指定该订阅器接收的消息类型
        // 2. 第一个参数"chatter"：订阅的话题名称，必须与发布者话题完全一致才能通信
        // 3. 第二个参数10：QoS消息队列深度，最多缓存10条未及时处理的消息
        // 4. 第三个参数为Lambda匿名回调函数，消息到达时自动执行：
        //    1. [this]：捕获当前节点对象this指针，lambda内部可调用类的成员函数、访问成员变量；
        //    2. (const std_msgs::msg::String &msg)：ROS2收到话题消息后，自动将消息对象作为唯一实参传入该形参；
        //    3. { subscribe_callback(msg); }：消息到达后执行内部逻辑，调用自定义成员回调函数，把收到的消息传递进去处理
        // 5. 函数返回值：rclcpp::Subscription<std_msgs::msg::String>::SharedPtr 智能共享指针，指向堆中创建的订阅器对象，订阅器内部保存话题名、消息类型、QoS配置、lambda回调函数，等待spin循环监听话题事件
        // 6. 类私有成员subscription_接收该智能指针：维持订阅器引用计数≥1，防止局部执行完毕后对象自动析构，导致订阅失效
        subscriber_ = this->create_subscription<std_msgs::msg::String>(
            "chatter",
            10,
            [this](const std_msgs::msg::String &msg)
            {
                subscription_callback(msg);
            });
    }

private:
    void subscription_callback(const std_msgs::msg::String &msg)
    {

        // 以日志形式打印订阅的消息
        RCLCPP_INFO(this->get_logger(), "订阅到的消息是：%s", msg.data.c_str());
    }

    rclcpp::Subscription<std_msgs::msg::String>::SharedPtr subscriber_;
};

int main(int argc, char const *argv[])
{

    // 2. 初始化 ROS2 底层通信环境
    rclcpp::init(argc, argv);

    // 4. 调用 spin 函数，并传入节点对象指针
    rclcpp::spin(std::make_shared<SubscriberNode>());

    // 5. 释放资源
    rclcpp::shutdown();

    return 0;
}