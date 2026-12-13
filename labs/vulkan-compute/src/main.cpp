#include "compute.hpp"

#include <cstdlib>
#include <exception>
#include <format>
#include <iostream>
#include <stdexcept>

void VectorAdd::run() {
  init_vulkan();

  input_a_ = create_storage_buffer();
  input_b_ = create_storage_buffer();
  output_c_ = create_storage_buffer();
  create_descriptors();
  create_compute_pipeline();

  Vector a, b;
  for (uint32_t i = 0; i < element_count; ++i) {
    a[i] = static_cast<float>(i);
    b[i] = 2.0f * a[i] + 1.0f;
  }
  upload(input_a_, a);
  upload(input_b_, b);
  dispatch();
  const auto c = download(output_c_);

  // 这组小整数可用 float 精确表示，逐项检查包括末尾不完整的工作组。
  for (uint32_t i = 0; i < element_count; ++i) {
    const float expected = a[i] + b[i];
    if (c[i] != expected) {
      throw std::runtime_error(
          std::format("c[{}]: expected {}, got {}", i, expected, c[i]));
    }
  }
  std::cout << std::format("PASS: {} sums verified, c[0] = {}, c[{}] = {}\n",
                           element_count, c.front(), element_count - 1,
                           c.back());
}

int main() {
  try {
    VectorAdd app;
    app.run();
    return EXIT_SUCCESS;
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return EXIT_FAILURE;
  }
}
