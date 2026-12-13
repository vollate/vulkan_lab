#include "triangle.hpp"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <format>
#include <iostream>
#include <set>
#include <stdexcept>
#include <vector>

namespace {
std::vector<vk::ExtensionProperties> get_support_vulkan_extensions() {
  auto extensions = vk::enumerateInstanceExtensionProperties();
  std::cout << "Available Vulkan instance extensions:\n";
  for (const auto &extension : extensions) {
    std::cout << '\t' << extension.extensionName.data() << "\tversion:\t"
              << extension.specVersion << '\n';
  }
  return extensions;
}

const std::vector<const char *> validation_layers = {
    "VK_LAYER_KHRONOS_validation"};

#ifdef NDEBUG
constexpr bool enable_validation_layers = false;
#else
constexpr bool enable_validation_layers = true;
#endif

bool check_validation_layer_support() {
  const auto available_layers = vk::enumerateInstanceLayerProperties();
  for (const char *layer_name : validation_layers) {
    if (!std::ranges::any_of(available_layers, [layer_name](const auto &layer) {
          return std::strcmp(layer_name, layer.layerName.data()) == 0;
        })) {
      return false;
    }
  }
  return true;
}

bool has_extension(const std::vector<vk::ExtensionProperties> &extensions,
                   const char *name) {
  return std::ranges::any_of(extensions, [name](const auto &extension) {
    return std::strcmp(name, extension.extensionName.data()) == 0;
  });
}

std::vector<const char *> get_required_instance_extensions() {
  uint32_t glfw_extension_count = 0;
  const char **glfw_extensions =
      glfwGetRequiredInstanceExtensions(&glfw_extension_count);
  if (!glfw_extensions) {
    throw std::runtime_error("GLFW could not find Vulkan surface extensions");
  }

  std::vector<const char *> extensions(glfw_extensions,
                                       glfw_extensions + glfw_extension_count);
  const auto supported_extensions = get_support_vulkan_extensions();
  for (const char *name : extensions) {
    if (!has_extension(supported_extensions, name)) {
      throw std::runtime_error(
          std::format("Unsupported Vulkan instance extension: {}", name));
    }
  }

  // Portability subset depends on properties2 when using Vulkan 1.0.
  if (has_extension(supported_extensions,
                    VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME)) {
    extensions.push_back(
        VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME);
  }

#ifdef __APPLE__
  extensions.push_back(VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME);
#endif
  if (enable_validation_layers) {
    extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
  }
  return extensions;
}

std::vector<const char *>
get_required_device_extensions(vk::PhysicalDevice device) {
  // Use the extension name directly; its macro lives in the beta header.
  constexpr const char *portability_subset = "VK_KHR_portability_subset";
  const auto supported_extensions = device.enumerateDeviceExtensionProperties();

  std::vector<const char *> extensions{vk::KHRSwapchainExtensionName};
  // Vulkan requires this device extension to be enabled if advertised.
  if (has_extension(supported_extensions, portability_subset)) {
    extensions.push_back(portability_subset);
  }
  return extensions;
}

VKAPI_ATTR VkBool32 VKAPI_CALL debug_callback(
    VkDebugUtilsMessageSeverityFlagBitsEXT, VkDebugUtilsMessageTypeFlagsEXT,
    const VkDebugUtilsMessengerCallbackDataEXT *callback_data,
    void *) noexcept {
  std::fprintf(stderr, "Vulkan validation: %s\n", callback_data->pMessage);
  return VK_FALSE;
}

vk::DebugUtilsMessengerCreateInfoEXT make_debug_messenger_create_info() {
  using Severity = vk::DebugUtilsMessageSeverityFlagBitsEXT;
  using Type = vk::DebugUtilsMessageTypeFlagBitsEXT;

  vk::DebugUtilsMessengerCreateInfoEXT create_info{};
  create_info.messageSeverity =
      Severity::eVerbose | Severity::eWarning | Severity::eError;
  create_info.messageType =
      Type::eGeneral | Type::eValidation | Type::ePerformance;
  // The loader invokes this callback through the C ABI.
  create_info.pfnUserCallback =
      reinterpret_cast<decltype(create_info.pfnUserCallback)>(debug_callback);
  return create_info;
}

} // namespace

