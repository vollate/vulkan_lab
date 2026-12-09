cmake_minimum_required(VERSION 3.20)
project(18_vertex_input LANGUAGES CXX)

include(../cmake/VulkanLab.cmake)
vulkan_lab(${PROJECT_NAME} GLM SHADERS vert frag)
