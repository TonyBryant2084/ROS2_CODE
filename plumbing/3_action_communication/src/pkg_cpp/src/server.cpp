/*
    需求：解析客户端提交的数字，遍历该数字并累加求和，最终结果响应会客户端，响应过程中需要进行连续反馈表明当前进度

    流程：
        1. 包含头文件
        2. 初始化 ROS2 客户端
        3. 自定义节点类
            3-1. 创建服务器对象
            3-2. 处理提交的目标值（回调函数）
            3-3. 处理取消请求（回调函数）
            3-4. 生成连续反馈 和 响应最终结果（回调函数）
        4. 调用 spin() 函数，并传入节点对象指针
        5. 释放资源
*/

// 1. 包含头文件
#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"
#include "interfaces/action/progress.hpp"

using Progress = interfaces::action::Progress;

// 3. 自定义节点类 
class Server: public rclcpp::Node{

public:

    Server(): Node("server") {

        // 3-1. 创建服务器对象
        server_ = rclcpp_action::create_server<Progress>(
            this, // node
            "get_sum", // name
            // 3-2. 处理提交的目标值（回调函数）
            [this](
                const rclcpp_action::GoalUUID& uuid, 
                std::shared_ptr<const Progress::Goal> goal
            ){
                return this->handle_goal(uuid, goal);
            },
            // 3-3. 处理取消请求（回调函数）
            [this](std::shared_ptr<rclcpp_action::ServerGoalHandle<Progress>> goal_handle){
                return this->handle_cancel(goal_handle);
            },
            // 3-4. 生成连续反馈 和 响应最终结果（回调函数）
            [this](std::shared_ptr<rclcpp_action::ServerGoalHandle<Progress>> goal_handle){
                return this->handle_accepted(goal_handle);
            }
        );

        RCLCPP_INFO(this->get_logger(), "server 节点已成功创建！");
        
    }
    
private:

    rclcpp_action::Server<Progress>::SharedPtr server_;

    // 3-2. handle_goal：客户端发送目标，服务端接收校验
    // 作用：控制要不要收下这个任务
    rclcpp_action::GoalResponse handle_goal(
        const rclcpp_action::GoalUUID& uuid, 
        std::shared_ptr<const Progress::Goal> goal
    ){

        (void) uuid; // 消除因未使用参数而产生的警告

        // 业务逻辑：判断提交的数字是否大于1，是则接受，不是则拒绝
        if(goal->num <= 1){

            RCLCPP_WARN(this->get_logger(), "提交的目标值必须大于1！");

            // client 接受后的状态：STATUS_REJECTED
            return rclcpp_action::GoalResponse::REJECT;
            
        }
        else{

            RCLCPP_INFO(this->get_logger(), "提交的目标值符合规范（ > 1 ）!");

            // client 接收后的状态：STATUS_ACCEPTED
            return rclcpp_action::GoalResponse::ACCEPT_AND_EXECUTE;

        }
    
    }

    // 3-3. handle_cancel：客户端发起取消请求，服务端拦截权限
    // 作用：是否同意客户端的取消请求
    // 不生成状态，仅放行信号
    rclcpp_action::CancelResponse handle_cancel(
        std::shared_ptr<rclcpp_action::ServerGoalHandle<Progress>> goal_handle
    ){

        RCLCPP_INFO(this->get_logger(), "收到客户端取消请求");

        int num = goal_handle->get_goal()->num;

        if(num >= 100)
        {

            // 允许取消
            RCLCPP_INFO(this->get_logger(), "目标 num ≥ 100，同意取消");

            // ROS 内部标记该 goal 为待取消，goal_handle->is_canceling() == true
            // 只是放行取消信号，不会直接生成 STATUS_CANCELED，必须 execute 里调用 goal_handle->canceled(result) 客户端才会变成：STATUS_CANCELED
            return rclcpp_action::CancelResponse::ACCEPT;

        }
        else
        { 

            // 拒绝取消 
            RCLCPP_INFO(this->get_logger(), "目标 num < 100，不允许取消");

            // is_canceling() 保持为 false
            // 客户端维持 ACTIVE
            return rclcpp_action::CancelResponse::REJECT;

        }
    }

