cmake_minimum_required(VERSION 3.20)
project(00_base_code LANGUAGES CXX)

include(../cmake/VulkanLab.cmake)
vulkan_lab(${PROJECT_NAME})
