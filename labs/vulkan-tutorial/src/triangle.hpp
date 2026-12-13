#pragma once

#include <cstdint>
#include <optional>
#include <vector>
#include <vulkan/vulkan.hpp>

struct GLFWwindow;

struct QueueFamilyIndices {
  std::optional<uint32_t> graphics_family_;
  std::optional<uint32_t> present_family_;
  bool is_complete() const {
    return graphics_family_.has_value() && present_family_.has_value();
  }
};

struct SwapChainSupportDetails {
  vk::SurfaceCapabilitiesKHR capabilities;
  std::vector<vk::SurfaceFormatKHR> formats;
  std::vector<vk::PresentModeKHR> present_modes;

  bool is_adequate() const {
    return !formats.empty() && !present_modes.empty() &&
           (capabilities.supportedUsageFlags &
            vk::ImageUsageFlagBits::eColorAttachment);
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
  QueueFamilyIndices queue_families_;

  vk::SwapchainKHR swap_chain_{};
  std::vector<vk::Image> swap_chain_images_;
  vk::Format swap_chain_image_format_ = vk::Format::eUndefined;
  vk::Extent2D swap_chain_extent_{};
  std::vector<vk::ImageView> swap_chain_image_views_;

  void init_window();
  void init_vulkan();
  void create_instance();
  void setup_debug_messenger();
  void create_surface();
  void pick_physical_device();
  void create_logical_device();
  void create_swap_chain();
  void create_image_views();
  void create_graphics_pipeline();
  vk::UniqueShaderModule
  create_shader_module(const std::vector<uint32_t> &code) const;

  void main_looop();
  void cleanup_swap_chain();
  void cleanup();

  bool is_device_suitable(vk::PhysicalDevice device,
                          const QueueFamilyIndices &indices) const;
  QueueFamilyIndices find_queue_family(vk::PhysicalDevice device) const;
  SwapChainSupportDetails
  query_swap_chain_support(vk::PhysicalDevice device) const;
};
