const posts = [
  {
    id: "fpga-instrument",
    title: "高云 FPGA · 灵弦数字乐器",
    date: "2026-10-24",
    category: "硬件设计",
    tags: ["FPGA", "Verilog", "音频"],
    cover: "chip.webp",
    photo: "instrument.webp",
    pinned: true,
    summary: "在高云 Tang Mega 138K 上，用 12 路压力按键控制 32 个独立声部，让指尖的力度变化转化为声音。",
    paragraphs: [
      "按下一个和弦，再松开其中一个键。松开的音需要自然衰减，另外几个音还要继续响。灵弦把每个音符交给独立的声部处理，分别控制起音和释放，再把它们混合成最终的声音。",
      "输入端有 12 路压力按键，按键力度参与演奏。摇杆也能改变音色表现，横向推动控制弯音，纵向推动控制颤音深度。除了 32 个复音声部，工程还实现了 8 路物理弦模型。",
      "演奏时，HDMI 和 RGB 屏幕能显示琴键状态、波形和频谱。配套的桌面端和 Android 应用负责管理曲谱和节奏跟练，ESP32-S3 固件也收录在同一个仓库中。",
      "上图是 2026 年 10 月 31 日拍摄的实物。想了解从压力采样到声音输出的完整过程，可以先读仓库中的系统架构文档。"
    ],
    link: "https://github.com/hckwhr/fpga-instrument/blob/main/docs/ARCHITECTURE.md",
    linkText: "阅读系统架构"
  },
  {
    id: "gowin-fpga-toolkit",
    title: "高云 Agent · FPGA 开发助手",
    date: "2026-10-24",
    category: "开发工具",
    tags: ["FPGA", "MCP", "Agent"],
    cover: "agent.svg",
    summary: "让 AI 助手读取高云工程、运行构建，结合真实报告检查时序和引脚约束。工具包包含 MCP 服务和 Verilog 开发技能。",
    paragraphs: [
      "一次构建结束后，首先要确认报告来自哪个工程、使用了哪颗器件，接着才能判断时序是否达标。Gowin FPGA Toolkit 把这些检查接入支持 stdio MCP 的 AI 客户端，让助手能根据工程文件和构建结果回答问题。",
      "MCP 服务负责检查工程、调用工具并读取实际生成的报告。配套的 Verilog / SystemVerilog 技能则帮助梳理 RTL 实现、跨时钟域处理、约束和验证步骤。两部分可以独立使用。",
      "例如，检查引脚时可以先确认板卡版本和器件，再对照工程约束与板卡配置。仓库附带的 Tang Mega 138K 配置只覆盖部分低速资源，其他板卡需要使用自己的资料。",
      "服务使用 Python 3.10 或更高版本的标准库。真正执行综合与布局布线还需要已安装并授权的 Windows 版 Gowin EDA。这个开源工具包由个人维护，与高云半导体官方产品无关。"
    ]
  }
];
