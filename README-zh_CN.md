# SF 存储设备 SDK

用于与 SF（seczure）存储设备交互的 SDK，提供命令行工具、GUI 应用和 FUSE 文件系统驱动。

## 简介

本 SDK 在 Linux 上管理 SF 存储设备，包含：

- **命令行工具**：交互式 shell（`sf-cmd`）及常用实用程序
- **GUI 应用**：基于 GTK 的图形界面（`sf-gui`）和 ISO 刻录器（`sf-burner`）
- **FUSE 文件系统**：将 SF 设备挂载为普通 Linux 文件系统
- **核心库**：带路径规范化、错误处理和 I/O 工具的 C API

## 常用工具

- `sf-cmd`：交互式 shell（ls、cat、cp、mv、rm 等）
- `sf-ls` / `sf-tree` / `sf-du`：列举、树形显示、磁盘占用
- `sf-push` / `sf-pull` / `sf-rsync`：文件传输与同步
- `sf-format` / `sf-burn`：格式化与 ISO 刻录

## 构建

```bash
sudo apt install meson ninja-build gcc pkg-config asciidoctor \
  libbas-c-dev libglib2.0-dev libgtk-3-dev libfuse3-dev libmagic-dev valac
meson setup build
ninja -C build
```

## 许可证

Copyright (C) 2025-2026 Lenik <sfsdk@bodz.net>

采用 **AGPL-3.0-or-later** 许可。完整文本见 `LICENSE`。
