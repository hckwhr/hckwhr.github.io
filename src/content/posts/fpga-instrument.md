---
title: "高云 FPGA · 灵弦数字乐器"
slug: fpga-instrument
published: 2026-10-24
description: "在高云 Tang Mega 138K 上，用 12 路压力按键控制 32 个独立声部，让指尖的力度变化转化为声音。"
image: "/assets/covers/chip.webp"
tags: ["FPGA", "Verilog", "音频"]
category: "硬件设计"
author: 郝晨凯
sourceLink: "https://github.com/hckwhr/fpga-instrument"
---

![高云 FPGA · 灵弦数字乐器实物照片](/assets/covers/instrument.webp)

按下一个和弦，再松开其中一个键。松开的音需要自然衰减，另外几个音还要继续响。灵弦把每个音符交给独立的声部处理，分别控制起音和释放，再把它们混合成最终的声音。

输入端有 12 路压力按键，按键力度参与演奏。摇杆也能改变音色表现，横向推动控制弯音，纵向推动控制颤音深度。除了 32 个复音声部，工程还实现了 8 路物理弦模型。

演奏时，HDMI 和 RGB 屏幕能显示琴键状态、波形和频谱。配套的桌面端和 Android 应用负责管理曲谱和节奏跟练，ESP32-S3 固件也收录在同一个仓库中。

上图是 2026 年 10 月 31 日拍摄的实物。想了解从压力采样到声音输出的完整过程，可以先读仓库中的系统架构文档。

[阅读系统架构](https://github.com/hckwhr/fpga-instrument/blob/main/docs/ARCHITECTURE.md)

## 源码

[https://github.com/hckwhr/fpga-instrument](https://github.com/hckwhr/fpga-instrument)
