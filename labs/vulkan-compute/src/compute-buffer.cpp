#include "compute.hpp"

#include <cstring>
#include <stdexcept>

VectorAdd::StorageBuffer VectorAdd::create_storage_buffer() const {
  vk::BufferCreateInfo buffer_info{};
  buffer_info.size = buffer_bytes;
  buffer_info.usage = vk::BufferUsageFlagBits::eStorageBuffer;
  buffer_info.sharingMode = vk::SharingMode::eExclusive;

  StorageBuffer result;
  result.buffer = device_->createBufferUnique(buffer_info);
  const auto requirements =
      device_->getBufferMemoryRequirements(*result.buffer);
  const auto properties = physical_device_.getMemoryProperties();

  // 第一个实验直接映射内存。HOST_COHERENT 省掉 flush/invalidate，
  // 但 CPU 读取前仍要等待 GPU 完成写入。
  constexpr auto required = vk::MemoryPropertyFlagBits::eHostVisible |
                            vk::MemoryPropertyFlagBits::eHostCoherent;
  for (uint32_t i = 0; i < properties.memoryTypeCount; ++i) {
    const bool compatible = requirements.memoryTypeBits & (1u << i);
    const auto flags = properties.memoryTypes[i].propertyFlags;
    if (compatible && (flags & required) == required) {
      vk::MemoryAllocateInfo allocation{};
      allocation.allocationSize = requirements.size;
      allocation.memoryTypeIndex = i;
      result.memory = device_->allocateMemoryUnique(allocation);
      device_->bindBufferMemory(*result.buffer, *result.memory, 0);
      return result;
    }
  }
  throw std::runtime_error("No host-visible coherent storage buffer memory");
}

void VectorAdd::upload(const StorageBuffer &target,
                       const Vector &values) const {
  void *mapped = device_->mapMemory(*target.memory, 0, buffer_bytes);
  std::memcpy(mapped, values.data(), buffer_bytes);
  device_->unmapMemory(*target.memory);
}

VectorAdd::Vector VectorAdd::download(const StorageBuffer &source) const {
  Vector values;
  const void *mapped = device_->mapMemory(*source.memory, 0, buffer_bytes);
  std::memcpy(values.data(), mapped, buffer_bytes);
  device_->unmapMemory(*source.memory);
  return values;
}
