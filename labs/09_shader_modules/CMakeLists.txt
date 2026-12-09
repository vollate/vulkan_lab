cmake_minimum_required(VERSION 3.20)
project(09_shader_modules LANGUAGES CXX)

include(../cmake/VulkanLab.cmake)
vulkan_lab(${PROJECT_NAME} SHADERS vert frag)
