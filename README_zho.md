<!-- =============================================================================
NEXUSWAVE-NODE-RDS
Copyright (C) JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
GPL-3.0-or-later - see LICENSE
============================================================================= -->

<p align="center">
  <img src="images/NEXUSWAVE_BANNER.svg" alt="NEXUSWAVE-NODE-RDS banner" width="100%">
</p>

# NEXUSWAVE-NODE-RDS

<p align="center">
  <a href="README.md">English</a> |
  <a href="README_spa.md">Español</a> |
  <a href="README_deu.md">Deutsch</a> |
  <a href="README_fra.md">Français</a> |
  <a href="README_ita.md">Italiano</a> |
  <a href="README_jpn.md">日本語</a> |
  <b>简体中文</b> |
  <a href="README_por.md">Português</a>
</p>

### RDS 生成节点

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-0284c7.svg" alt="License">
  <img src="https://img.shields.io/badge/Version-0.0.8-1d4ed8.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-scaffolding-94a3b8.svg" alt="Maturity">
</p>

---

**现状：** 0.0.8 版本。目前已有首批可运行的部分，仅在 PC 上通过自动化测试验证；下述其余功能均为计划内容。尚未在真实硬件上做任何试验。

| | |
|---|---|
| 测试 | 16 (`ctest`, `unittest`) |

## 概述

NEXUSWAVE 是用于生成、处理、分发、监测和控制模拟调频广播的模块化平台，由节点、子系统和工具组成。它处理 MPX 基带信号，不产生也不放大射频。

作为独立设备或其他节点的子系统生成 RDS，在 AUDIO-DSP 中的同一引擎上提供基本、高级和完整数据配置。平台尚未选定。 目前已有（仅在 PC 上测试过）：三种数据配置，以及以锁定副本形式引入的 AUDIO-DSP 的 RDS 引擎（0A、2A、4A、14A 和 14B 组、调度器，以及经过严格校验、可由 NEXUSWAVE-STUDIO 编辑的文本格式设置）。同一引擎为 AUDIO-DSP 的调制器供数，已在那里通过仿真验证；本节点尚不生成副载波，也尚未有无线电接收机解码过。设置也可以作为 rds.apply 指令从服务器下发（已在模拟节点上测试）；通过 MQTT 接收它的固件从未在电路板上运行过。面向 Waveshare ESP32-P4-ETH 开发板的固件还包含网络、串口设置和签名更新（来自软件包或 GitHub，两者默认关闭）；尚未在开发板上运行。它还接受一组台名，其网页面板显示节点当前保存的 RDS 设置。面板还显示收到的台名列表和 RadioText。节点还具备 UECP、正在播放和时间表输入（默认关闭），网页面板显示哪些已开启；芯片上仍不生成副载波。仅通过 PC 本地回环测试过，未在电路板上试过。节点的网页面板按区域归类设置（节点与网络、面板与更新，以及节点具备时的网络音频和发射机功率），名称提供八种语言，所有开关项都从列表中选择；仅在 PC 上试过，未在电路板上试过。面板还可开关时间表、正在播放与 UECP 输入、交通标志、时钟时间和台名轮换，并编辑台名与 RadioText。其 RDS 设置还支持交通信息（TMC）和紧急警报（EWS），两者出厂时均关闭；网页面板可开启它们，且只有在确认后才会启动或结束警报，重启绝不会恢复警报。仅在 PC 上试过，没有接收机。它还可以从本地网络中的来源（HTTP 地址、流媒体元数据或 TCP 服务器）获取 RadioText，支持过滤和模板，通过串口设置，默认关闭；并仿真 RDS2 在 66.5、71.25 和 76 kHz 的附加副载波，不发射任何信号。仅在电脑上用测试验证过，未在开发板或接收机上试验。

## 项目状态

🟢 已完成并验证 · 🟡 可用但有已知限制 · 🟠 部分完成或未验证 · 🔴 未完成

| 领域 | 状态 | 含义 |
|---|---|---|
| 软件 | 🟠 | 部分已编写：首批部分已有，其余计划功能尚未编写。 |
| 测试 | 🟠 | 在 PC 上使用构造数据的自动化测试；未使用真实设备。 |
| 硬件 | 🔴 | 尚未在真实硬件上运行。 |
| 文档 | 🟠 | 八种语言的 README 和初步说明，将随代码扩充。 |

## 计划范围

- 基本、高级和完整数据配置
- 从服务器接收节目数据
- 没有服务器时仍可独立运行

## 架构

<p align="center">
  <img src="images/architecture.svg" alt="NEXUSWAVE-NODE-RDS - 架构" width="100%">
</p>

主要组成部分: Data profiles, Group scheduler.

## 仓库结构

<p align="center">
  <img src="images/repository-structure.svg" alt="NEXUSWAVE-NODE-RDS - 仓库结构" width="100%">
</p>

## 快速开始

克隆仓库后运行检查和测试（需要 Python 3.11 或更高版本；其他工具取决于仓库所用语言）：

