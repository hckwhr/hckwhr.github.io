---
title: "EdgeTerm · 嵌入式 Linux 与远程 SSH 一体化桌面终端"
slug: edgeterm
published: 2027-01-02
description: "面向 RDK X5、树莓派等嵌入式 Linux 开发板与远程 SSH 服务器的桌面终端：USB 网卡自动识别安全配网、VT100 串口平台、仿 IDE 左侧远程文件树与本地 MCP / REST AI 接口。"
image: "/assets/covers/edgeterm.svg"
tags: ["Tauri", "Rust", "SSH", "串口", "嵌入式 Linux", "MCP"]
category: "开发工具"
author: 红尘客
sourceLink: "https://github.com/hckwhr/EdgeTerm"
---

平时在 Windows 上调试 RDK X5、树莓派这类嵌入式 Linux 开发板，经常要反复做几件琐碎的事：插上 Type-C 或网线后去控制面板手动改静态 IP（稍不注意填了网关还会把电脑 Wi-Fi 顶掉），串口工具、SSH 终端、SFTP 文件传输要在几个软件之间来回切换，板子离线开机后时间还停留在 2000 年。

**EdgeTerm** 把这些高频动作收拢到了一个极简桌面客户端里，同时也照顾日常连接远程 Linux / VPS 服务器的体验。项目基于开源项目 [termimus/termimus-ssh](https://github.com/termimus/termimus-ssh)（MIT License）二次开发，使用 **Tauri 2 + Rust + React 19** 构建，目前已经发布 Windows x64 `v1.0.0` 安装包。

## 核心特性

### 1. 嵌入式板卡自动化联调（插上即认）

- **自动识别网卡与安全配网**：自动筛选 USB RNDIS 与物理有线网卡，排除 Wi-Fi、VMware、Meta TUN 等虚拟网卡；按网卡数字索引设置静态 IPv4，**严格不写默认网关与 DNS**，避免把主机原本的 Wi-Fi 断掉，并支持一键恢复 DHCP。
- **热插拔记忆与非打断操作条**：后台轻量监听 USB 网卡与串口热插拔，记录板卡 MAC / 描述及串口 USB `VID/PID/SN` 指纹。再次插上历史设备时，顶部弹出操作条，由你直接选择「改 IP 并进 SSH」「进入串口」「仅配 IP」或「忽略」。
- **上电自动等待与一键模板**：改完 IP 后自动轮询目标 SSH 端口就绪，开发板刚上电也能自动等到启动完成进入命令行；内置 `RDK X5 (Type-C)`、`RDK X5 (网口)`、`树莓派` 与 `远程 SSH 服务器` 快捷模板，遇到代理 TUN 网卡也会给出明确排查提示。

### 2. 融合嵌入式串口平台（UART / COM）

- 基于 Rust `serialport` + `@xterm/xterm` 实现完整 VT100/ANSI 串口终端，可直接跑 Linux 串口 Shell。
- 自动枚举系统 COM 口并展示芯片描述（CH340 / CP210x / FT232 等）及 `VID/PID/SN`。
- 支持常用与自定义波特率（`115200` / `921600` / `1500000` 等）、数据位/校验位/停止位/流控、ASCII / HEX 切换、本地回显、DTR / RTS 实时控制、BREAK 信号、快捷发送栏、一键保存 `.log` 日志与断线重连。

### 3. 远程 SSH 与 `~/.ssh/config` 自动识别

- 启动解锁后自动扫描本机 `~/.ssh/config` 快捷主机，支持一键导入或直接连入命令行，并自动按指纹去重、加密绑定本地 `IdentityFile` 私钥。
- 保留 AES-GCM 加密本地保险库、密钥管理、多标签与分屏终端，以及 SFTP 双栏文件传输。

### 4. 仿 IDE 左侧远程文件树与命令行双向联动

- SSH 会话默认展开最左侧远程文件树（`Ctrl+Shift+B` 一键折叠，支持拖拽调宽），默认从 `/` 根目录浏览，支持 `/` 与 `~` 一键切换，软链接目录（如 `/bin`、`/lib`）也可直接展开。
- **双向联动**：左侧点目录直接让中间终端 `cd` 过去；点顶部准星按钮自动定位并展开终端当前目录。
- **日常效率小工具**：支持从 Windows 原生拖拽上传文件；自动检测离线板卡时钟异常并一键同步主机时间；底部 24px 微状态条静默复用 SSH 通道展示实时 `CPU% · 内存% · 温度(°C) · 磁盘%`；双击远程文件即可在内置编辑器中修改（带行号、智能缩进、`Ctrl+S` 保存与字体缩放）。

### 5. 全局主题与护眼底色联动

- 顶部栏与设置页支持 **浅色 / 深色 / 跟随系统** 一键切换。
- 提供多套暗黑与浅色护眼底色预设及自定义取色器，自动计算层级对比度，并联动 SSH / 串口终端底色实时刷新。

### 6. 本地 AI Agent 接口（MCP + REST API）

- 仅监听本机回环 `127.0.0.1:<端口>`（默认 `37421`），强制 `Bearer Token` 鉴权，**绝不向 AI 暴露密码与私钥**。
- 同时兼容 **MCP Streamable HTTP (`POST /mcp`)**（可直连 Antigravity、Claude Code、Cursor、Codex）与 **REST API (`/api/v1/*`)**（可直连 GPT、Python 或 `curl`）。
- 暴露 `list_sessions`、`list_hosts`、`exec_command`、`list_remote_dir`、`read_remote_file`、`write_remote_file`、`send_terminal_input`、`read_serial_output` 共 8 个工具。
- 内置三档安全策略（**只读模式** / **修改与高危操作弹窗确认** / **全自动信任模式**）与实时操作审计日志。

## 技术栈

| 层级 | 技术选型 |
|---|---|
| 前端界面 | React 19 + TypeScript + Tailwind CSS v4 + Zustand + `@xterm/xterm` v6 |
| 桌面与后端 | Tauri 2 + Rust（`russh` / `russh-sftp` / `serialport` / `portable-pty` / `rusqlite`） |
| 打包分发 | Windows x64 NSIS `.exe` 与 `.msi` 安装包 |

## 下载与安装

Windows 用户可以直接在 [GitHub Releases](https://github.com/hckwhr/EdgeTerm/releases/tag/v1.0.0) 下载安装包，双击即用，无需配置开发环境：

- **推荐**：`EdgeTerm_1.0.0_x64-setup.exe`（NSIS 安装包，约 9.8 MB）
- **备选**：`EdgeTerm_1.0.0_x64_en-US.msi`（MSI 安装包，约 12.0 MB）

如果需要从源码本地构建（前置要求：Node.js 20+、pnpm、Rust/Cargo、Visual Studio C++ Build Tools，Windows Release 打包另需 NASM）：

```bash
pnpm install
pnpm tauri dev    # 开发模式运行
pnpm tauri build  # 构建 Windows Release 安装包
```

## 源码与协议

项目基于 [termimus/termimus-ssh](https://github.com/termimus/termimus-ssh) 二次开发，遵循 **MIT License**。

[https://github.com/hckwhr/EdgeTerm](https://github.com/hckwhr/EdgeTerm)
