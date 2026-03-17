cmake_minimum_required(VERSION 3.20)
project(Gravity)

set(CMAKE_CXX_STANDARD 17)

find_package(glfw3 REQUIRED)

add_executable(Gravity
        main.cpp
        glad.c
)

target_include_directories(Gravity PRIVATE include)

target_link_libraries(Gravity
        glfw
        "-framework OpenGL"
)