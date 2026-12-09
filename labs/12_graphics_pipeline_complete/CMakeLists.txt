cmake_minimum_required(VERSION 3.20)
project(12_graphics_pipeline_complete LANGUAGES CXX)

include(../cmake/VulkanLab.cmake)
vulkan_lab(${PROJECT_NAME} SHADERS vert frag)
