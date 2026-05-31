# delta-grfx02

一个基于 C++23 的图形渲染实验项目，包含简单引擎核心、编辑器相关代码、示例场景、资源内容、demo 和测试。

![sample](docs/image.png)

## 功能概览

- `src/` 下按模块组织引擎代码。
- 提供 GLFW/GLAD/ImGui 应用层。
- 包含场景、资源、相机、数学、网格、着色器和渲染相关模块。
- `content/` 下保留项目 shader、材质等源文件；模型、纹理、HDR、字体和 skybox 仅在授权确认后发布。
- `demos/minimal` 提供最小 demo。
- `tests/` 下提供 doctest 测试套件。

## 目录结构

```text
.
|-- cmake/        CMake 辅助脚本和依赖封装
|-- content/      shader、材质和本地资源入口
|-- demos/        demo 程序
|-- src/          引擎、编辑器、渲染、场景、资源和工具代码
|-- tests/        测试代码
|-- third_party/  第三方依赖或子模块
|-- tools/        项目辅助工具
|-- main.cpp      主展示程序入口
`-- cli.cpp       控制台命令入口
```

## 环境要求

- CMake 3.31 或更新版本。
- 支持 C++23 的 C++ 编译器。
- 根据所选 preset 安装 Ninja 或 Visual Studio。
- 使用引用 `VCPKG_ROOT` 的 preset 时，需要配置 vcpkg。

当前提供的 Windows preset：

- `windows-msvc-default`
- `windows-clangcl-llvmcov`

## 构建

使用 CMake preset：

```powershell
cmake --preset windows-msvc-default
cmake --build --preset windows-msvc-default
```

也可以使用通用 CMake 命令：

```powershell
cmake -S . -B build
cmake --build build --config Debug
```

## 运行

构建后可运行主展示程序。默认 Visual Studio preset 下，路径通常为：

```powershell
.\build\Debug\delta_grfx02.exe
```

控制台入口：

```powershell
.\build\Debug\delta_grfx02_console.exe help
```

## 测试

使用 CTest preset：

```powershell
ctest --preset windows-msvc-default
```

或对通用构建目录执行：

```powershell
ctest --test-dir build --config Debug --output-on-failure
```

## 常用 CMake 选项

- `BUILD_TESTING=ON|OFF`：控制是否生成测试目标。
- `DELTA_GRFX_BUILD_DEMOS=ON|OFF`：控制是否生成 demo 目标。
- `DELTA_GRFX_USE_THIRD_PARTY_SUBMODULES=ON|OFF`：优先使用 `third_party` 下的依赖。
- `DELTA_GRFX_ENABLE_RTTI=ON|OFF`：控制项目目标是否启用 RTTI。

## 资产

公开仓库中只应包含授权明确的项目源代码、文档和可再分发资源。任何第三方或来源不确定的模型、HDR、贴图、字体、skybox、示例资源都不要上传；确需发布时，先在 [NOTICE.md](NOTICE.md) 中记录来源、作者、许可证、链接和归属要求。

## 备注

主程序会从 `content/` 加载资源。本地运行时可以保留本地资产目录；公开发布前需要确认这些资产不会被提交。

## 状态

This repository is not open source.

本仓库公开可见仅用于作品集展示、代码审阅目的，不存在参考价值。
