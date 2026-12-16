---
title: "电赛 24H · MSPM0G3507 自动行驶小车"
slug: mspm0-24h
published: 2026-12-16
description: "同一条八字赛道，直线段靠六轴陀螺仪稳定航向，圆弧段由鱼眼模块寻找黑线。这个版本用 MSPM0G3507 实现四问的路线切换。"
image: "/assets/covers/car.svg"
tags: ["MSPM0G3507", "CCS", "鱼眼循迹"]
category: "电子设计竞赛"
author: 郝晨凯
sourceLink: "https://github.com/hckwhr/hckwhr.github.io/tree/main/projects/mspm0-24h"
---

从 A 点出发时，小车先沿设定航向行驶。鱼眼模块发现黑线后，程序根据路线状态切入循弧控制。离开圆弧后，小车重新使用角度环。过点判定、题号和圈数共同决定下一段的目标。

主控板通过 I²C 读取六轴模块，通过 UART1 接收 Path Fish 数据。调度器每 5 ms 执行测速、任务控制和姿态任务。电机驱动使用 DRV8871。

在 CCS 中导入 Micu_MSPM0_24H 工程。empty.syscfg 声明了 MSPM0 SDK 2.10.00.04 和 SysConfig 1.26.2。原来的 STM32F407 与 BNO085 版本仍作为另一篇文章保留。

## 模块一览

| 模块 | 文件 | 说明 |
|---|---|---|
| 路线状态机 | `app/mission_app.c` | 处理四问、过点、计圈和航向与循弧控制。 |
| 六轴姿态 | `app/gyro_app.c` | 读取并更新角度反馈。 |
| 鱼眼循迹 | `driver/fisheye.c` | 接收 UART1 数据，提供黑线位置。 |
| 编码器 | `driver/encoder.c` | 对左右轮测速。 |
| 电机 | `driver/motor.c` | 驱动双轮 PWM。 |
| 任务调度 | `driver/scheduler.c` | 按周期运行传感器、任务和显示。 |
| 显示 | `app/display_app.c` | 刷新题号、速度和传感器状态。 |

## 源码

[https://github.com/hckwhr/hckwhr.github.io/tree/main/projects/mspm0-24h](https://github.com/hckwhr/hckwhr.github.io/tree/main/projects/mspm0-24h)
