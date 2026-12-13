#include "compute.hpp"

#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
std::vector<uint32_t> read_spirv(const std::string &path) {
  std::ifstream file(path, std::ios::binary | std::ios::ate);
  if (!file) {
    throw std::runtime_error("Failed to open shader: " + path);
  }
  const std::streamoff bytes = file.tellg();
  if (bytes <= 0 || bytes % sizeof(uint32_t) != 0) {
    throw std::runtime_error("Invalid SPIR-V size: " + path);
  }
  std::vector<uint32_t> code(bytes / sizeof(uint32_t));
  file.seekg(0);
  if (!file.read(reinterpret_cast<char *>(code.data()), bytes)) {
    throw std::runtime_error("Failed to read shader: " + path);
  }
  return code;
}
} // namespace

void VectorAdd::create_descriptors() {
  // 数组下标就是 vector_add.comp 中 set = 0 的 binding 编号。
  const std::array buffers{*input_a_.buffer, *input_b_.buffer,
                           *output_c_.buffer};
  constexpr auto type = vk::DescriptorType::eStorageBuffer;
  std::array<vk::DescriptorSetLayoutBinding, buffers.size()> bindings{};
  for (uint32_t i = 0; i < buffers.size(); ++i) {
    bindings[i].binding = i;
    bindings[i].descriptorType = type;
    bindings[i].descriptorCount = 1;
    bindings[i].stageFlags = vk::ShaderStageFlagBits::eCompute;
  }
  vk::DescriptorSetLayoutCreateInfo layout_info{};
  layout_info.setBindings(bindings);
  set_layout_ = device_->createDescriptorSetLayoutUnique(layout_info);

  // 一个集合包含三个存储缓冲区描述符，销毁池时一并释放集合。
  const vk::DescriptorPoolSize pool_size{type, buffers.size()};
  vk::DescriptorPoolCreateInfo pool_info{};
  pool_info.maxSets = 1;
  pool_info.setPoolSizes(pool_size);
  descriptor_pool_ = device_->createDescriptorPoolUnique(pool_info);

  vk::DescriptorSetAllocateInfo allocation{};
  allocation.descriptorPool = *descriptor_pool_;
  allocation.setSetLayouts(*set_layout_);
  descriptor_set_ = device_->allocateDescriptorSets(allocation).front();

  std::array<vk::DescriptorBufferInfo, buffers.size()> infos{};
  std::array<vk::WriteDescriptorSet, buffers.size()> writes{};
  for (uint32_t i = 0; i < buffers.size(); ++i) {
    infos[i].buffer = buffers[i];
    infos[i].range = buffer_bytes;
    writes[i].dstSet = descriptor_set_;
    writes[i].dstBinding = i;
    writes[i].descriptorType = type;
    writes[i].setBufferInfo(infos[i]);
  }
  device_->updateDescriptorSets(writes, {});
}

void VectorAdd::create_compute_pipeline() {
  const auto code = read_spirv("shaders/vector_add.spv");
  vk::ShaderModuleCreateInfo module_info{};
  module_info.setCode(code);
  const auto module = device_->createShaderModuleUnique(module_info);

  // 与 GLSL 的 local_size_x_id = 0 对应，派发时复用同一个 workgroup_size。
  const vk::SpecializationMapEntry entry{0, 0, sizeof(workgroup_size)};
  vk::SpecializationInfo specialization{};
  specialization.setMapEntries(entry);
  specialization.dataSize = sizeof(workgroup_size);
  specialization.pData = &workgroup_size;

  vk::PipelineLayoutCreateInfo layout_info{};
  layout_info.setSetLayouts(*set_layout_);
  pipeline_layout_ = device_->createPipelineLayoutUnique(layout_info);

  // 计算管线只有一个可编程阶段，不依赖任何渲染通道。
  vk::ComputePipelineCreateInfo info{};
  info.layout = *pipeline_layout_;
  info.stage.stage = vk::ShaderStageFlagBits::eCompute;
  info.stage.module = *module;
  info.stage.pName = "main";
  info.stage.pSpecializationInfo = &specialization;
  pipeline_ = device_->createComputePipelineUnique({}, info).value;
}
