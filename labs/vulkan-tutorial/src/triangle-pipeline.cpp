#include "triangle.hpp"

#include <array>
#include <cstdint>
#include <format>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
std::vector<uint32_t> read_spirv(const std::string &path) {
  // ate 让初始读位置落在文件末尾，tellg() 就能得到字节数。
  std::ifstream file(path, std::ios::binary | std::ios::ate);
  if (!file) {
    throw std::runtime_error("Failed to open shader: " + path);
  }

  const std::streamoff byte_count = file.tellg();
  if (byte_count <= 0 || byte_count % sizeof(uint32_t) != 0) {
    throw std::runtime_error("Invalid SPIR-V file size: " + path);
  }

  // SPIR-V 以 32 位字为单位存储，直接满足 pCode 的类型和对齐要求。
  std::vector<uint32_t> code(byte_count / sizeof(uint32_t));
  file.seekg(0);
  if (!file.read(reinterpret_cast<char *>(code.data()), byte_count)) {
    throw std::runtime_error("Failed to read shader: " + path);
  }
  return code;
}
} // namespace

vk::UniqueShaderModule HelloTriangleApplication::create_shader_module(
    const std::vector<uint32_t> &code) const {
  vk::ShaderModuleCreateInfo create_info{};
  create_info.codeSize = code.size() * sizeof(uint32_t); // 字节数，不是字数
  create_info.pCode = code.data();
  return device_.createShaderModuleUnique(create_info);
}

void HelloTriangleApplication::create_graphics_pipeline() {
  const auto vert_code = read_spirv("shaders/vert.spv");
  const auto frag_code = read_spirv("shaders/frag.spv");

  const auto vert_module = create_shader_module(vert_code);
  const auto frag_module = create_shader_module(frag_code);

  // stage 指定管线阶段，module 提供代码，pName 选择模块中的入口点。
  vk::PipelineShaderStageCreateInfo vert_stage{};
  vert_stage.stage = vk::ShaderStageFlagBits::eVertex;
  vert_stage.module = *vert_module;
  vert_stage.pName = "main";

  vk::PipelineShaderStageCreateInfo frag_stage{};
  frag_stage.stage = vk::ShaderStageFlagBits::eFragment;
  frag_stage.module = *frag_module;
  frag_stage.pName = "main";

  const std::array shader_stages{vert_stage, frag_stage};
  std::cout << std::format("Prepared {} shader stages: vert.spv ({} bytes), "
                           "frag.spv ({} bytes)\n",
                           shader_stages.size(),
                           vert_code.size() * sizeof(uint32_t),
                           frag_code.size() * sizeof(uint32_t));

  // 后续章节在此配置固定功能并创建管线。离开作用域时，两个
  // UniqueShaderModule 自动销毁，相当于教程末尾的 vkDestroyShaderModule。
}
