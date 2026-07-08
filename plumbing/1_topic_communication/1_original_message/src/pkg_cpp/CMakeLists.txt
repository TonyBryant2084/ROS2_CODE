cmake_minimum_required(VERSION 3.8)
project(pkg_cpp)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)

# 1. 添加可执行目标，并指定对应的源文件
add_executable(publisher src/publisher.cpp)
add_executable(subscriber src/subscriber.cpp)

target_include_directories(publisher PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>)
target_compile_features(publisher PUBLIC c_std_99 cxx_std_17)  # Require C99 and C++17

# 2. 为指定的可执行文件添加依赖功能包
ament_target_dependencies(
  publisher
  "rclcpp"
  "std_msgs"
)
ament_target_dependencies(
  subscriber
  "rclcpp"
  "std_msgs"
)

# 3. 将编译生成的可执行文件安装到指定目录
install(
  TARGETS publisher subscriber
  DESTINATION lib/${PROJECT_NAME}
)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  # the following line skips the linter which checks for copyrights
  # comment the line when a copyright and license is added to all source files
  set(ament_cmake_copyright_FOUND TRUE)
  # the following line skips cpplint (only works in a git repo)
  # comment the line when this package is in a git repo and when
  # a copyright and license is added to all source files
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()
