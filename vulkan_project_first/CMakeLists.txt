cmake_minimum_required(VERSION 3.20)
project(vulkan_project_first)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Vulkan REQUIRED)
find_package(glfw3 REQUIRED)
find_package(glm REQUIRED)
find_package(SDL2 REQUIRED)

add_executable(vulkan_project_first
        src/main.cpp
        src/include/glfw_guard.hpp)

target_compile_definitions(vulkan_project_first PRIVATE VULKAN_HPP_NO_STRUCT_CONSTRUCTORS)
target_compile_definitions(vulkan_project_first PRIVATE GLFW_INCLUDE_VULKAN)

target_link_libraries(vulkan_project_first PRIVATE
        Vulkan::Vulkan
        glfw
        glm::glm
        SDL2::SDL2
)
