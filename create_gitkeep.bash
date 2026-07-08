#!/bin/bash
# 写在脚本首行，告诉系统直接运行该文件时使用 bash 解释器

# 脚本作用：
# Git 不会上传无文件的空目录，添加 .gitkeep 后目录结构可完整提交至 GitHub
# .gitkeep 仅作版本控制占位，不会影响编译、代码运行

# 使用流程：
# 1. 将脚本放在项目根目录
# 2. 授权：chmod +x create_gitkeep.bash
# 3. 运行：./create_gitkeep.bash

# find .                 从当前目录递归检索全部内容
# -type d                只筛选文件夹
# -empty                 仅匹配内部完全空白、无任何文件的文件夹
# -exec touch {}/.gitkeep \; 对每个空目录新建.gitkeep文件
# {}                     find占位符，代表当前匹配到的空文件夹路径
# \;                     -exec指令的结束标记，固定语法

find . -type d -empty -exec touch {}/.gitkeep \;

echo "✅ 执行完毕，所有空目录已生成.gitkeep占位文件"