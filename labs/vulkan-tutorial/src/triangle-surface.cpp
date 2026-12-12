#include "triangle.hpp"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <algorithm>
#include <format>
#include <stdexcept>
#include <string_view>

namespace {
bool check_device_extension_support(vk::PhysicalDevice device) {
  const auto extensions = device.enumerateDeviceExtensionProperties();
  return std::ranges::any_of(extensions, [](const auto &extension) {
    return std::string_view{extension.extensionName.data()} ==
           vk::KHRSwapchainExtensionName;
  });
}
} // namespace

QueueFamilyIndices
HelloTriangleApplication::find_queue_family(vk::PhysicalDevice device) const {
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
      throw std::runtime_error(std::format(
          "Failed to query surface support: {}", vk::to_string(result)));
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

bool HelloTriangleApplication::is_device_suitable(
    vk::PhysicalDevice device, const QueueFamilyIndices &indices) const {
  if (!indices.is_complete() || !check_device_extension_support(device)) {
    return false;
  }
  return query_swap_chain_support(device).is_adequate();
}

SwapChainSupportDetails HelloTriangleApplication::query_swap_chain_support(
    vk::PhysicalDevice device) const {
  return {device.getSurfaceCapabilitiesKHR(surface_),
          device.getSurfaceFormatsKHR(surface_),
          device.getSurfacePresentModesKHR(surface_)};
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
