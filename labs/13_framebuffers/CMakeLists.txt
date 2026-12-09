cmake_minimum_required(VERSION 3.20)
project(13_framebuffers LANGUAGES CXX)

include(../cmake/VulkanLab.cmake)
vulkan_lab(${PROJECT_NAME} SHADERS vert frag)
