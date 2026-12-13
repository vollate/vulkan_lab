#include "compute.hpp"

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {
bool has_extension(const std::vector<vk::ExtensionProperties> &extensions,
                   std::string_view name) {
  return std::ranges::any_of(extensions, [name](const auto &extension) {
    return name == extension.extensionName.data();
  });
}
} // namespace

void VectorAdd::init_vulkan() {
  vk::ApplicationInfo app_info{};
  app_info.pApplicationName = "Vulkan Vector Add";
  app_info.apiVersion = VK_API_VERSION_1_0;

  vk::InstanceCreateInfo instance_info{};
  instance_info.pApplicationInfo = &app_info;

  // MoltenVK 等可移植性驱动需要显式参与设备枚举。
  const auto available = vk::enumerateInstanceExtensionProperties();
  std::vector<const char *> extensions;
  if (has_extension(available, VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME)) {
    extensions.push_back(VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME);
    instance_info.flags = vk::InstanceCreateFlagBits::eEnumeratePortabilityKHR;
  }
  if (has_extension(available,
                    VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME)) {
    extensions.push_back(
        VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME);
  }
  instance_info.setPEnabledExtensionNames(extensions);
  instance_ = vk::createInstanceUnique(instance_info);

  // 只需计算队列，不要求图形能力、窗口呈现或交换链支持。
  for (auto candidate : instance_->enumeratePhysicalDevices()) {
    const auto limits = candidate.getProperties().limits;
    if (workgroup_size > limits.maxComputeWorkGroupSize[0] ||
        workgroup_size > limits.maxComputeWorkGroupInvocations ||
        group_count > limits.maxComputeWorkGroupCount[0] ||
        buffer_bytes > limits.maxStorageBufferRange) {
      continue;
    }
    const auto families = candidate.getQueueFamilyProperties();
    for (uint32_t i = 0; i < families.size(); ++i) {
      if (families[i].queueFlags & vk::QueueFlagBits::eCompute) {
        physical_device_ = candidate;
        queue_family_ = i;
        break;
      }
    }
    if (physical_device_) {
      break;
    }
  }
  if (!physical_device_) {
    throw std::runtime_error("No Vulkan device supports this compute workload");
  }
  const auto properties = physical_device_.getProperties();
  std::cout << "Compute device: " << properties.deviceName.data() << '\n';

  const float priority = 1.0f;
  vk::DeviceQueueCreateInfo queue_info{};
  queue_info.queueFamilyIndex = queue_family_;
  queue_info.queueCount = 1;
  queue_info.pQueuePriorities = &priority;

  vk::DeviceCreateInfo device_info{};
  device_info.setQueueCreateInfos(queue_info);
  const char *portability = "VK_KHR_portability_subset";
  if (has_extension(physical_device_.enumerateDeviceExtensionProperties(),
                    portability)) {
    device_info.setPEnabledExtensionNames(portability);
  }
  device_ = physical_device_.createDeviceUnique(device_info);
  compute_queue_ = device_->getQueue(queue_family_, 0);
}
