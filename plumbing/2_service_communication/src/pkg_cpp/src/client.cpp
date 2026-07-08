/*
    需求：编写客户端，发送两个 int32 类型的整数作为请求数据，并处理服务器返回的响应数据
    流程：
        前提：main 函数中需要判断提交的参数是否正确
        1. 包含头文件
        2. 前置校验（1. 请求数据个数校验 2. 请求数据类型校验）
        3. 初始化 ROS2 客户端
        4. 自定义节点类
            4-1. 创建客户端对象
            4-2. 连接服务器（连接到服务器后在进行请求操作，若连接不上，则不发送请求）
            4-3. 发送请求
        5. 创建客户端对象，进行连接服务器和发送请求，客户端不需要 spin()
            5-1. 连接服务器
            5-2. 查看连接情况，做出判断
                 1. 连接上服务器则发送请求，并处理服务器响应结果
                 2. 连接失败，则退出
        6. 释放资源
*/


// 1. 包含头文件
#include "rclcpp/rclcpp.hpp"
#include "interfaces/srv/add_int32.hpp"

using AddInt32 = interfaces::srv::AddInt32;
using namespace std::chrono_literals;

// 4. 自定义节点类
class Client: public rclcpp::Node{

public:

    Client(): Node("client") {

        // 4-1. 创建客户端
        /*
            功能：创建客户端对象，并返回指针
            模版：服务接口
            参数：服务话题名称
            返回值：客户端对象指针
        */
        client_ = this->create_client<AddInt32>("add_int32");

        RCLCPP_INFO(this->get_logger(), "client 节点已成功创建！正在连接服务器 ~");

    }

    // 4-2. 连接服务器（连接到服务器后在进行请求操作，若连接不上，则不发送请求）
    /*
        功能：连接服务器
        返回值：1. 连接成功（true）2. 连接失败（false）

        1. C++
        rclcpp::wait_for_service 底层 ROS 阻塞，ctrl + c 仅置 rclcpp::ok()=false，不抛异常，单靠 rclcpp::ok() 即可完整拦截
        
        2. Python Humble
        wait_for_service 内部是 time.sleep()，休眠时按 ctrl + c：抛KeyboardInterrupt，必须try-except捕获
    */
    bool connect_server(){

        // wait_for_service(time)：在 time 时间内进行服务器的连接，若连接上则返回 true，若连接不上（超时）则返回 false
        while(!client_->wait_for_service(2s)){ // 循环，以 2s 为一轮进行连接，直到连接上
            
            /*
                一、问题：如果这时按下 ctrl + c 不但不会停止，反而会加速打印

                二、原因：程序执行流程是，首先进入 wfs 阻塞 2s，如果返回 false，则进入 {} 代码
                    1. wfs 阻塞时，按下 ctrl + c，会导致全局函数 rclcpp::ok() 返回值变为false，wfs不再等满2秒，立刻返回false，直接进入 {} 打印日志
                    2. {} 代码执行时，按下 ctrl + c，会导致全局函数 rclcpp::ok() 返回值变为false，等本次打印结束，再次调用 wfs 时会瞬间返回 false，直接进入 {} 打印日志

                三、解决办法：
                    1. 判断一下 rclcpp::ok() 而不是仅仅靠 wait_for_service(2s)
                    2. 按 ctrl + z
                    
                四、ctrl + c，ctrl + z 的区别：
                    1. ctrl + c：不会直接停止运行代码，而是使 rclcpp::ok () 返回值变为 false，当前剩余代码会全部执行完毕，之后才会退出
                    2. ctrl + z：不退出程序，只是暂停进程并挂到后台，输入 fg 即可恢复前台继续运行
            */

            // 当按下 ctrl + c 时，全局函数 rclcpp::ok() 的返回值变为 false
            /*
                按下 Ctrl+C，Context 内部关闭标记置为 true，rclcpp::ok() 返回 false；此时 Context 容器、节点对象都还存在内存中，并未销毁（通信资源要等到调用 rclcpp::shutdown() 才统一释放回收），挂载在该 Context 上的节点无法执行任何 ROS2 通信相关操作，调用会抛出 context invalid 错误。
            */
            if(!rclcpp::ok()){
                
                // 此时不能用 client_->get_logger()
                RCLCPP_ERROR(rclcpp::get_logger("rclcpp"), "已强行终止客户端！");

                return false;

            }

            RCLCPP_INFO(this->get_logger(), "服务器连接中 ~");

        }

        RCLCPP_INFO(this->get_logger(), "服务器连接成功！");

        return true;
    }

