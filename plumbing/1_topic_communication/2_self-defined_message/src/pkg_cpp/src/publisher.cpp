/*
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
*/

// 1. 包含头文件
#include "rclcpp/rclcpp.hpp"
#include "interfaces/msg/student.hpp"

// 使用已定义好的消息类型
using interfaces::msg::Student;
// 方便以 "时间" + "单位" 的形式表示时间
using namespace std::chrono_literals;

// 3. 自定义节点类
class Publisher: public rclcpp::Node{

public:

    Publisher(): Node("publisher"), counter_(0){

      // 3-1.创建发布方
      publisher_ = this->create_publisher<Student>(
        "chatter_student", // 话题名称
        10 // 消息缓存队列长度
      );

      RCLCPP_INFO(this->get_logger(), "publisher 节点已成功创建！");

      // 3-2.创建定时器
      timer_ = this->create_wall_timer(
        1s, // 定时器周期
        [this](){
          time_callback();
        }
      );

    }

private:

    void time_callback(){

        // 3-3.组织消息并发布
        auto msg = Student();
        msg.name = "Tony Bryant";
        msg.age = counter_;
        msg.height = 1.75;
        counter_++;

        publisher_->publish(msg);

        RCLCPP_INFO(
          this->get_logger(),
          "已发布学生消息：姓名=%s, 年龄=%d, 身高=%.2f",
          msg.name.c_str(),
          msg.age,
          msg.height
        );

    }

    rclcpp::Publisher<Student>::SharedPtr publisher_;

    rclcpp::TimerBase::SharedPtr timer_;

    size_t counter_;

};

int main(int argc, char const *argv[]){

    // 2. 初始化 ROS2 客户端
    rclcpp::init(argc, argv);

    // 4. 调用 spin() 函数，并传入节点对象指针
    rclcpp::spin(std::make_shared<Publisher>());

    // 5. 释放资源
    rclcpp::shutdown();

    return 0;

}