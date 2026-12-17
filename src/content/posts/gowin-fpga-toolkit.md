---
title: "高云 Agent · FPGA 开发助手"
slug: gowin-fpga-toolkit
published: 2026-10-24
description: "让 AI 助手读取高云工程、运行构建，结合真实报告检查时序和引脚约束。工具包包含 MCP 服务和 Verilog 开发技能。"
image: "/assets/covers/agent.svg"
tags: ["FPGA", "MCP", "Agent"]
category: "开发工具"
author: 红尘客
sourceLink: "https://github.com/hckwhr/gowin-fpga-toolkit"
---

一次构建结束后，首先要确认报告来自哪个工程、使用了哪颗器件，接着才能判断时序是否达标。Gowin FPGA Toolkit 把这些检查接入支持 stdio MCP 的 AI 客户端，让助手能根据工程文件和构建结果回答问题。

MCP 服务负责检查工程、调用工具并读取实际生成的报告。配套的 Verilog / SystemVerilog 技能则帮助梳理 RTL 实现、跨时钟域处理、约束和验证步骤。两部分可以独立使用。

例如，检查引脚时可以先确认板卡版本和器件，再对照工程约束与板卡配置。仓库附带的 Tang Mega 138K 配置只覆盖部分低速资源，其他板卡需要使用自己的资料。

服务使用 Python 3.10 或更高版本的标准库。真正执行综合与布局布线还需要已安装并授权的 Windows 版 Gowin EDA。这个开源工具包由个人维护，与高云半导体官方产品无关。

## 源码

[https://github.com/hckwhr/gowin-fpga-toolkit](https://github.com/hckwhr/gowin-fpga-toolkit)