    // 4-3. 发送请求
    rclcpp::Client<AddInt32>::FutureAndRequestId send_request(int num1, int num2){

        // 组织请求数据
        auto request = std::make_shared<AddInt32::Request>();
        request->num1 = num1;
        request->num2 = num2;

        // 发送请求  
        /*
            参数类型：std::shared_ptr<interfaces::srv::AddInt32_Request>
            返回值类型：rclcpp::Client<AddInt32>::FutureAndRequestId 
        */
        return client_->async_send_request(request);

    }

private:

    rclcpp::Client<AddInt32>::SharedPtr client_;

};

// char * p
// ↑ char ↑ * ↑ p -> (1:const) char (2:const) * (3:const) p
// const：绑定左侧紧邻的标识符，如果左侧没有标识符，则绑定右侧紧邻的标识符
// 1. const char * p：此时 const 绑定 char，所以指针 p 所指向地址上的内容不可更改
// 2. char const * p：此时 const 绑定 char，所以指针 p 所指向地址上的内容不可更改
// 3. char * const p：此时 const 绑定 char *，所以指针 p 所指向的地址不可更改
//
// char const * argv[]：此时 const 绑定 char，所以 argv 数组里的指针所指向地址上的内容不可更改
int main(int argc, char const *argv[]){

    // 2. 前置校验

    // 2-1. 请求数据个数校验：判断是不是有两个输入：num1, num2
    if(argc != 3){

        // 1. rclcpp::get_logger("xxx")：全局函数，必须传入日志名称，在没有创建节点对象时使用，与 context 无关
        // 2. node->get_logger()：节点对象的无参函数，日志名称自动为节点名称，在有节点对象时使用，节点的通信依赖于 context
        RCLCPP_ERROR(rclcpp::get_logger("rclcpp"), "请提交两个 int32 类型的数据！");

        return 0;
    }
    // 举例：
    // bash：ros2 run pkg_cpp client 10 20
    // 1. argc = 3：表示有 3 段参数
    // 2. argv[0] -> "client"
    //    argv[1] -> "10"
    //    argv[2] -> "20"
    //    argv[3] -> "nullptr"（规定：argv[argc] -> 一定是 nullptr）

    // 2-2. 请求数据类型校验：校验输入是否为合法整数（提前校验，不创建节点浪费资源）
    int num1, num2;
    
    // argv[i] 的类型是 const char*，会隐式构造成 std::string，再调用 std::stoi()
    try{

        num1 = std::stoi(argv[1]);

        num2 = std::stoi(argv[2]);

    }

    catch(const std::exception &){

        RCLCPP_ERROR(
            rclcpp::get_logger("rclcpp"), 
            "输入参数必须是 int32 整数！"
        );

        return 0;

    }

    // 3. 初始化 ROS2 客户端
    // context 上下文由此建立
    rclcpp::init(argc, argv);

    // 5. 创建客户端对象，进行连接服务器和发送请求，客户端不需要 spin() 函数
    // client 节点会绑定到 context 上
    auto client = std::make_shared<Client>();

    // 5-1. 连接服务器，返回连接情况
    auto flag = client->connect_server();

    // 5-2. 查看连接情况，做出判断
    if(flag){
        
        // 发起异步服务调用，不阻塞，返回一个 Future 对象跟踪任务
        auto future = client->send_request(num1, num2);

        // spin_until_future_complete(...) 阻塞当前线程，直到两种情况之一发生：
        // 1. 返回 SUCCESS：收到服务器响应，但响应值 ≠ 有效数据，有可能服务器返回空
        // 2. 返回 INTERRUPTED：客户端输入 ctrl + c
        // 
        // 获得状态码
        auto status_code = rclcpp::spin_until_future_complete(client, future);
        
        // 1. 状态码为 SUCCESS（正常收到服务器响应，但响应值 ≠ 有效数据，有可能服务器返回空）
        if(status_code == rclcpp::FutureReturnCode::SUCCESS){
            
            // 响应对象（nullptr：服务器响应为空；!nullptr：收到有效响应）
            auto response = future.get();
            
            // 服务器正确响应
            if(response != nullptr){

                RCLCPP_INFO(
                    client->get_logger(),
                    "响应成功！sum = %d",
                    response->sum
                );

            }


            else{

                RCLCPP_ERROR(
                    client->get_logger(),
                    "收到空响应，服务端异常！"
                );

            }

        } 
        // 2. 状态码为 INTERRUPTED（客户端输入 ctrl + c）
        else{

            RCLCPP_ERROR(client->get_logger(), "客户端出发 ctrl + c，终止了请求");

        }

    }
    // Ctrl+C触发context关闭标记，节点通信操作失效，不用节点logger
    else{

        RCLCPP_ERROR(rclcpp::get_logger("rclcpp"), "服务器连接失败，程序退出！");
        
    }

    // 6. 释放资源
    // context 被销毁
    rclcpp::shutdown();

    return 0;

}