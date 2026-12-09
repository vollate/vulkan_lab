cmake_minimum_required(VERSION 3.20)
project(27_depth_buffering LANGUAGES CXX)

include(../cmake/VulkanLab.cmake)
vulkan_lab(${PROJECT_NAME} GLM TEXTURE SHADERS vert frag)
