#include "triangle.hpp"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <format>
#include <stdexcept>

QueueFamilyIndices
HelloTriangleApplication::find_queue_family(vk::PhysicalDevice device) {
  QueueFamilyIndices indices;
  const auto queue_families = device.getQueueFamilyProperties();

  for (uint32_t i = 0; i < queue_families.size(); ++i) {
    if (queue_families[i].queueFlags & vk::QueueFlagBits::eGraphics) {
      indices.graphics_family_ = i;
    }

    vk::Bool32 present_support = false;
    const auto result =
        device.getSurfaceSupportKHR(i, surface_, &present_support);
    if (result != vk::Result::eSuccess) {
      throw std::runtime_error(std::format("Failed to query surface support: {}",
                                           vk::to_string(result)));
    }

    if (present_support) {
      indices.present_family_ = i;
    }

    if (indices.is_complete()) {
      break;
    }
  }

  return indices;
}

bool HelloTriangleApplication::is_device_suitable(vk::PhysicalDevice device) {
  return find_queue_family(device).is_complete();
}

void HelloTriangleApplication::create_surface() {
  // GLFW exposes the C Vulkan ABI even when we use Vulkan-Hpp elsewhere.
  VkSurfaceKHR surface{};
  const auto result = static_cast<vk::Result>(glfwCreateWindowSurface(
      static_cast<VkInstance>(instance_), window_, nullptr, &surface));
  if (result != vk::Result::eSuccess) {
    throw std::runtime_error(std::format("Failed to create window surface: {}",
                                         vk::to_string(result)));
  }
  surface_ = vk::SurfaceKHR{surface};
}