    void execute(std::shared_ptr<rclcpp_action::ServerGoalHandle<Progress>> goal_handle){

        // 1. 生成连续反馈，响应给客户端

        // 获取目标值
        int num = goal_handle->get_goal()->num;

        // 遍历累加操作，计算进度，进行响应
        auto feedback = std::make_shared<Progress::Feedback>(); // 创建反馈消息对象，用于实时推送计算进度给客户端

        auto result = std::make_shared<Progress::Result>();  // 创建结果消息对象
        
        int sum = 0;

        rclcpp::Rate rate(1.0); // 设置执行频率 1 Hz，每次循环休眠 1 秒，模拟耗时运算

        // 循环从1遍历到目标num，完成累加
        for(int i = 1; i <= num; i++){

            sum += i; // 累加求和

            double progress = i / (double)num; // 计算当前完成进度

            feedback->progress = progress; // 将进度存入反馈消息
            
            // 2. rclcpp_action::ServerGoalHandle 四大接口之一
            // 服务端调用函数：publish_feedback(feedback)
            // 使用场景：任务运行中，持续推送进度
            // 客户端状态保持 STATUS_ACTIVE（运行中，不会结束任务）
            // 客户端命令行打印文字：只持续打印 Feedback:，无结束行
            // 生命周期：目标未结束，可多次调用
            goal_handle->publish_feedback(feedback);  

            RCLCPP_INFO(this->get_logger(), "连续反馈中，进度：%.2f", progress); // 服务器打印进度

            // 判断是否接收到了取消请求
            if(goal_handle->is_canceling()){
                
                // 如果接收到了取消请求，则终止程序
                result->sum = sum;
                
                // 3. rclcpp_action::ServerGoalHandle 四大接口之一
                // 服务端调用函数：canceled(result)
                // 使用场景：客户端主动发送取消请求
                // 客户端最终状态：STATUS_CANCELED
                // 客户端命令行打印文字：Goal finished with status: CANCELED
                // 生命周期：目标终止，仅能调用 1 次 
                goal_handle->canceled(result);

                RCLCPP_INFO(this->get_logger(), "任务被取消了");

                return;
            }

            rate.sleep(); // 休眠，控制循环速度

        }

        // 防止这一刻，ctrl + c
        if(rclcpp::ok()){

            result->sum = sum; // 将最终累加和存入结果

            // 4. rclcpp_action::ServerGoalHandle 四大接口之一
            // 服务端调用函数：succeed(result)
            // 使用场景：任务完整执行完毕、正常结束
            // 客户端最终状态：STATUS_SUCCEEDED
            // 客户端命令行打印文字：Goal finished with status: SUCCEEDED
            // 生命周期：目标终止，仅能调用 1 次
            goal_handle->succeed(result);

            RCLCPP_INFO(this->get_logger(), "最终结果：%d", sum); // 服务器打印最终结果

        }

    }

    // 3-4. 生成连续反馈 和 响应最终结果（回调函数）
    void handle_accepted(
        std::shared_ptr<rclcpp_action::ServerGoalHandle<Progress>> goal_handle
    ){

        // 1. 首要核心问题：主线程阻塞，收不到客户端的取消指令，Action 自带的取消功能直接作废，节点所有消息调度停滞
        // 2. 次要附加效果：主线程空闲后，才能同时接收、并行处理多个客户端发来的任务
        // 3. 生成连续反馈 和 响应最终结果 是一个耗时操作，为了避免主线程发生阻塞，所以单开一个线程进行处理
        std::thread(
            [this, goal_handle](){
                this->execute(goal_handle);
            }
        ).detach(); // .detach()：分离线程，让子线程后台独立运行，主线程不受阻塞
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


