#include "triangle.hpp"

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <format>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace {
std::vector<VkExtensionProperties> get_support_vulkan_extensions() {
  uint32_t count = 0;
  vkEnumerateInstanceExtensionProperties(nullptr, &count, nullptr);
  std::vector<VkExtensionProperties> extensions(count);
  vkEnumerateInstanceExtensionProperties(nullptr, &count, extensions.data());
  std::cout << "device avaiable extensions:\n";
  for (const auto &extension : extensions) {
    std::cout << '\t' << extension.extensionName << "\tversion:\t"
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
  uint32_t layer_count = 0;
  if (vkEnumerateInstanceLayerProperties(&layer_count, nullptr) != VK_SUCCESS) {
    return false;
  }

  std::vector<VkLayerProperties> available_layers(layer_count);
  if (vkEnumerateInstanceLayerProperties(
          &layer_count, available_layers.data()) != VK_SUCCESS) {
    return false;
  }

  for (const auto layer_name : validation_layers) {
    if (available_layers.end() ==
        std::find_if(available_layers.begin(), available_layers.end(),
                     [layer_name](const auto &properity) {
                       return 0 == std::strcmp(layer_name, properity.layerName);
                     })) {
      return false;
    }
  }
  return true;
}

bool has_extension(const std::vector<VkExtensionProperties> &extensions,
                   const char *name) {
  return std::ranges::any_of(
      extensions, [name](const VkExtensionProperties &extension) {
        return std::strcmp(name, extension.extensionName) == 0;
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
get_required_device_extensions(VkPhysicalDevice device) {
  // Use the extension name directly; its macro lives in the beta header.
  constexpr const char *portability_subset = "VK_KHR_portability_subset";

  while (true) {
    uint32_t count = 0;
    if (vkEnumerateDeviceExtensionProperties(device, nullptr, &count, nullptr) !=
        VK_SUCCESS) {
      throw std::runtime_error("Failed to enumerate Vulkan device extensions");
    }
    if (count == 0) {
      return {};
    }

    std::vector<VkExtensionProperties> supported_extensions(count);
    const VkResult result = vkEnumerateDeviceExtensionProperties(
        device, nullptr, &count, supported_extensions.data());
    if (result == VK_INCOMPLETE) {
      continue;
    }
    if (result != VK_SUCCESS) {
      throw std::runtime_error("Failed to enumerate Vulkan device extensions");
    }
    supported_extensions.resize(count);

    // Vulkan requires this device extension to be enabled if advertised.
    if (has_extension(supported_extensions, portability_subset)) {
      return {portability_subset};
    }
    return {};
  }
}

VKAPI_ATTR VkBool32 VKAPI_CALL debug_callback(
    VkDebugUtilsMessageSeverityFlagBitsEXT, VkDebugUtilsMessageTypeFlagsEXT,
    const VkDebugUtilsMessengerCallbackDataEXT *callback_data,
    void *) noexcept {
  std::fprintf(stderr, "Vulkan validation: %s\n", callback_data->pMessage);
  return VK_FALSE;
}

VkDebugUtilsMessengerCreateInfoEXT make_debug_messenger_create_info() {
  VkDebugUtilsMessengerCreateInfoEXT create_info{};
  create_info.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
  create_info.messageSeverity =
      VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
      VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
      VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
  create_info.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                            VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                            VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
  create_info.pfnUserCallback = debug_callback;
  return create_info;
}

QueueFamilyIndices find_queue_family(VkPhysicalDevice device) {
  QueueFamilyIndices indices;

  uint32_t queue_family_count = 0;
  vkGetPhysicalDeviceQueueFamilyProperties(device, &queue_family_count,
                                           nullptr);

  std::vector<VkQueueFamilyProperties> queue_families(queue_family_count);
  vkGetPhysicalDeviceQueueFamilyProperties(device, &queue_family_count,
                                           queue_families.data());

  auto it = std::ranges::find_if(queue_families, [](const auto &q) {
    return q.queueFlags & VK_QUEUE_GRAPHICS_BIT;
  });

  if (it != queue_families.end()) {
    indices.graphics_family_ = std::distance(queue_families.begin(), it);
  }
  return indices;
}

bool is_device_suitable(VkPhysicalDevice device) {
  return find_queue_family(device).is_complete();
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
  pick_physical_debice();
  create_logical_device();
}

void HelloTriangleApplication::create_instance() {
  if (enable_validation_layers && !check_validation_layer_support()) {
    throw std::runtime_error("validation layers requested, but not available!");
  }

  VkApplicationInfo app_info{};
  app_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
  app_info.pApplicationName = "Hello Triangle";
  app_info.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
  app_info.pEngineName = "No Engine";
  app_info.engineVersion = VK_MAKE_VERSION(1, 0, 0);
  app_info.apiVersion = VK_API_VERSION_1_0;

  VkInstanceCreateInfo create_info{};
  create_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
  create_info.pApplicationInfo = &app_info;

  const auto extensions = get_required_instance_extensions();
#ifdef __APPLE__
  create_info.flags |= VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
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

  VkInstance instance = VK_NULL_HANDLE;
  if (vkCreateInstance(&create_info, nullptr, &instance) != VK_SUCCESS) {
    throw std::runtime_error("failed to create vulkan instance");
  }
  instance_ = instance;
}

void HelloTriangleApplication::setup_debug_messenger() {
  if (!enable_validation_layers) {
    return;
  }

  const auto create_info = make_debug_messenger_create_info();

  // This messenger covers calls between instance creation and destruction.
  const auto create_messenger =
      reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
          vkGetInstanceProcAddr(instance_, "vkCreateDebugUtilsMessengerEXT"));
  VkDebugUtilsMessengerEXT messenger = VK_NULL_HANDLE;
  if (!create_messenger || create_messenger(instance_, &create_info, nullptr,
                                            &messenger) != VK_SUCCESS) {
    throw std::runtime_error("Failed to create Vulkan debug messenger");
  }
  debug_messenger_ = messenger;
}

void HelloTriangleApplication::pick_physical_debice() {

  uint32_t device_count = 0;
  vkEnumeratePhysicalDevices(instance_, &device_count, nullptr);
  if (0 == device_count) {
    throw std::runtime_error("no GPUs support vulkan");
  }

  std::vector<VkPhysicalDevice> devices(device_count);
  vkEnumeratePhysicalDevices(instance_, &device_count, devices.data());

  for (const auto &device : devices) {
    if (is_device_suitable(device)) {
      physical_device_ = device;
      break;
    }
  }

  if (physical_device_ == VK_NULL_HANDLE) {
    throw std::runtime_error("failed to find a suitable GPU!");
  }
}

void HelloTriangleApplication::create_logical_device() {
  QueueFamilyIndices indices = find_queue_family(physical_device_);

  VkDeviceQueueCreateInfo queue_create_info{};
  queue_create_info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
  queue_create_info.queueFamilyIndex = indices.graphics_family_.value();
  queue_create_info.queueCount = 1;
  float queuePriority = 1.0f;
  queue_create_info.pQueuePriorities = &queuePriority;

  VkPhysicalDeviceFeatures device_features{};
  const auto extensions = get_required_device_extensions(physical_device_);

  VkDeviceCreateInfo create_info{};
  create_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
  create_info.pQueueCreateInfos = &queue_create_info;
  create_info.queueCreateInfoCount = 1;

  create_info.pEnabledFeatures = &device_features;
  create_info.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
  create_info.ppEnabledExtensionNames = extensions.data();
  // Validation layers are enabled on the instance, not on the device.

  if (vkCreateDevice(physical_device_, &create_info, nullptr, &device_) !=
      VK_SUCCESS) {
    throw std::runtime_error("failed to create logical device!");
  }

  vkGetDeviceQueue(device_, indices.graphics_family_.value(), 0,
                   &graphics_queue_);
}

void HelloTriangleApplication::main_looop() {
  while (!glfwWindowShouldClose(window_)) {
    glfwWaitEvents(); // Switch to polling when the render loop draws frames.
  }
}

void HelloTriangleApplication::cleanup() {
  vkDestroyDevice(device_, nullptr);
  if (debug_messenger_ != VK_NULL_HANDLE) {
    const auto destroy_messenger =
        reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(instance_,
                                  "vkDestroyDebugUtilsMessengerEXT"));
    if (destroy_messenger) {
      destroy_messenger(instance_, debug_messenger_, nullptr);
    }
  }
  if (instance_ != VK_NULL_HANDLE) {
    vkDestroyInstance(instance_, nullptr);
  }

  glfwDestroyWindow(window_);

  glfwTerminate();
}
