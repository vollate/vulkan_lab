# Vulkan Lab

这是一个 C++17 Vulkan 实验工作区。每个独立项目占用一个 `labs/<项目名>/` 目录，共用根目录的 Nix 开发环境。

当前项目 [`labs/vulkan-tutorial/`](labs/vulkan-tutorial/) 跟随教程逐章扩展，入口为 `labs/vulkan-tutorial/src/main.cpp`，不需要每章复制一个工程。`VulkanTutorial/code/` 中的编号示例是各阶段的参考快照。[VulkanTutorial](https://github.com/vollate/VulkanTutorial) 是以子模块固定版本的教程 fork，含 AI 翻译的简体中文版、英文原文及部分实验所需的资源。

## 获取项目

```sh
git clone --recurse-submodules https://github.com/vollate/vulkan_lab.git
cd vulkan_lab
```

如果已克隆但教程目录为空，运行 `git submodule update --init --recursive`。

## 运行实验

在项目根目录运行 `nix develop` 进入 x86_64 Linux 开发环境；如果已启用 direnv shell hook，也可以用 `direnv allow`。Vulkan 驱动使用系统配置。

```sh
cd labs/vulkan-tutorial
cmake -B build
cmake --build build
```

第二条 CMake 命令会编译并运行程序；关窗后返回终端。只编译不启动可用 `cmake --build build --target vulkan_lab`。学到着色器时，在 `shaders/` 添加 `shader.vert`、`shader.frag` 或 `shader.comp`，构建时会自动编译为 SPIR-V。双语教程的本地浏览方式见[教程说明](VulkanTutorial/README.zh-CN.md)。
