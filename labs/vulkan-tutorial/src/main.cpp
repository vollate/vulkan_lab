#include <algorithm>
#include <cstdint>
#include <cstring>
#include <format>
#include <vector>
#include <vulkan/vulkan_core.h>
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <cstdlib>
#include <iostream>
#include <stdexcept>

class HelloTriangleApplication {
public:
  void run() {
    init_window();
    init_vulkan();
    main_looop();
    cleanup();
  }

private:
  GLFWwindow *window_ = nullptr;
  VkInstance instance_;

  void init_window() {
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

  void init_vulkan() { create_instance(); }

  void create_instance() {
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

    uint32_t glfw_extension_count = 0;
    const char **glfw_extensions;
    glfw_extensions = glfwGetRequiredInstanceExtensions(&glfw_extension_count);

    // check vulkan properities support
    auto support_extension = std::move(get_support_vulkan_extensions());
    for (int i = 0; i < glfw_extension_count; ++i) {
      if (support_extension.end() ==
          std::find_if(
              support_extension.begin(), support_extension.end(),
              [glfw_extensions, i](const VkExtensionProperties &value) {
                return 0 ==
                       std::strcmp(glfw_extensions[i], value.extensionName);
              })) {
        throw std::runtime_error(
            std::format("Unsupport vulkan propertiy: %s", glfw_extensions[i]));
      }
    }

    create_info.enabledExtensionCount = glfw_extension_count;
    create_info.ppEnabledExtensionNames = glfw_extensions;
    create_info.enabledLayerCount = 0;

    VkResult result = vkCreateInstance(&create_info, nullptr, &instance_);
    if (VK_SUCCESS != result) {
      throw std::runtime_error("failed to create vulkan instance");
    }
  }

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
    return std::move(extensions);
  }

  void main_looop() {
    while (!glfwWindowShouldClose(window_)) {
      glfwWaitEvents(); // Switch to polling when the render loop draws
                        // frames.
    }
  }

  void cleanup() {
    vkDestroyInstance(instance_, nullptr);

    glfwDestroyWindow(window_);

    glfwTerminate();
  }
};

int main() {
  HelloTriangleApplication app;

  try {
    app.run();
  } catch (const std::exception &e) {
    std::cerr << e.what() << std::endl;
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}
