// 新文章加在数组开头。id 用作永久链接，模块和源码链接均可选。
const posts = [
  {
    id: "26h",
    title: "电赛 26H · 摆杆钢球控制系统",
    date: "2026-12-15",
    category: "电子设计竞赛",
    tags: ["STM32F407", "步进电机", "PD 控制"],
    cover: "bar.svg",
    pinned: true,
    summary: "钢球经过目标点时，怎样判断它真的停下了？从位置、速度到摆杆角度，拆解 26H 控制板的 5 ms 闭环与折返任务。",
    paragraphs: [
      "第三问里，钢球要先到达 +5 cm，再折返到 −5 cm。球在高速经过目标时，位置误差也会短暂接近零。为了避免提前折返，程序同时检查位置误差和球速，两个条件持续满足一段时间后才切换状态。",
      "控制板使用 STM32F407。TIM2 每毫秒产生一次中断，每五次执行一次控制。钢球滚动时，程序把位置误差与速度反馈换算成摆杆倾角，再转换成步进电机的目标脉冲数。接近静止时让摆杆回到水平，减少反复调节造成的抖动。",
      "这份源码对应控制板端，包含标定和第三问的任务逻辑。第 4 至 6 问保留了选题入口，当前版本尚未实现。相机端程序和模型未随工程发布。"
    ],
    modules: [
      ["调度与中断", "User/task.c", "注册后台任务，控制节拍由 Driver/ctrl_tick.c 单独驱动。"],
      ["串口接收", "User/APP/ballcam_app.c", "解析 USART6 的 10 字节二进制帧，检查 CRC、帧号和数据有效性。"],
      ["钢球控制", "User/APP/bar_cascade.c", "根据球速在运动和停稳两种状态之间切换，计算目标倾角。"],
      ["执行与标定", "User/Module/Motor/step_ctrl.c", "经 UART4 下发电机位置指令，step_calib.c 负责行程标定。"],
      ["任务状态机", "User/APP/mission_app.c", "处理选题、启动、到达判定、折返和超时。"],
      ["人机交互", "User/APP/display_app.c", "配合 key_app.c 处理按键与 OLED 状态显示。"]
    ],
    source: "https://github.com/hckwhr/hckwhr.github.io/tree/main/projects/26h"
  },
  {
    "id": "mspm0-24h",
    "title": "电赛 24H · MSPM0G3507 自动行驶小车",
    "date": "2026-12-16",
    "category": "电子设计竞赛",
    "tags": [
      "MSPM0G3507",
      "CCS",
      "鱼眼循迹"
    ],
    "cover": "car.svg",
    "summary": "同一条八字赛道，直线段靠六轴陀螺仪稳定航向，圆弧段由鱼眼模块寻找黑线。这个版本用 MSPM0G3507 实现四问的路线切换。",
    "paragraphs": [
      "从 A 点出发时，小车先沿设定航向行驶。鱼眼模块发现黑线后，程序根据路线状态切入循弧控制。离开圆弧后，小车重新使用角度环。过点判定、题号和圈数共同决定下一段的目标。",
      "主控板通过 I²C 读取六轴模块，通过 UART1 接收 Path Fish 数据。调度器每 5 ms 执行测速、任务控制和姿态任务。电机驱动使用 DRV8871。",
      "在 CCS 中导入 Micu_MSPM0_24H 工程。empty.syscfg 声明了 MSPM0 SDK 2.10.00.04 和 SysConfig 1.26.2。原来的 STM32F407 与 BNO085 版本仍作为另一篇文章保留。"
    ],
    "modules": [
      [
        "路线状态机",
        "app/mission_app.c",
        "处理四问、过点、计圈和航向与循弧控制。"
      ],
      [
        "六轴姿态",
        "app/gyro_app.c",
        "读取并更新角度反馈。"
      ],
      [
        "鱼眼循迹",
        "driver/fisheye.c",
        "接收 UART1 数据，提供黑线位置。"
      ],
      [
        "编码器",
        "driver/encoder.c",
        "对左右轮测速。"
      ],
      [
        "电机",
        "driver/motor.c",
        "驱动双轮 PWM。"
      ],
      [
        "任务调度",
        "driver/scheduler.c",
        "按周期运行传感器、任务和显示。"
      ],
      [
        "显示",
        "app/display_app.c",
        "刷新题号、速度和传感器状态。"
      ]
    ],
    "source": "https://github.com/hckwhr/hckwhr.github.io/tree/main/projects/mspm0-24h"
  },
  {
    "id": "mspm0g3507",
    "title": "MSPM0G3507 · Keil 开发模板",
    "date": "2026-12-16",
    "category": "开发模板",
    "tags": [
      "MSPM0G3507",
      "Keil",
      "SysConfig"
    ],
    "cover": "msp3507.svg",
    "summary": "编码器 A、B 两相都配置为双边沿中断，程序根据发生变化的引脚和另一路的电平判断方向。模板还包含 BNO08x、灰度、OLED、串口和 PID 示例。",
    "paragraphs": [
      "从 main.c 开始，先调用 SYSCFG_DL_init 初始化外设，随后启动 RTT、串口、传感器、驱动和调度器。主循环反复调用 scheduler_run。",
      "调度表中，姿态任务的周期是 5 ms，编码器与 PID 是 10 ms，灰度是 20 ms，OLED 是 100 ms。",
      "Keil 工程在 keil 目录，目标为 LQFP-64 (PM)。模板声明 MSPM0 SDK 2.08.00.03 和 SysConfig 1.25.0。需要修改引脚时请先核对 empty.syscfg。"
    ],
    "modules": [
      [
        "外设配置",
        "empty.syscfg",
        "引脚、时钟、串口和 PWM 配置。"
      ],
      [
        "GPIO 四倍频",
        "driver/encoder_driver.c",
        "编码器 A、B 两相都配置为双边沿中断，程序根据发生变化的引脚和另一路的电平判断方向。"
      ],
      [
        "周期调度",
        "app/scheduler.c",
        "安排传感器读取与控制任务。"
      ],
      [
        "姿态模块",
        "app/bno080_app.c",
        "读取 BNO08x 姿态数据。"
      ],
      [
        "电机控制",
        "app/pid_app.c",
        "处理周期控制任务。"
      ],
      [
        "步进电机",
        "app/step_motor.c",
        "封装步进驱动接口。"
      ],
      [
        "显示",
        "app/oled_app.c",
        "刷新 OLED。"
      ]
    ],
    "source": "https://github.com/hckwhr/hckwhr.github.io/tree/main/projects/mspm0g3507"
  },
  {
    "id": "mspm0g3519",
    "title": "MSPM0G3519 · Keil 开发模板",
    "date": "2026-12-16",
    "category": "开发模板",
    "tags": [
      "MSPM0G3519",
      "Keil",
      "SysConfig"
    ],
    "cover": "msp3519.svg",
    "summary": "通过硬件正交编码器接口读取计数。移植时要同时核对 QEI 实例、轮子正方向和测速周期。模板还包含 BNO08x、灰度、OLED、串口和 PID 示例。",
    "paragraphs": [
      "从 main.c 开始，先调用 SYSCFG_DL_init 初始化外设，随后启动 RTT、串口、传感器、驱动和调度器。主循环反复调用 scheduler_run。",
      "调度表中，姿态任务的周期是 5 ms，编码器与 PID 是 10 ms，灰度是 20 ms，OLED 是 100 ms。",
      "Keil 工程在 keil 目录，目标为 LQFP-64 (PM)。模板声明 MSPM0 SDK 2.08.00.03 和 SysConfig 1.25.0。需要修改引脚时请先核对 empty.syscfg。"
    ],
    "modules": [
      [
        "外设配置",
        "empty.syscfg",
        "引脚、时钟、串口和 PWM 配置。"
      ],
      [
        "硬件 QEI",
        "driver/encoder_driver.c",
        "通过硬件正交编码器接口读取计数。移植时要同时核对 QEI 实例、轮子正方向和测速周期。"
      ],
      [
        "周期调度",
        "app/scheduler.c",
        "安排传感器读取与控制任务。"
      ],
      [
        "姿态模块",
        "app/bno080_app.c",
        "读取 BNO08x 姿态数据。"
      ],
      [
        "电机控制",
        "app/pid_app.c",
        "处理周期控制任务。"
      ],
      [
        "步进电机",
        "app/step_motor.c",
        "封装步进驱动接口。"
      ],
      [
        "显示",
        "app/oled_app.c",
        "刷新 OLED。"
      ]
    ],
    "source": "https://github.com/hckwhr/hckwhr.github.io/tree/main/projects/mspm0g3519"
  },
  {
    id: "24h",
    title: "电赛 24H · BNO085 自动行驶小车",
    date: "2026-12-15",
    category: "电子设计竞赛",
    tags: ["STM32F407", "BNO085", "PID", "循迹"],
    cover: "car.svg",
    summary: "直道用航向角保持方向，弯道根据八路灰度信号循迹。结合编码器反馈和过点计数，让小车在不同路段切换控制方式。",
    paragraphs: [
      "从 A 点向 B 点行驶时，小车在白色直道上没有黑线可跟。程序用 BNO085 提供的航向信息修正方向。进入黑色圆弧后，控制器改用灰度传感器检测出的横向偏差。",
      "小车起步时可能正压在黑线上。为防止刚离开起点就误记一次过点，程序先等待连续白色路面，再启用黑白切换判定。每次确认过点后，由 Car_State_Update 根据题号、点位和圈数决定下一段动作。",
      "这里分享的是基于 STM32F407 的 2024 年 H 题练习版本。程序保留了直线停车、绕场、八字单圈和八字四圈四种路线。"
    ],
    modules: [
      ["任务调度", "User/my_scheduler.c", "初始化传感器和驱动，轮询按键、显示和串口任务。"],
      ["路线与节拍", "User/my_timer.c", "TIM2 每 5 ms 调用采样与控制，管理过点、圈数和路线状态。"],
      ["姿态解算", "User/App/bno08x_app.c", "通过 I²C1 读取旋转向量，处理航向角跨越边界时的跳变。"],
      ["八路灰度", "User/App/gray_app.c", "通过软件 I²C 读取数字量，计算相对黑线的位置。"],
      ["速度反馈", "User/App/encoder_app.c", "读取左右轮编码器，提供速度反馈。"],
      ["运动控制", "User/App/pid_app.c", "切换航向环与循迹环，配合 motor_app.c 输出双轮 PWM。"],
      ["参数与显示", "User/App/usart_app.c", "载入 pid_tune.inc，配合 OLED、按键和 LED 模块调试。"]
    ],
    source: "https://github.com/hckwhr/hckwhr.github.io/tree/main/projects/24h"
  },
  {
    id: "fpga-instrument",
    source: "https://github.com/hckwhr/fpga-instrument",
    title: "高云 FPGA · 灵弦数字乐器",
    date: "2026-10-24",
    category: "硬件设计",
    tags: ["FPGA", "Verilog", "音频"],
    cover: "chip.webp",
    photo: "instrument.webp",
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
    source: "https://github.com/hckwhr/gowin-fpga-toolkit",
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
