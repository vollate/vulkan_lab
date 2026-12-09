cmake_minimum_required(VERSION 3.20)
project(24_texture_image LANGUAGES CXX)

include(../cmake/VulkanLab.cmake)
vulkan_lab(${PROJECT_NAME} GLM TEXTURE SHADERS vert frag)
