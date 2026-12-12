#include "triangle.hpp"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <algorithm>
#include <array>
#include <limits>
#include <stdexcept>

namespace {
vk::SurfaceFormatKHR
choose_surface_format(const std::vector<vk::SurfaceFormatKHR> &formats) {
  constexpr vk::SurfaceFormatKHR preferred{vk::Format::eB8G8R8A8Srgb,
                                           vk::ColorSpaceKHR::eSrgbNonlinear};
  if (std::ranges::find(formats, preferred) != formats.end()) {
    return preferred;
  }
  return formats.front();
}

vk::PresentModeKHR
choose_present_mode(const std::vector<vk::PresentModeKHR> &modes) {
  if (std::ranges::find(modes, vk::PresentModeKHR::eMailbox) != modes.end()) {
    return vk::PresentModeKHR::eMailbox;
  }
  // FIFO is guaranteed even when the display cannot use mailbox mode.
  return vk::PresentModeKHR::eFifo;
}

vk::Extent2D choose_swap_extent(const vk::SurfaceCapabilitiesKHR &capabilities,
                                GLFWwindow *window) {
  if (capabilities.currentExtent.width !=
      std::numeric_limits<uint32_t>::max()) {
    return capabilities.currentExtent;
  }

  // Framebuffer pixels can differ from window coordinates on HiDPI displays.
  int width = 0, height = 0;
  glfwGetFramebufferSize(window, &width, &height);
  const auto &min = capabilities.minImageExtent;
  const auto &max = capabilities.maxImageExtent;
  return {std::clamp(static_cast<uint32_t>(width), min.width, max.width),
          std::clamp(static_cast<uint32_t>(height), min.height, max.height)};
}

vk::CompositeAlphaFlagBitsKHR
choose_composite_alpha(vk::CompositeAlphaFlagsKHR supported) {
  using Alpha = vk::CompositeAlphaFlagBitsKHR;
  for (auto mode : {Alpha::eOpaque, Alpha::ePreMultiplied,
                    Alpha::ePostMultiplied, Alpha::eInherit}) {
    if (supported & mode) {
      return mode;
    }
  }
  throw std::runtime_error("No supported composite alpha mode");
}
} // namespace

void HelloTriangleApplication::create_swap_chain() {
  const auto support = query_swap_chain_support(physical_device_);
  if (!support.is_adequate()) {
    throw std::runtime_error("Surface no longer supports a usable swap chain");
  }

  const auto &capabilities = support.capabilities;
  const auto format = choose_surface_format(support.formats);
  const auto extent = choose_swap_extent(capabilities, window_);
  if (extent.width == 0 || extent.height == 0) {
    throw std::runtime_error(
        "Cannot create a swap chain for a zero-sized surface");
  }

  // Request one extra image when possible. A maximum of zero means no limit.
  uint32_t image_count = capabilities.minImageCount + 1;
  if (capabilities.maxImageCount != 0) {
    image_count = std::min(image_count, capabilities.maxImageCount);
  }

  vk::SwapchainCreateInfoKHR create_info{};
  create_info.surface = surface_;
  create_info.minImageCount = image_count;
  create_info.imageFormat = format.format;
  create_info.imageColorSpace = format.colorSpace;
  create_info.imageExtent = extent;
  create_info.imageArrayLayers = 1;
  create_info.imageUsage = vk::ImageUsageFlagBits::eColorAttachment;

  const std::array families{queue_families_.graphics_family_.value(),
                            queue_families_.present_family_.value()};
  if (families[0] != families[1]) {
    // Avoid explicit ownership transfers between graphics and presentation.
    create_info.imageSharingMode = vk::SharingMode::eConcurrent;
    create_info.setQueueFamilyIndices(families);
  } else {
    create_info.imageSharingMode = vk::SharingMode::eExclusive;
  }

  create_info.preTransform = capabilities.currentTransform;
  create_info.compositeAlpha =
      choose_composite_alpha(capabilities.supportedCompositeAlpha);
  create_info.presentMode = choose_present_mode(support.present_modes);
  create_info.clipped = true;

  swap_chain_ = device_.createSwapchainKHR(create_info);
  swap_chain_images_ = device_.getSwapchainImagesKHR(swap_chain_);
  swap_chain_image_format_ = format.format;
  swap_chain_extent_ = extent;
}

void HelloTriangleApplication::create_image_views() {
  vk::ImageViewCreateInfo create_info{};
  create_info.viewType = vk::ImageViewType::e2D;
  create_info.format = swap_chain_image_format_;
  // Keep the default identity swizzle and expose just mip 0 and array layer 0.
  create_info.subresourceRange.aspectMask = vk::ImageAspectFlagBits::eColor;
  create_info.subresourceRange.levelCount = 1;
  create_info.subresourceRange.layerCount = 1;

  // Only record successful creations so cleanup also works on partial failure.
  swap_chain_image_views_.reserve(swap_chain_images_.size());
  for (auto image : swap_chain_images_) {
    create_info.image = image;
    swap_chain_image_views_.push_back(device_.createImageView(create_info));
  }
}

void HelloTriangleApplication::cleanup_swap_chain() {
  // We own the views, but the swap chain owns the images themselves.
  for (auto view : swap_chain_image_views_) {
    device_.destroyImageView(view);
  }
  swap_chain_image_views_.clear();
  swap_chain_images_.clear();
  if (swap_chain_) {
    device_.destroySwapchainKHR(swap_chain_);
    swap_chain_ = nullptr;
  }
}
