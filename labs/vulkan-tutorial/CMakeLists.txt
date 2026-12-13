cmake_minimum_required(VERSION 3.20)
project(vulkan_lab LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Vulkan REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(tinyobjloader CONFIG REQUIRED)
find_path(STB_INCLUDE_DIR stb_image.h PATH_SUFFIXES stb REQUIRED)

add_executable(vulkan_lab src/main.cpp src/triangle-init.cpp
                          src/triangle-surface.cpp src/triangle-swapchain.cpp
                          src/triangle-pipeline.cpp)
target_compile_features(vulkan_lab PRIVATE cxx_std_20)
target_include_directories(vulkan_lab PRIVATE "${STB_INCLUDE_DIR}")
target_link_libraries(vulkan_lab PRIVATE Vulkan::Vulkan glfw glm::glm
                                         tinyobjloader::tinyobjloader)

# Each shader is added once the corresponding chapter needs it.
file(
  GLOB
  shaders
  CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/shader.vert"
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/shader.frag"
  "${CMAKE_CURRENT_SOURCE_DIR}/shaders/shader.comp")
foreach(shader IN LISTS shaders)
  find_program(GLSLC glslc REQUIRED)
  get_filename_component(stage "${shader}" LAST_EXT)
  string(SUBSTRING "${stage}" 1 -1 stage)
  set(out "${CMAKE_CURRENT_BINARY_DIR}/shaders/${stage}.spv")
  add_custom_command(
    OUTPUT "${out}"
    COMMAND ${CMAKE_COMMAND} -E make_directory
            "${CMAKE_CURRENT_BINARY_DIR}/shaders"
    COMMAND "${GLSLC}" --target-env=vulkan1.0 "${shader}" -o "${out}"
    DEPENDS "${shader}"
    VERBATIM)
  list(APPEND binaries "${out}")
endforeach()
if(shaders)
  add_custom_target(compile_shaders DEPENDS ${binaries})
  add_dependencies(vulkan_lab compile_shaders)
endif()

set(tutorial "${CMAKE_CURRENT_SOURCE_DIR}/../../VulkanTutorial")
configure_file("${tutorial}/images/texture.jpg" textures/texture.jpg COPYONLY)
configure_file("${tutorial}/resources/viking_room.obj" models/viking_room.obj
               COPYONLY)
configure_file("${tutorial}/resources/viking_room.png" textures/viking_room.png
               COPYONLY)

# The Nix shell may supply a launcher to make host Vulkan drivers visible.
set(run_launcher "$ENV{VULKAN_LAB_RUN_LAUNCHER}")
add_custom_target(
  run ALL
  COMMAND ${run_launcher} "$<TARGET_FILE:vulkan_lab>"
  DEPENDS vulkan_lab
  WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
  USES_TERMINAL VERBATIM)
