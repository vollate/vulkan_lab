#pragma once

#include <array>
#include <cstdint>
#include <vulkan/vulkan.hpp>

class VectorAdd {
public:
  void run();

private:
  // 故意不整除，便于观察最后一个工作组的边界检查。
  static constexpr uint32_t element_count = 1000;
  static constexpr uint32_t workgroup_size = 128;
  static_assert(element_count > 0 && workgroup_size > 0);
  // dispatch 的单位是工作组，按元素数向上取整。
  static constexpr uint32_t group_count =
      1 + (element_count - 1) / workgroup_size;
  static constexpr vk::DeviceSize buffer_bytes = element_count * sizeof(float);
  using Vector = std::array<float, element_count>;

  // UniqueHandle 按声明的逆序释放：先销毁 buffer，再释放其绑定的内存。
  struct StorageBuffer {
    vk::UniqueDeviceMemory memory;
    vk::UniqueBuffer buffer;
  };

  vk::UniqueInstance instance_;
  vk::PhysicalDevice physical_device_;
  uint32_t queue_family_{};
  vk::UniqueDevice device_;
  vk::Queue compute_queue_;

  StorageBuffer input_a_;
  StorageBuffer input_b_;
  StorageBuffer output_c_;
  vk::UniqueDescriptorSetLayout set_layout_;
  vk::UniqueDescriptorPool descriptor_pool_;
  vk::DescriptorSet descriptor_set_;
  vk::UniquePipelineLayout pipeline_layout_;
  vk::UniquePipeline pipeline_;

  void init_vulkan();
  StorageBuffer create_storage_buffer() const;
  void upload(const StorageBuffer &target, const Vector &values) const;
  Vector download(const StorageBuffer &source) const;
  void create_descriptors();
  void create_compute_pipeline();
  void dispatch() const;
};
