# Shared build rules; each numbered directory is also a standalone CMake project.
function(vulkan_lab name)
  cmake_parse_arguments(LAB "GLM;TEXTURE;MODEL" "" "SHADERS" ${ARGN})
  find_package(Vulkan REQUIRED)
  find_package(glfw3 CONFIG REQUIRED)
  set(src "${CMAKE_CURRENT_SOURCE_DIR}/main.cpp")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${src}")
  file(SIZE "${src}" size)
  if(size EQUAL 0)
    set(src "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/empty_lab.cpp")
  endif()
  add_executable(${name} "${src}")
  target_compile_features(${name} PRIVATE cxx_std_17)
  target_link_libraries(${name} PRIVATE Vulkan::Vulkan glfw)

  if(LAB_GLM)
    find_package(glm CONFIG REQUIRED)
    target_link_libraries(${name} PRIVATE glm::glm)
  endif()

  foreach(stage IN LISTS LAB_SHADERS)
    set(src "${CMAKE_CURRENT_SOURCE_DIR}/shaders/shader.${stage}")
    set(out "${CMAKE_CURRENT_BINARY_DIR}/shaders/${stage}.spv")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${src}")
    file(SIZE "${src}" size)
    if(size EQUAL 0)
      file(REMOVE "${out}")
      continue()
    endif()
    find_program(GLSLC glslc REQUIRED)
    add_custom_command(OUTPUT "${out}"
      COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/shaders"
      COMMAND "${GLSLC}" --target-env=vulkan1.0 "${src}" -o "${out}"
      DEPENDS "${src}" VERBATIM)
    list(APPEND outputs "${out}")
  endforeach()
  if(outputs)
    add_custom_target(${name}_shaders DEPENDS ${outputs})
    add_dependencies(${name} ${name}_shaders)
  endif()

  if(LAB_TEXTURE OR LAB_MODEL)
    find_path(STB_INCLUDE_DIR stb_image.h PATH_SUFFIXES stb REQUIRED)
    target_include_directories(${name} PRIVATE "${STB_INCLUDE_DIR}")
    set(tutorial "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../VulkanTutorial")
    if(LAB_MODEL)
      find_package(tinyobjloader CONFIG REQUIRED)
      target_link_libraries(${name} PRIVATE tinyobjloader::tinyobjloader)
      configure_file("${tutorial}/resources/viking_room.obj" models/viking_room.obj COPYONLY)
      configure_file("${tutorial}/resources/viking_room.png" textures/viking_room.png COPYONLY)
    else()
      configure_file("${tutorial}/images/texture.jpg" textures/texture.jpg COPYONLY)
    endif()
  endif()
  # Only standalone builds launch the program. Run next to shaders and assets.
  if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    add_custom_target(run ALL
      COMMAND "$<TARGET_FILE:${name}>"
      DEPENDS ${name}
      WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
      USES_TERMINAL VERBATIM)
  endif()
endfunction()