void HelloTriangleApplication::run() {
  init_window();
  try {
    init_vulkan();
    main_looop();
  } catch (...) {
    cleanup();
    throw;
  }
  cleanup();
}

void HelloTriangleApplication::init_window() {
  glfwSetErrorCallback([](int code, const char *message) {
    std::cerr << "GLFW error " << code << ": " << message << '\n';
  });
#if defined(__linux__) && defined(GLFW_PLATFORM_X11)
  // Until we present a frame, Wayland won't map the empty window.
  const char *display = std::getenv("DISPLAY");
  if (display && *display && glfwPlatformSupported(GLFW_PLATFORM_X11)) {
    glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);
  }
#endif
#ifdef __APPLE__
  // Use the linked Vulkan loader rather than searching for a system dylib.
  glfwInitVulkanLoader(vkGetInstanceProcAddr);
#endif
  if (!glfwInit()) {
    throw std::runtime_error("Failed to initialize GLFW");
  }
#if defined(__linux__) && defined(GLFW_PLATFORM_WAYLAND)
  if (glfwGetPlatform() == GLFW_PLATFORM_WAYLAND) {
    glfwTerminate();
    throw std::runtime_error(
        "This empty window needs X11/XWayland until it presents a frame");
  }
#endif
  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
  glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
  window_ = glfwCreateWindow(800, 600, "Vulkan", nullptr, nullptr);
  if (!window_) {
    glfwTerminate();
    throw std::runtime_error("Failed to create the Vulkan window");
  }
}

void HelloTriangleApplication::init_vulkan() {
  create_instance();
  setup_debug_messenger();
  create_surface();
  pick_physical_device();
  create_logical_device();
  create_swap_chain();
  create_image_views();
  create_graphics_pipeline();
}

void HelloTriangleApplication::create_instance() {
  if (enable_validation_layers && !check_validation_layer_support()) {
    throw std::runtime_error("validation layers requested, but not available!");
  }

  vk::ApplicationInfo app_info{};
  app_info.pApplicationName = "Hello Triangle";
  app_info.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
  app_info.pEngineName = "No Engine";
  app_info.engineVersion = VK_MAKE_VERSION(1, 0, 0);
  app_info.apiVersion = VK_API_VERSION_1_0;

  vk::InstanceCreateInfo create_info{};
  create_info.pApplicationInfo = &app_info;

  const auto extensions = get_required_instance_extensions();
#ifdef __APPLE__
  create_info.flags |= vk::InstanceCreateFlagBits::eEnumeratePortabilityKHR;
#endif
  create_info.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
  create_info.ppEnabledExtensionNames = extensions.data();

  // Keep the pNext data alive until vkCreateInstance returns.
  const auto debug_create_info = make_debug_messenger_create_info();
  if (enable_validation_layers) {
    create_info.enabledLayerCount =
        static_cast<uint32_t>(validation_layers.size());
    create_info.ppEnabledLayerNames = validation_layers.data();
    create_info.pNext = &debug_create_info;
  }

  vk::Instance instance{};
  const auto result = vk::createInstance(&create_info, nullptr, &instance);
  if (result != vk::Result::eSuccess) {
    throw std::runtime_error(std::format("Failed to create Vulkan instance: {}",
                                         vk::to_string(result)));
  }
  instance_ = instance;
}

