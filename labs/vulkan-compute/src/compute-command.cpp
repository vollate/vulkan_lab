#include "compute.hpp"

#include <format>
#include <iostream>
#include <limits>
#include <stdexcept>

void VectorAdd::dispatch() const {
  vk::CommandPoolCreateInfo pool_info{};
  pool_info.queueFamilyIndex = queue_family_;
  const auto pool = device_->createCommandPoolUnique(pool_info);

  vk::CommandBufferAllocateInfo allocation{};
  allocation.commandPool = *pool;
  allocation.level = vk::CommandBufferLevel::ePrimary;
  allocation.commandBufferCount = 1;
  const auto command = device_->allocateCommandBuffers(allocation).front();

  vk::CommandBufferBeginInfo begin_info{};
  begin_info.flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit;
  command.begin(begin_info);
  command.bindPipeline(vk::PipelineBindPoint::eCompute, *pipeline_);
  command.bindDescriptorSets(vk::PipelineBindPoint::eCompute, *pipeline_layout_,
                             0, descriptor_set_, {});

  std::cout << std::format("Dispatch: {} groups x {} invocations\n",
                           group_count, workgroup_size);
  command.dispatch(group_count, 1, 1);

  // 屏障让计算写入对主机读取可见；下面的 fence 让 CPU 等待执行完成。
  vk::MemoryBarrier readback{};
  readback.srcAccessMask = vk::AccessFlagBits::eShaderWrite;
  readback.dstAccessMask = vk::AccessFlagBits::eHostRead;
  command.pipelineBarrier(vk::PipelineStageFlagBits::eComputeShader,
                          vk::PipelineStageFlagBits::eHost, {}, readback, {},
                          {});
  command.end();

  const auto fence = device_->createFenceUnique({});
  vk::SubmitInfo submit{};
  submit.setCommandBuffers(command);
  compute_queue_.submit(submit, *fence);
  const auto result = device_->waitForFences(
      *fence, true, std::numeric_limits<uint64_t>::max());
  if (result != vk::Result::eSuccess) {
    throw std::runtime_error("Compute fence wait failed: " +
                             vk::to_string(result));
  }
}
