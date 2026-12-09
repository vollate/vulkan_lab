cmake_minimum_required(VERSION 3.20)
project(26_texture_mapping LANGUAGES CXX)

include(../cmake/VulkanLab.cmake)
vulkan_lab(${PROJECT_NAME} GLM TEXTURE SHADERS vert frag)
