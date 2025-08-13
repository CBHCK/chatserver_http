cmake_minimum_required(VERSION 3.0)
project(testmuduo)

# 配置头文件搜索路径
# include_directories()
# 配置库文件搜索路径
# link_directories()

# 设置需要编译的源文件列表
set(SRC_LIST ./muduo_server.cpp)

# 设置可执行文件最终存储的路径 PROJECT_SOURCE_DIR变量指的是CMakeLists.txt文件所在的目录，也就是项目的源代码目录。
set(EXECUTABLE_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/bin)

# 把.指定路径下的所有源文件名字放入变量名SRC_LIST里面
# aux_source_directory(. SRC_LIST)

# 表示生成可执行文件server，由SRC_LIST变量所定义的源文件编译而来
add_executable(server ${SRC_LIST})
# 表示server这个目标程序，需要连接muduo_net muduo_base pthread这三个库文件
target_link_libraries(server muduo_net muduo_base pthread)

# CMAKE_SOURCE_DIR 指向最顶层的 CMakeLists.txt 文件所在的目录，即整个项目的根目录。这里就是/MyProject
# PROJECT_SOURCE_DIR 指向包含最近一次调用 project() 命令的 CMakeLists.txt 文件的目录。
# 注意子文件夹下面可能没有调用project()
# /MyProject (根目录)
# |-- CMakeLists.txt       # 最顶层的 CMakeLists.txt
# |-- lib
# |   |-- CMakeLists.txt   # lib 目录的 CMakeLists.txt
# |       # project()        # 没有定义子项目 PROJECT_SOURCE_DIR还是/MyProject
# |-- app
#     |-- CMakeLists.txt   # app 目录的 CMakeLists.txt
#         project()        # 定义了另一个子项目 PROJECT_SOURCE_DIR是/MyProject/app