/*
    需求：编写客户端，发送一个 int32 数据到服务器，并处理服务端的连续反馈，以及最终的响应结果

    流程：
        1. 前提：main 函数中需要判断提交的参数是否正确
        2. 包含头文件
        3. 初始化 ROS2 客户端
        4. 自定义节点类
            4-1. 创建客户端
            4-2. 发送请求
            4-3. 判断服务器是否选择执行任务（回调函数）
            4-4. 执行中服务器持续推送实时进度（回调函数）
            4-5. 任务完全结束，返回最终结果（回调函数）
        5. 调用 spin() 函数，并传入节点对象指针
        6. 释放资源
*/

// 2. 包含头文件
#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"
#include "interfaces/action/progress.hpp"

using Progress = interfaces::action::Progress;
using ClientGoalHandle = rclcpp_action::ClientGoalHandle<Progress>;
using namespace std::chrono_literals;

// 4. 自定义节点类
class Client: public rclcpp::Node{

public:

    Client(): Node("client") {

        // 4-1. 创建客户端
        client_ = rclcpp_action::create_client<Progress>(
            this, // node
            "get_sum" // name
        );

        RCLCPP_INFO(this->get_logger(), "client 节点已成功创建！");

    }

    // 4-2. 发送请求
    void send_goal(int num){

        // 1. 确保连接到服务端
        if(!client_->wait_for_action_server(10s)){

            RCLCPP_ERROR(this->get_logger(), "连接服务器失败！");
    
            return;

        }

        // 2. 发送具体请求
        auto goal = Progress::Goal();
        goal.num = num;
        
        rclcpp_action::Client<Progress>::SendGoalOptions options;

        // 目标响应回调
        options.goal_response_callback = [this](ClientGoalHandle::SharedPtr goal_handle)
        {
            this->goal_response_callback(goal_handle);
        };

        // 反馈回调：漏传两个参数，补全 + 分号结尾
        options.feedback_callback = [this](
            ClientGoalHandle::SharedPtr goal_handle,
            const std::shared_ptr<const Progress::Feedback> feedback 
        ){
            this->feedback_callback(goal_handle, feedback);
        };

        // 最终结果回调
        options.result_callback = [this](const ClientGoalHandle::WrappedResult & result)
        {
            this->result_callback(result);
        };

        auto future = client_->async_send_goal(goal, options);

    }   


private:

    // 4-3. 判断服务器是否选择执行任务（回调函数）
    void goal_response_callback(ClientGoalHandle::SharedPtr goal_handle)
    {
        // 1. 若 goal_handle 为空，则请求被拒绝
        if(!goal_handle){

            RCLCPP_ERROR(this->get_logger(), "服务器拒绝了请求！");

        }
        else{

            RCLCPP_INFO(this->get_logger(), "服务器接受了请求！");

        }
    }
    
    // 4-4. 执行中服务器持续推送实时进度（回调函数）
    void feedback_callback(
        ClientGoalHandle::SharedPtr goal_handle,
        const std::shared_ptr<const Progress::Feedback> feedback 
    ){

        (void) goal_handle; // 消除因未使用参数而产生的警告

        // 进度的百分比格式
        int progress = int(feedback->progress * 100);

        RCLCPP_INFO(this->get_logger(), "当前进度：%d%%", progress);

    }
    
    // 4-5. 任务完全结束，返回最终结果（回调函数）
    void result_callback(const ClientGoalHandle::WrappedResult & result)
    {
        // 通过结果状态码来判断最终结果的状态
        // 1. 成功返回
        if(result.code == rclcpp_action::ResultCode::SUCCEEDED){

            RCLCPP_INFO(this->get_logger(), "成功响应，最终结果：%d", result.result->sum);

        }
        // 2. 任务被中断
        else if(result.code == rclcpp_action::ResultCode::ABORTED){

            RCLCPP_INFO(this->get_logger(), "任务被中断！");

        }
        // 3. 任务被取消
        else if(result.code == rclcpp_action::ResultCode::UNKNOWN){

            RCLCPP_INFO(this->get_logger(), "任务被取消！");

        }
        // 4. 未知异常
        // result.code == rclcpp_action::ResultCode::UNKNOWN
        else{

            RCLCPP_INFO(this->get_logger(), "未知异常！");

        }
        

    }

    rclcpp_action::Client<Progress>::SharedPtr client_;

};

int main(int argc, char const *argv[]){

    // 1. 前提：main 函数中需要判断提交的参数是否正确
    if(argc != 2){

        RCLCPP_ERROR(rclcpp::get_logger("rclcpp"), "应输入 \"一个\" 整形参数！");

        return 0;
    }

    int num;
    
    try{num = std::stoi(argv[1]);}
    catch(const std::exception&){

        RCLCPP_ERROR(rclcpp::get_logger("rclcpp"), "应输入一个 int32 类型的整数！");

        return 0;

    }

    // 3. 初始化 ROS2 客户端
    rclcpp::init(argc, argv);



    // 4. 调用 spin() 函数，并传入节点对象指针
    auto client = std::make_shared<Client>();
    client->send_goal(num);
    rclcpp::spin(client);

    // 5. 释放资源
    rclcpp::shutdown();

    return 0;

}