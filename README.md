# Vulkan Lab

32 个独立的 C++17 Vulkan 实验。`labs/00_base_code` 至 `labs/31_compute_shader` 与教程示例一一对应，`main.cpp` 和着色器留空供练习。[VulkanTutorial](https://github.com/vollate/VulkanTutorial) 是以子模块固定版本的教程 fork，含 AI 翻译的简体中文版、英文原文及部分实验所需的资源。

## 获取项目

```sh
git clone --recurse-submodules https://github.com/vollate/vulkan_lab.git
cd vulkan_lab
```

如果已克隆但教程目录为空，运行 `git submodule update --init --recursive`。

## 运行实验

在项目根目录运行 `nix develop` 进入 x86_64 Linux 开发环境；如果已启用 direnv shell hook，也可以用 `direnv allow`。Vulkan 驱动使用系统配置。

```sh
cd labs/00_base_code   # 换成任意实验目录
cmake -B build
cmake --build build
```

第二条 CMake 命令会编译并运行当前实验。`main.cpp` 为空时只显示提示，填入代码后重复构建即可。双语教程的本地浏览方式见[教程说明](VulkanTutorial/README.zh-CN.md)。
