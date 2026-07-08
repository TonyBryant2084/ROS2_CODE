/*
    需求：以某个固定频率发送文本"Hello, World"，每发布一条，文本后缀 + 1
    流程：
        1. 包含头文件
        2. 初始化 ROS2 底层通信环境
        3. 自定义节点类
            3-1. 创建消息发布方
            3-2. 创建定时器
            3-3. 组织并发布消息
        4. 调用 spin 函数，传入自定义类对象指针
        5. 释放资源
*/

// 1. 包含头文件
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"

// 使用命名空间 std::chrono_literals，方便使用时间单位后缀，如 500ms 表示 500 毫秒
using namespace std::chrono_literals;

// 3. 自定义节点类
// 公共继承自父类 rclcpp::Node
class PublisherNode : public rclcpp::Node
{

public:
  // 要构造 PublisherNode 对象，必须先构造它的父类 Node 对象，而 Node 对象不存在无参默认构造函数，只有有参构造函数，所以在 PublisherNode 的构造函数中，必须显式调用父类 Node 的有参构造函数，传入节点名称。
  PublisherNode() : Node("publisher_node"), count_(0)
  {

    // 1. RCLCPP_INFO 是 ROS2 中的日志输出宏，类似于 printf()，用于在终端打印日志信息。
    // 2. 无论是否存在父类，只要进入类构造函数的函数体 {}，该对象的内存空间已经分配完毕，虽然 PublisherNode 对象没有完全构建成功，但 this 指针可以安全使用；但此时对象自身的成员变量大多还未初始化，需要继续执行构造体内代码完成完整构建。
    // 3. this->get_logger() 是 Node 类的成员函数，返回一个 Logger 对象，表示当前节点的日志记录器，每个 PublisherNode 对象都有一个独立的日志记录器。
    // 4. "发布节点已成功创建！" 是 PublisherNode 对象的日志记录器所输出的日志信息，此时仅父类Node初始化完毕，等到构造函数的函数体全部执行结束，整个 PublisherNode 对象才算完整构建完成。
    RCLCPP_INFO(this->get_logger(), "发布节点已成功创建！");

    // 3-1. 创建消息发布器
    // 1. 调用父类 Node 的成员函数 create_publisher() 创建消息发布方
    // 2. 模板参数：std_msgs::msg::String，表示发布的消息类型为 std_msgs::msg::String
    // 3. 话题名称："chatter"
    // 4. 传入队列长度：10（本地最多缓存10条待发送消息，若消息产生速度快于底层分发速度，或者网络拥塞，消息会先存入队列，如果队列存满，最早的历史消息会被丢弃）
    // 5. 该函数返回一个 std::shared_ptr 智能指针，指向创建的消息发布方对象。
    publisher_ = this->create_publisher<std_msgs::msg::String>("chatter", 10);

    // 3-2. 创建定时器（Lambda版本，工程推荐写法）
    // 1. create_wall_timer 是继承自父类Node的成员函数，用于创建基于系统真实时钟的定时器对象
    // 2. 第一个参数 1s：定时周期，代表每隔1秒触发一次回调
    // 3. 第二个参数是Lambda匿名函数：
    //    [this]：捕获当前节点实例指针，使得lambda内部可以调用类成员函数timer_callback；
    //    {}内部：定时器到期时执行的逻辑，这里直接调用成员回调timer_callback()
    // 4. 该函数返回 std::shared_ptr 智能指针，指向堆上创建的定时器对象；定时器内部存储两项内容：1. 计时周期 2. Lambda封装的回调可调用对象（由spin识别事件后执行）
    // 5. 定义成员变量 timer_接收定时器智能指针，是为了让语句执行完后定时器引用计数保持 1，避免计数归零造成定时器销毁失效
    timer_ = this->create_wall_timer(
        1s,
        [this]()
        {
          time_callback();
        });
  }

private:
  // timer_callback() 是定时器回调函数，每当定时器计时到达时，该函数会被调用，无参无返回值。
  void time_callback()
  {

    // 3-3. 组织并发布消息
    // 1. 创建 std_msgs::msg::String 类型的消息对象 message
    auto message = std_msgs::msg::String();
    // 2. 使用 std::to_string() 将计数器 count 转换为字符串，并拼接到 "Hello, World" 后面，赋值给消息对象的 data 成员变量
    message.data = "Hello, World " + std::to_string(count_++);
    // 3. RCLCPP_INFO() 输出日志信息，打印发布的消息内容
    RCLCPP_INFO(this->get_logger(), "发布方发布的消息：%s", message.data.c_str());
    // 4. 使用消息发布方对象 publisher_ 发布消息
    publisher_->publish(message);
  }

  // 消息发布方（用 "_" 表示私有成员变量）
  rclcpp::Publisher<std_msgs::msg::String>::SharedPtr publisher_;

  // 定时器（用 "_" 表示私有成员变量）
  rclcpp::TimerBase::SharedPtr timer_;

  // 计数器
  size_t count_;
};

int main(int argc, char const *argv[])
{
  // 2. 初始化 ROS2 底层通信环境
  rclcpp::init(argc, argv);

  // 4. 调用 spin 函数，传入自定义节点智能指针
  // 4.1. std::make_shared<PublisherNode>() 是标准库模板函数，会在堆上连续分配内存，创建 PublisherNode 节点对象与引用计数控制块，同时生成栈上临时 std::shared_ptr 智能指针（无局部变量接收，仅用于传参），指针依靠引用计数自动管理堆上节点生命周期，无需手动 new/delete。
  // 4.2. rclcpp::spin() 接收节点智能指针对象并进入无限循环从而阻塞主线程，循环持续监听 DDS 底层业务事件（订阅方收到话题消息、定时器计时到达等）；定时器计时到期会上报定时事件，spin捕获事件后依据底层事件标识定位对应定时器实体，取出实体内部存储的可调用对象执行，间接运行timer_callback；若订阅收到话题消息，则执行订阅器内部存储的回调，两类事件独立调度互不干扰。
  rclcpp::spin(std::make_shared<PublisherNode>());

  // 5. 释放资源
  rclcpp::shutdown();

  return 0;
}