cmake_minimum_required(VERSION 3.20)
project(vulkan_compute LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
find_package(Vulkan REQUIRED)
find_program(GLSLC glslc REQUIRED)

set(shader "${CMAKE_CURRENT_SOURCE_DIR}/shaders/vector_add.comp")
set(spirv "${CMAKE_CURRENT_BINARY_DIR}/shaders/vector_add.spv")
add_custom_command(
  OUTPUT "${spirv}"
  COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/shaders"
  COMMAND "${GLSLC}" --target-env=vulkan1.0 "${shader}" -o "${spirv}"
  DEPENDS "${shader}"
  VERBATIM)

add_executable(vulkan_compute src/main.cpp src/compute-init.cpp
                              src/compute-buffer.cpp src/compute-pipeline.cpp
                              src/compute-command.cpp "${spirv}")
target_compile_features(vulkan_compute PRIVATE cxx_std_20)
target_link_libraries(vulkan_compute PRIVATE Vulkan::Vulkan)

# Match the tutorial's build-and-run convention, including the Nix host launcher.
set(run_launcher "$ENV{VULKAN_LAB_RUN_LAUNCHER}")
add_custom_target(
  run ALL
  COMMAND ${run_launcher} "$<TARGET_FILE:vulkan_compute>"
  DEPENDS vulkan_compute
  WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
  USES_TERMINAL VERBATIM)

enable_testing()
add_test(NAME vector_add COMMAND ${run_launcher} "$<TARGET_FILE:vulkan_compute>")
