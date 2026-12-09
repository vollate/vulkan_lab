cmake_minimum_required(VERSION 3.20)
project(16_frames_in_flight LANGUAGES CXX)

include(../cmake/VulkanLab.cmake)
vulkan_lab(${PROJECT_NAME} SHADERS vert frag)
