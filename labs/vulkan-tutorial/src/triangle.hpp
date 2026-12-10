#pragma once

#include <optional>
#include <vulkan/vulkan.hpp>

struct GLFWwindow;

struct QueueFamilyIndices {
  std::optional<uint32_t> graphics_family_;
  std::optional<uint32_t> present_family_;
  bool is_complete() {
    return graphics_family_.has_value() && present_family_.has_value();
  }
};

class HelloTriangleApplication {
public:
  void run();

private:
  GLFWwindow *window_ = nullptr;
  vk::Instance instance_{};
  vk::DebugUtilsMessengerEXT debug_messenger_{};
  vk::PhysicalDevice physical_device_{};
  vk::Device device_{};
  vk::Queue graphics_queue_{};
  vk::Queue present_queue_{};
  vk::SurfaceKHR surface_{};

  void init_window();
  void init_vulkan();
  void create_instance();
  void setup_debug_messenger();
  void pick_physical_debice();
  void create_logical_device();

  void create_surface();

  void main_looop();
  void cleanup();

  bool is_device_suitable(vk::PhysicalDevice device);
  QueueFamilyIndices find_queue_family(vk::PhysicalDevice device);
};