```bash
git clone https://github.com/JuanenRac/NEXUSWAVE-NODE-RDS.git
cd NEXUSWAVE-NODE-RDS
python tools/nexuswave_ci_validate.py
python tools/nexuswave_project_tool.py build-test .
```

## 基本规则

- 本仓库内容未在真实硬件上验证；结果来自文档、测试或模拟器。
- 关键保护由物理电路或独立控制器实现，任何角色或命令都不能取代；每个节点保持本地自治。
- 台架试验请使用假负载或不接射频级，并遵守所在国家的法律。

## 相关仓库

**NEXUSWAVE** 由相互独立的仓库组成。每个仓库有自己的版本、测试和 README，完整列表如下：

* **[NEXUSWAVE-DOCS](https://github.com/JuanenRac/NEXUSWAVE-DOCS)** - NEXUSWAVE 的文档、品牌与 README 生成器
* **[NEXUSWAVE-CORE](https://github.com/JuanenRac/NEXUSWAVE-CORE)** - NEXUSWAVE 的共享契约、模型与模式
* **[NEXUSWAVE-API](https://github.com/JuanenRac/NEXUSWAVE-API)** - NEXUSWAVE 带版本的 HTTP、WebSocket 与 MQTT 契约
* **[NEXUSWAVE-SDK](https://github.com/JuanenRac/NEXUSWAVE-SDK)** - NEXUSWAVE API 的客户端库
* **[NEXUSWAVE-TEST](https://github.com/JuanenRac/NEXUSWAVE-TEST)** - NEXUSWAVE 的模拟器、一致性向量与测试台
* **[NEXUSWAVE-AUDIO-DSP](https://github.com/JuanenRac/NEXUSWAVE-AUDIO-DSP)** - 可复用的 DSP 算法与 MPX、RDS 引擎
* **[NEXUSWAVE-FIRMWARE](https://github.com/JuanenRac/NEXUSWAVE-FIRMWARE)** - NEXUSWAVE 节点的通用嵌入式软件
* **[NEXUSWAVE-NODE-IP-MPX](https://github.com/JuanenRac/NEXUSWAVE-NODE-IP-MPX)** - IP 音频到立体声 MPX 与 RDS
* **NEXUSWAVE-NODE-RDS** (本仓库) - RDS 生成节点
* **[NEXUSWAVE-NODE-AUDIO-PROCESSOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-AUDIO-PROCESSOR)** - 音频处理与音源冗余节点
* **[NEXUSWAVE-NODE-MONITOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-MONITOR)** - 音频、MPX 与 RDS 监测分析节点
* **[NEXUSWAVE-NODE-TRANSMITTER-CONTROL](https://github.com/JuanenRac/NEXUSWAVE-NODE-TRANSMITTER-CONTROL)** - 发射机遥测、告警与授权控制
* **[NEXUSWAVE-SERVER](https://github.com/JuanenRac/NEXUSWAVE-SERVER)** - NEXUSWAVE 的 API 服务器
* **[NEXUSWAVE-NETWORK](https://github.com/JuanenRac/NEXUSWAVE-NETWORK)** - 传输、发现与安全通信
* **[NEXUSWAVE-MONITORING](https://github.com/JuanenRac/NEXUSWAVE-MONITORING)** - 服务器的遥测与告警服务
* **[NEXUSWAVE-UI](https://github.com/JuanenRac/NEXUSWAVE-UI)** - 共享网页组件与设计规则
* **[NEXUSWAVE-STUDIO](https://github.com/JuanenRac/NEXUSWAVE-STUDIO)** - NEXUSWAVE 网页控制台
* **[NEXUSWAVE-HMI-LOCAL](https://github.com/JuanenRac/NEXUSWAVE-HMI-LOCAL)** - 本地操作触摸屏
* **[NEXUSWAVE-HARDWARE](https://github.com/JuanenRac/NEXUSWAVE-HARDWARE)** - 电子、结构与模拟 MPX 链路
* **[NEXUSWAVE-TOOLS](https://github.com/JuanenRac/NEXUSWAVE-TOOLS)** - 测试、诊断与维护工具
* **[NEXUSWAVE-UPDATER](https://github.com/JuanenRac/NEXUSWAVE-UPDATER)** - 在计算机上安装和更新 NEXUSWAVE
* **[NEXUSWAVE-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-ANDROID)** - Android 远程操作与监控
* **[NEXUSWAVE-IOS](https://github.com/JuanenRac/NEXUSWAVE-IOS)** - 在 iPhone 上远程操作和监控
* **[NEXUSWAVE-WATCH-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-WATCH-ANDROID)** - Wear OS 手表上的状态与告警

## 👤 作者

**JuanenRac (Electro Hobby 3D)** · electrohobby3d@gmail.com

## 许可证

GPL-3.0-or-later。见 [LICENSE](LICENSE)。复用第三方代码前请检查其许可证。
