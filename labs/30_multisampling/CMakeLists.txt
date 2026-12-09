cmake_minimum_required(VERSION 3.20)
project(30_multisampling LANGUAGES CXX)

include(../cmake/VulkanLab.cmake)
vulkan_lab(${PROJECT_NAME} GLM MODEL SHADERS vert frag)
