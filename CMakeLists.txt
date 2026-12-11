# https://subingwen.cn/cmake/CMake-primer/index.html
# line comment

cmake_minimum_required(VERSION 3.31.6)

# project(chapter02)

# project name
project(chapter001 LANGUAGES C)

#[[ multiple line comment
PROJECT_SOURCE_DIR宏对应的值就是我们在使用cmake命令时，后面紧跟的目录，一般是工程的根目录。
PROJECT_BINARY_DIR: 执行cmake命令时所在的目录，一般是工程的根目录下的build目录。
CMAKE_CURRENT_SOURCE_DIR: 当前处理的CMakeLists.txt所在的路径。
CMAKE_CURRENT_BINARY_DIR: target编译目录。
EXECUTABLE_OUTPUT_PATH: 可执行文件的输出目录。
LIBRARY_OUTPUT_PATH: 库文件的输出目录。
PROJECT_NAME: 工程名，使用project命令定义。
CMAKE_BINARY_DIR: 执行cmake命令的目录，一般是工程的根目录下的build目录。
]]

# source file
file(GLOB MAIN_SRC ${CMAKE_CURRENT_SOURCE_DIR}/src/*.c)

# EXECUTABLE_OUTPUT_PATH
set(EXECUTABLE_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/bin)

# LIBRARY_OUTPUT_PATH
set(LIBRARY_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/lib)

# custom define MICRO
add_definitions(-DDEBUG)

# set c standard
# set(CMAKE_C_STANDARD 23)
# set c standard required
# set(CMAKE_C_STANDARD_REQUIRED ON)
# (可选) enable 编译器扩展（如 GNU 扩展）
# set(CMAKE_C_EXTENSIONS ON)

# every taget can have its own compile features, so we can set the c standard for each target
# add executable(target name source file list, separate by space or simecolon)
add_executable(app "${PROJECT_SOURCE_DIR}/src/main.c")
target_compile_features(app PRIVATE c_std_23)

target_include_directories(app PRIVATE ${PROJECT_SOURCE_DIR}/include)
# add library(target name library type source file list)
target_link_libraries(app PRIVATE pthread)