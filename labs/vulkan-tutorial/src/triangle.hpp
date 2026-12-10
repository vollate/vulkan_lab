#pragma once

#include <vulkan/vulkan_core.h>

struct GLFWwindow;

class HelloTriangleApplication {
public:
  void run();

private:
  void init_window();
  void init_vulkan();
  void create_instance();
  void setup_debug_messenger();
  void main_looop();
  void cleanup();

  GLFWwindow *window_ = nullptr;
  VkInstance instance_ = VK_NULL_HANDLE;
  VkDebugUtilsMessengerEXT debug_messenger_ = VK_NULL_HANDLE;
};