void HelloTriangleApplication::setup_debug_messenger() {
  if (!enable_validation_layers) {
    return;
  }

  const auto create_info = make_debug_messenger_create_info();

  // Resolve the extension entry point at runtime rather than linking it.
  const auto create_messenger =
      reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
          instance_.getProcAddr("vkCreateDebugUtilsMessengerEXT"));
  if (!create_messenger) {
    throw std::runtime_error("Vulkan debug messenger creation is unavailable");
  }

  const VkDebugUtilsMessengerCreateInfoEXT &raw_info = create_info;
  VkDebugUtilsMessengerEXT messenger{};
  const auto result = static_cast<vk::Result>(create_messenger(
      static_cast<VkInstance>(instance_), &raw_info, nullptr, &messenger));
  if (result != vk::Result::eSuccess) {
    throw std::runtime_error(std::format(
        "Failed to create Vulkan debug messenger: {}", vk::to_string(result)));
  }
  debug_messenger_ = vk::DebugUtilsMessengerEXT{messenger};
}

void HelloTriangleApplication::pick_physical_device() {
  const auto devices = instance_.enumeratePhysicalDevices();
  if (devices.empty()) {
    throw std::runtime_error("no GPUs support vulkan");
  }

  for (const auto &device : devices) {
    const auto indices = find_queue_family(device);
    if (is_device_suitable(device, indices)) {
      physical_device_ = device;
      queue_families_ = indices;
      break;
    }
  }

  if (!physical_device_) {
    throw std::runtime_error("failed to find a suitable GPU!");
  }
}

void HelloTriangleApplication::create_logical_device() {
  const auto graphics_family = queue_families_.graphics_family_.value();
  const auto present_family = queue_families_.present_family_.value();
  const std::set<uint32_t> unique_queue_families{graphics_family,
                                                 present_family};
  std::vector<vk::DeviceQueueCreateInfo> queue_create_infos;

  float queue_priority = 1.0f;
  for (uint32_t queue_family : unique_queue_families) {
    vk::DeviceQueueCreateInfo queue_create_info{};
    queue_create_info.queueFamilyIndex = queue_family;
    queue_create_info.queueCount = 1;
    queue_create_info.pQueuePriorities = &queue_priority;
    queue_create_infos.push_back(queue_create_info);
  }

  vk::PhysicalDeviceFeatures device_features{};
  const auto extensions = get_required_device_extensions(physical_device_);

  vk::DeviceCreateInfo create_info{};
  create_info.pQueueCreateInfos = queue_create_infos.data();
  create_info.queueCreateInfoCount =
      static_cast<uint32_t>(queue_create_infos.size());

  create_info.pEnabledFeatures = &device_features;
  create_info.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
  create_info.ppEnabledExtensionNames = extensions.data();
  // Validation layers are enabled on the instance, not on the device.

  vk::Device device{};
  const auto result =
      physical_device_.createDevice(&create_info, nullptr, &device);
  if (result != vk::Result::eSuccess) {
    throw std::runtime_error(std::format("Failed to create logical device: {}",
                                         vk::to_string(result)));
  }
  device_ = device;

  graphics_queue_ = device_.getQueue(graphics_family, 0);
  present_queue_ = device_.getQueue(present_family, 0);
}

void HelloTriangleApplication::main_looop() {
  while (!glfwWindowShouldClose(window_)) {
    glfwWaitEvents(); // Switch to polling when the render loop draws frames.
  }
}

void HelloTriangleApplication::cleanup() {
  if (device_) {
    cleanup_swap_chain();
    device_.destroy();
  }
  if (surface_) {
    instance_.destroySurfaceKHR(surface_);
  }
  if (debug_messenger_) {
    const auto destroy_messenger =
        reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
            instance_.getProcAddr("vkDestroyDebugUtilsMessengerEXT"));
    if (destroy_messenger) {
      destroy_messenger(static_cast<VkInstance>(instance_),
                        static_cast<VkDebugUtilsMessengerEXT>(debug_messenger_),
                        nullptr);
    }
  }
  if (instance_) {
    instance_.destroy();
  }

  glfwDestroyWindow(window_);

  glfwTerminate();
}
