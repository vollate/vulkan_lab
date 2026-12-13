# Vulkan Lab

这是一个 C++20 Vulkan 实验工作区。每个独立项目占用一个 `labs/<项目名>/` 目录，共用根目录的 Nix 开发环境。

- [`labs/vulkan-compute/`](labs/vulkan-compute/)：无窗口通用计算实验，用计算着色器完成向量加法并在 CPU 上逐项验证。
- [`labs/vulkan-tutorial/`](labs/vulkan-tutorial/)：图形项目，跟随教程逐章扩展，入口为 `labs/vulkan-tutorial/src/main.cpp`，不需要每章复制一个工程。

`VulkanTutorial/code/` 中的编号示例是各阶段的参考快照。[VulkanTutorial](https://github.com/vollate/VulkanTutorial) 是以子模块固定版本的教程 fork，含 AI 翻译的简体中文版、英文原文及部分实验所需的资源。

## 获取项目

```sh
git clone --recurse-submodules https://github.com/vollate/vulkan_lab.git
cd vulkan_lab
```

如果已克隆但教程目录为空，运行 `git submodule update --init --recursive`。

## 运行实验

在项目根目录运行 `nix develop` 进入开发环境，支持 x86_64 Linux 和 Apple Silicon macOS；如果已启用 direnv shell hook，也可以用 `direnv allow`。Linux 使用系统 Vulkan 驱动，macOS 使用 Nix 提供的 MoltenVK。

### 通用计算（无窗口）

```sh
cd labs/vulkan-compute
cmake -B build
cmake --build build
```

构建会自动编译 `shaders/vector_add.comp` 并运行一次。出现 `PASS: 1000 sums verified` 表示结果正确。参数实验和代码阅读顺序见[计算项目说明](labs/vulkan-compute/README.md)。

### 图形教程

```sh
cd labs/vulkan-tutorial
cmake -B build
cmake --build build
```

CMake 使用 Makefiles 或 Ninja 时会生成 `build/compile_commands.json`，供 clice、clangd 等工具使用。第二条 CMake 命令会编译并运行程序；关窗后返回终端。只编译不启动可用 `cmake --build build --target vulkan_lab`。学到着色器时，在 `shaders/` 添加 `shader.vert`、`shader.frag` 或 `shader.comp`，构建时会自动编译为 SPIR-V。双语教程的本地浏览方式见[教程说明](VulkanTutorial/README.zh-CN.md)。

在 macOS 上，如果 `LDFLAGS` 引入了 Homebrew LLVM 的 `libunwind`，请在 Nix 环境中用 `env -u LDFLAGS cmake --fresh -S . -B build` 重新配置，清除缓存的链接参数及旧的 Vulkan 库路径。

如果编辑器使用 clice，仓库根目录的 `clice.toml` 会指向两个实验各自的编译数据库。先配置 CMake，再从仓库根目录运行 `nix develop --command nvim labs/vulkan-tutorial/src/main.cpp`，让 clice 查询编译器时继承 Nix 环境。
