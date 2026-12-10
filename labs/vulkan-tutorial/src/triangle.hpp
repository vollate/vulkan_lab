#pragma once

#include <optional>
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
  void pick_physical_debice();
  void create_logical_device();
  void main_looop();
  void cleanup();

  GLFWwindow *window_ = nullptr;
  VkInstance instance_ = VK_NULL_HANDLE;
  VkDebugUtilsMessengerEXT debug_messenger_ = VK_NULL_HANDLE;
  VkPhysicalDevice physical_device_ = VK_NULL_HANDLE;
  VkDevice device_ = VK_NULL_HANDLE;
  VkQueue graphics_queue_ = VK_NULL_HANDLE;
};

struct QueueFamilyIndices {
  std::optional<uint32_t> graphics_family_;
  bool is_complete() { return graphics_family_.has_value(); }
};
