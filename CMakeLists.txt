cmake_minimum_required(VERSION 3.20)
project(Gravity)

set(CMAKE_CXX_STANDARD 17)

# Add OpenGL
find_package(OpenGL REQUIRED)

# GLFW
find_package(glfw3 REQUIRED)

# GLM
find_package(glm REQUIRED)

# GLAD
add_library(glad STATIC glad.c)
target_include_directories(glad PUBLIC include)

# Your executable
add_executable(Gravity main.cpp)

# Include directories
target_include_directories(Gravity PRIVATE
        ${OPENGL_INCLUDE_DIRS}
        ${GLFW_INCLUDE_DIRS}
        ${GLM_INCLUDE_DIRS}
        include
)

# Link libraries
target_link_libraries(Gravity
        glfw
        glad
        ${OPENGL_LIBRARIES}
)