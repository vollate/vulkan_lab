# Vulkan Compute：向量加法

这个实验只用 Vulkan 计算队列，不创建窗口、Surface 或 Swapchain。GPU 计算 `c[i] = a[i] + b[i]`，CPU 逐项验证并在不匹配时返回非零退出码。

## 构建与验证

从仓库根目录进入 `nix develop`，然后执行：

```sh
cd labs/vulkan-compute
cmake -S . -B build
cmake --build build
```

默认构建会编译 GLSL、构建程序并运行一次。只编译用 `cmake --build build --target vulkan_compute`。程序从工作目录读取 `shaders/vector_add.spv`，CMake 和 CTest 会自动切换到 `build/` 并使用开发环境中的 Vulkan 启动器。

```sh
# 运行已有构建，并开启 Vulkan 验证层和同步检查
VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation VK_LAYER_VALIDATE_SYNC=1 \
  ctest --test-dir build -V
```

需要可用的 Vulkan 计算设备和支持 `HOST_VISIBLE | HOST_COHERENT` 的存储缓冲区内存。默认输出的后两行为：

```text
Dispatch: 8 groups x 128 invocations
PASS: 1000 sums verified, c[0] = 1, c[999] = 2998
```

## 对照代码

1. [main.cpp](src/main.cpp)：从 `VectorAdd::run()` 看整个流程。输入为 `a[i] = i`、`b[i] = 2i + 1`，预期输出为 `3i + 1`。
2. [vector_add.comp](shaders/vector_add.comp)：每次调用通过 `gl_GlobalInvocationID.x` 定位一个元素。`c.length()` 由绑定的缓冲区范围决定。
3. [compute-init.cpp](src/compute-init.cpp)：选择包含 `eCompute` 队列的设备。
4. [compute-buffer.cpp](src/compute-buffer.cpp)：为三个存储缓冲区分配内存，直接映射上传和读回，不经过暂存缓冲区。
5. [compute-pipeline.cpp](src/compute-pipeline.cpp)：把 A、B、C 依次绑定到 `set = 0` 的 `binding = 0, 1, 2`，加载 SPIR-V 并配置计算管线。
6. [compute-command.cpp](src/compute-command.cpp)：录制 `dispatch`，用内存屏障使着色器写入对主机可见，再用 fence 等待 GPU 完成。

## 改参数看效果

每次修改后重新执行 `cmake --build build`。

- 在 [compute.hpp](src/compute.hpp) 把 `workgroup_size` 从 `128` 改为 `64`。C++ 通过特化常量 `0` 设置着色器的 `local_size_x_id`，因此只改一处即可。工作组数从 8 变为 16，计算结果应保持不变。
- 保持组大小为 `128`，把 `element_count` 从 `1000` 改为 `1025`。将派发 9 组，最后一组只有一个有效元素，其余 127 次调用由边界检查拦截。
- 把着色器的 `+` 改成 `-`，先保留 CPU 校验不变，观察第一处不匹配。再同步修改 `main.cpp` 中的 `expected`，验证减法结果。
