# Micu_MSPM0_24H · 2024 电赛 H 题「自动行驶小车」（六轴角度环 + 鱼眼循弧）

> 由 `Micu_MSPM0_RaceTemplate` 复制而来，在其上叠 **H 题四问任务状态机**。参考 `24_h_ok_bno08x` 四问逻辑，8 路灰度换成本车鱼眼。
> 目标硬件：米醋二号全套板 + 天猛星 MSPM0G3507（经 McoreM0 转接板）+ **XDS110** 烧录。
> 传感：**六轴陀螺仪（I2C 0x48）** 稳直线航向 + **鱼眼循迹 Path Fish（UART1 AF 口）** 循黑色圆弧。
> 作者：郝晨凯

---

## 1. 这是什么

2024 H 题小车工程：赛道 = 两段**黑色圆弧线**（左弧 A↔D / 右弧 B↔C）+ 空白直线段（A-B 上 / C-D 下）。
- **直线段** = 六轴**角度环**稳航向走（无线）；**圆弧段** = **鱼眼循迹**走黑弧。
- **过点计数** = 直线时鱼眼"找到线"(入弧) / 圆弧时鱼眼"丢线"(出弧)，每点 LED 声光一次。

### 三键操作（KEY1=NRST 不可用）
| 键 | 停车态 | 说明 |
|----|--------|------|
| **KEY2**(PB24) | 选题：每按 题1→2→3→4→1… | OLED 行0 `Q<n>` 显示当前题 |
| **KEY3**(PA27) | 启动当前选中题 | 先 `yaw_reset()` 把当前朝向记为 0°（**起题前务必把车摆正朝 B/朝 C**）|
| **KEY4**(PA26) | 立即停车（任何时候）| 安全键 |

### 四问路径
| 题 | 路径 | 分段 |
|----|------|------|
| 1 | A→B 停 | 直线(0°) —— **纯角度环,先调这题的 PID** |
| 2 | A→B→C→D→A | 直线0° / 右弧循迹 / 直线-180° / 左弧循迹 |
| 3 | A→C→B→D→A | 斜线≈-39° / 右弧 / 原地转到≈-149°+斜线 / 左弧 |
| 4 | 问3 路径 ×4 圈 | 同问3，满 4 圈停 |

> ⚠️ **进度**：题1(A→B 直线+到点停+声光) 已实现、可直接上车调**角度环**（`mission_app.c` 顶部 `ANGLE_KP/KI/KD`）。
> 题2/3/4 状态机框架齐全，但**斜线航向 `YAW_AC(-39)/YAW_BD(-149)` 是参考工程他们场地的实测值，必在你场地重标**——每过一点串口已打印 `PT n yaw=...`，照读数改宏即可。
> ⚠️ **声光**：本转接板无蜂鸣器，先用 **LED2(PA23)** 闪 500ms 表示过点；接了蜂鸣器在 `mission_app.c` 的 `signal_update()` 里并上即可。

| 能力 | 配置 |
|------|------|
| 主频 | HFXT 40MHz(PA5/PA6) → SYSPLL → **MCLK 80MHz** |
| 心跳 | SysTick `period=80000` → **1ms** 递增 `uwTick`，喂静态调度器 |
| 调试 | 板载 **DEBUGSS SWD**：SWDIO=PA19 / SWCLK=PA20（接 XDS110） |
| 控制台 | **UART0** PA10(TX)/PA11(RX) **115200**，DMA 循环收 + RingBuffer + RX 超时中断（调 PID 波形需高波特率）|
| 指示 | 4×LED：PB1 / PA23 / PB14 / PA7（低有效，`led_task` 500ms 翻转 LED1 心跳） |
| 电机 | DRV8871 双 PWM：左 TIMG7(PB15/PB16) / 右 TIMA1(PB2/PB3)，命令空间 0~999 |
| 编码器 | 双轮 GPIO 外部中断计数(PB8~11) 1x 解码 → cm/s；EN=PA30/PA29 开 TXS0102 |
| 循迹 | **鱼眼 Path Fish** UART1(TX=PB6/RX=PA9,115200)：循**黑色圆弧** + "有线/丢线"作过点跨越信号 |
| 陀螺 | **六轴融合模块 0x48@I2C1**(SDA=PA16/SCL=PA17)：读 `0xBB` 得 Yaw(°)，`get_yaw()` 相对起点 **[-180,180)** |
| 控制 | 角度环(直线,位置式) + 循弧环(位置式PD) + 每轮速度环(增量式) 串级，**5ms**；KEY3 起题/KEY4 停 |
| 显示 | OLED SSD1306(I2C0)：行0=`Q<题> P<点> L<圈>`、行1=Yaw+目标航向；跑题时跳过以护控制环 |

跑起来现象：**LED1 每 0.5s 闪一次**（心跳），串口 **115200**；停车态 OLED 行0=`Q1 RDY P0 L0`、行1=`Y<航向> T0`。**KEY2** 切题（OLED `Q<n>` 变）→ 摆正车头 → **KEY3** 起题 → 车按当前题跑，每过一点 **LED2 闪 0.5s** + 串口打 `PT n yaw=...`；**KEY4** 随时停。

> ★ **调角度环**（`mission_app.c` 顶部 `ANGLE_KP/KI/KD`，起点 Kp=1.0/Ki=0/Kd=0）：先选 **题1**（A→B 纯直线）。`MISSION_TUNE_PRINT=1` 时跑直线段每拍打 `目标,实测`(×10=0.1°) → **VOFA+ FireWater @115200** 看航向阶跃/收敛。转向反了把 `run_straight()` 里 `−corr/＋corr` 对调。调好把 `MISSION_TUNE_PRINT` 置 0。
> ⚠️ **起题前务必把车头摆正**（题1/2 朝 B、题3/4 朝 C）：`KEY3` 会把当下朝向记为 0°，摆歪则所有航向目标全偏。
> ⚠️ 串口 **115200**（VOFA+ / 串口助手都要设 115200）。KEY2 已做 10ms 去抖 + 上升沿，一按一响应、机械抖动不连跳。
> ⚠️ **编码器标定**：`driver/encoder.h` 按 **MG513XL GMR 500 线 × 28:1 = 14000 脉冲/圈**、轮径 6.5cm 设。你的 MG513XL 减速比 1:28 已对上；**GMR 线数按 500 假设**——上车前手转一圈车轮看编码器计数应 ≈14000 核实，不对就改 `ENC_*` 宏。

---

## 2. 目录结构（米醋四层）

```
Micu_MSPM0_RaceTemplate/
├── empty.syscfg            # SysConfig：时钟/GPIO/UART(0控制台+1鱼眼)/DMA/PWM/I2C/SysTick（图形化改这里）
├── main.c                  # 入口：SYSCFG_DL_init → 各 init → scheduler_run 大循环
├── bsp/
│   └── bsp_system.h        # ★一站式总头：所有 .c 只 #include 这一个
├── driver/                 # 框架底座 + 硬件抽象（可 include 厂商 HAL）
│   ├── scheduler.c/.h      # 静态任务表 + uwTick + SysTick_Handler + DL_Delay
│   ├── ringbuffer.c/.h     # RT-Thread 环形缓冲（UART DMA 配套）
│   ├── motor.c/.h          # DRV8871 双 PWM 编码电机（TIMG7/TIMA1）
│   ├── encoder.c/.h        # 双轮外部中断计数 + cm/s 测速（EMA 滤波）
│   ├── pid.c/.h            # 通用 PID（位置式 + 增量式）
│   ├── fisheye.c/.h        # 鱼眼循迹 Path Fish（UART1 RX 中断收帧 + 12 路加权质心）
│   ├── i2c_bsp.c/.h        # MSPM0 I2C 阻塞读写（OLED/六轴复用）
│   ├── oled.c/.h + oledfont.h  # SSD1306 128x32
│   └── sixaxis.c/.h        # 六轴融合模块 I2C 驱动（0x48@I2C1）
├── app/                    # 业务任务（经 bsp_system.h 间接用 HAL）
│   ├── led_app.c/.h        # 4×LED 心跳
│   ├── usart_app.c/.h      # UART0 控制台驱动（DMA 游标追赶）
│   ├── control_app.c/.h    # 循迹 + 速度环 串级控制（KEY2 起停 / KEY4 急停）
│   ├── display_app.c/.h    # OLED + 串口显示（唯一测速消费者）
│   ├── gyro_app.c/.h       # 六轴集成层（连续化 yaw / 相对零点）
│   └── keytest_app.c/.h    # 按键电机验证（默认不注册，手测电机时启用）
├── docs/
│   └── 引脚对照_天猛星裸板_vs_M0转接板.md
├── targetConfigs/
│   └── MSPM0G3507.ccxml    # ★已配 XDS110 调试器
├── .ccsproject / .project / .cproject   # CCS 工程封装（TICLANG 4.0.4 / cortex-m0plus / soft-float）
└── .gitignore
```

> **架构约定**：硬件寄存器访问下沉到 `driver/`（直接 include `ti_msp_dl_config.h`）；`app/` 层只经 `bsp/bsp_system.h` **间接**拿厂商类型，不直接 include 厂商 HAL、不用 extern 跨模块变量（跨模块状态走 getter/setter）。这是对课程原版的唯一微调，框架实质不变。

---

## 3. 导入 CCS 并编译

> ⚠️ **工程路径必须纯 ASCII（无中文、无空格）！** TI 的 gmake+SysConfig 工具链在 Windows 上无法处理非 ASCII 路径，中文会被按 GBK/UTF-8 错误解码成乱码导致 `empty.syscfg does not exist`。
> ⚠️ **移动工程后必须删掉 `Debug/` 文件夹**：CCS 生成的 makefile 会**写死原路径的绝对地址**，不删则即使移到 ASCII 路径仍去找旧路径。CCS 里做 **Project → Clean** 即可重新生成。

1. **CCS**（Theia 版，装好 **MSPM0 SDK 2.10.00.04** + **SysConfig 1.26.2**）。
2. `File → Import → CCS Projects → Select search-directory` 选本文件夹 → 勾选 `Micu_MSPM0_Template` → Finish。
   - 搜索目录选本文件夹的上级即可，工程名显示为 **Micu_MSPM0_RaceTemplate**。
   - **不要**勾 "Copy projects into workspace"（保持在原位，便于 git）。
3. 打开 `empty.syscfg` 确认无红叉（SDK/SysConfig 版本要对上）。
4. `Project → Build`（或锤子图标）。首次会先跑 SysConfig 生成 `ti_msp_dl_config.c/.h`、`startup_mspm0g3507_ticlang.c`、`device.cmd.genlibs` 到 `Debug/`，再编译全部 `.c`。
   - 期望：`**** Build Finished ****`，0 error。

> 若版本号不同：SDK/SysConfig 版本在 `.cproject`(第 27 行 PRODUCTS) 和 `empty.syscfg` 头部 `@versions`，按本机实际装的版本改。

---

## 4. XDS110 烧录 / 调试

硬件接线（转接板底部 U20 排针或天猛星模块 SWD 口）：

| XDS110 | MSPM0 | 说明 |
|--------|-------|------|
| SWDIO | **PA19** | 数据 |
| SWDCLK/TCK | **PA20** | 时钟 |
| GND | GND | **必须共地** |
| 3V3 | 3V3 | 可选（若不给板单独供电时取电） |
| nRST | NRST | 可选（更稳的复位） |

步骤：
1. `targetConfigs/MSPM0G3507.ccxml` 已设为 **Texas Instruments XDS110 USB Debug Probe** —— 打开可点 *Test Connection* 验证。
2. 点 **Debug（🐞）** → CCS 自动 build + 下载 + 复位 → 停在 `main`。
3. `Resume(F8)` 运行 → 看 LED1 心跳。

> 命令行下载（可选）：`dslite -c targetConfigs/MSPM0G3507.ccxml -e -f Debug/Micu_MSPM0_RaceTemplate.out`
> **BSL 兜底**（芯片锁了/SWD 连不上）：按住 BOOT(PA18) 上电进 BSL，UART 走 PA10/PA11 + UniFlash；细节见 mspm0-ccs skill `references/bsl_flashing.md`。

---

## 5. 怎么加一个新外设 / 新任务（模板扩展套路）

**三步**，以「加一个 100ms 采样任务」为例：

1. **SysConfig 加外设**：打开 `empty.syscfg` → 图形化加 ADC/TIMER/…（或直接在文件里 `addInstance`）→ 保存。生成宏形如 `ADC12_0_INST` / `DMA_CHx_CHAN_ID`。
   - ⚠️ **DMA 铁律**：SysConfig 里的 `$name`（如 `DMA_CH0`）**≠** 硬件通道号，代码里一律用生成的 `*_CHAN_ID` 宏。
2. **写 app 模块**：新建 `app/adc_app.c/.h`，`.h` 里 `#include "bsp/bsp_system.h"`，实现 `void adc_init(void)` 和 `void adc_task(void)`；把 `#include "app/adc_app.h"` 加进 `bsp/bsp_system.h` 的 app 分区。
3. **注册**：`main.c` 里加 `adc_init();`；`driver/scheduler.c` 的 `scheduler_task[]` 加一行 `{adc_task, 100, 0}`。重新 Build。

> 新 `.c` 会被**目录扫描**自动纳入编译，无需手动改工程文件（不同于 Keil 要手加 `.uvprojx`）。

### 本车确切引脚映射（米醋 M0 转接板 V1.0，扩展时照抄）

| 外设 | MSPM0 引脚 / 定时器 | 备注 |
|------|---------------------|------|
| 左电机 PWM | AIN1=**PB16**(TIMG7_C1) / AIN2=**PB15**(TIMG7_C0) | DRV8871 双 PWM |
| 右电机 PWM | BIN1=**PB3**(TIMA1_C1) / BIN2=**PB2**(TIMA1_C0) | |
| 左编码器 QEI | M1A=**PB11**(TIMG8_C1) / M1B=**PB10**(TIMG8_C0) | **先拉 ENCODER1_EN=PA30** 使能 TXS0102 |
| 右编码器 QEI | M2A=**PB9**(TIMA0_C1) / M2B=**PB8**(TIMA0_C0) | **先拉 ENCODER2_EN=PA29** |
| 步进 STEP1 | UART1 TX=**PB4**/RX=**PB5** | 张大头 Emm_V5，115200 |
| 步进 STEP2 | UART3 TX=**PB12**/RX=**PB13** | |
| 舵机(半双工) | UART2 TX=**PB17**/RX=**PB18** + LPTX_EN=**PA12**/LPRX_EN=**PB23** | SERVO_UART_EN=**PB7**；与 CAM 共 UART2 |
| **六轴陀螺仪(0x48)** | I2C1 SDA=**PA16**/SCL=**PA17**（本模块只需 4 线；RST=PA2/INT=PA21 未用） | 4 线(SDA/SCL/GND/3V3)插陀螺槽；写 `0xBB` 读 8B → Yaw |
| OLED | I2C0 SDA=**PA0**/SCL=**PA1** | SSD1306 128x32 |
| **鱼眼循迹 Path Fish** | UART1 **TX=PB6(AF_AD0) / RX=PA9(AF_AD1)**, 115200 | 插控制板"灰度(AF)口"；`#`+12×`0/1`+`!`，`1`=压线，主控只收 RX |
| 蓝牙 | UART0 PA10/PA11 | ⚠️ 与 BSL/本模板控制台共脚，二选一 |
| LED1-4 | PB1 / PA23 / PB14 / PA7 | 低有效（本模板已用） |
| KEY2-4 | PB24 / PA27 / PA26 | 上拉，按下=0（KEY1=NRST 慎用） |

> **共享总线警示**：UART2=舵机↔CAM、I2C1=陀螺↔CAM、I2C0=OLED↔灰度I2C版、UART0=蓝牙↔BSL/控制台 —— 各二选一。
> 完整硬件资料见规则库 `~/.claude/rules/embedded/boards/micu-v2/08_M0转接板.md`。

---

## 5.5 六轴陀螺仪 / 鱼眼 用法与调参

### 六轴陀螺仪（已集成，`app/gyro_app` + `driver/sixaxis`）
- 接线 **4 线**：模块 `SDA→PA16 / SCL→PA17 / GND→GND / 3V3→3V3`（插控制板陀螺槽 = I2C1）。上电看串口应打 `SixAxis @0x48 OK`；`NO-ACK` 则查接线/供电/地址。
- 模块**内部已做姿态融合**，写命令字 `0xBB` 直接读出 Yaw，**无需自己积分陀螺**。
- API：`get_yaw()` = 相对上电起点的连续航向(度，可超 ±180/累计圈)；`get_roll()/get_pitch()` 绝对角；`gyro_is_ready()` 在线判据。
- 归零：`yaw_reset()` 软件把当前朝向记为 0°；`sixaxis_yaw_zero()` 硬件归零(写模块 flash)；`sixaxis_calib_bias()` 零偏校准(**期间务必静止约 6 秒**)。

### 加"角度环"走直线 / 定角转弯（可选，默认只循线）
当前 `control_task` 是**纯循线**，陀螺只做遥测。要用陀螺稳航向，在 `control_app.c` 第 6 步"差速叠加"处，把角度 correction 叠加/替换循线 correction：
```c
/* control_init 里：pid_init(&s_angle, 1.0f, 0.0f, 4.0f, 0.0f, 400.0f);  // Kp/Ki/Kd 起点=KB第六讲 */
float yaw_corr  = pid_calculate_positional(&s_angle, get_yaw() - target_yaw); /* target_yaw:直线=起步时 get_yaw();定角=起点±角度 */
float left_cmd  = pid_constrain(out_l + yaw_corr, -CMD_LIMIT, CMD_LIMIT);
float right_cmd = pid_constrain(out_r - yaw_corr, -CMD_LIMIT, CMD_LIMIT);
```
增益起点 `Kp=1.0 / Ki=0 / Kd=4.0`，上车整定；转向反了把 `+/-` 对调。**循线环与角度环二选一注入，别同拍都写**（后写的覆盖先写的）。

### 鱼眼循迹调参
- **极性**：帧里 `'1'`=压线。若实测相反，改 `driver/fisheye.h` 的 `FISHEYE_LINE_ON` 为 `0`。
- **看数据**：停车态直接看 OLED 行0（12 路 0/1）或串口 `FE ...`；或把 `fisheye.h` 的 `FISHEYE_PRINT_TEST` 设 1 并在 `scheduler.c` 注册 `fisheye_task`。
- **追线方向反了**：`control_app.c` 第 6 步两行 `+correction / -correction` 对调（见该处注释）。
- **循线增益** `LINE_KP/LINE_KD` 在 `control_app.c` 顶部；权重量纲(±12.5)与旧灰度一致 → 八字小车增益可直接复用。
- **断线保护**：`fisheye.c` 内 `FISHEYE_TIMEOUT_MS`(100ms) 内没收到帧即判离线，`fisheye_line_error` 返回 0 → 控制环保持上次偏差，不会乱冲。

---

## 5.6 PID 调参工作流（★当前默认 `TUNE_MODE=1`）

**目标**：VOFA+ 看「目标 vs 实测」双曲线，**先调左轮速度环、再调右轮**，目标速度 40 cm/s（增量式，5ms，电赛第六讲结构）。

**工具**：XDS110 烧录；UART0(PA10/PA11) → USB 转 TTL / 板载串口 → **VOFA+：波特率 115200，协议选 FireWater**（逐行 `目标,实测\n`，画两条曲线）。

**调左轮（一步步）**：
1. `app/control_app.h` 确认 `TUNE_MODE=1`、`TUNE_WHEEL=TUNE_LEFT`。
2. `app/control_app.c` 顶部增益从 0 起：`SPD_KP=0 / SPD_KI=0 / SPD_KD=0`。
3. **车轮离地**，编译烧录，VOFA+ 连 115200。
4. 按 **KEY2** → 串口回 `TUNE RUN wheel=LEFT target=40`，VOFA+ 出两条线（目标恒 40、实测此刻 0，因 Kp=0 轮不转 = 正常）。
5. **加 Kp**：`SPD_KP` 改 `2` → 编译烧录 → KEY2 → 看实测能否爬向 40。爬不上/太肉 → Kp 加大(3/5/7…)；到 40 附近但**高频抖/啸叫** → Kp 回小一点。
6. **加 Ki 消静差**：实测稳但**停在 35 上不到 40**(稳态静差) → `SPD_KI` 从 `0.1` 起慢慢加到能压满 40；Ki 过大→超调/来回荡，减小。
7. **Kd**：增量式一般留 0；毛刺大想更稳可加 `0.1~0.5`，对噪声敏感别贪多。
8. 记下左轮最终 `SPD_KP/KI/KD`。

**调右轮**：`TUNE_WHEEL` 改成 `TUNE_RIGHT`，重复 4~8（左右电机一致时增益通常接近）。

**收尾成车**：两轮调好 → `control_app.h` 把 `TUNE_MODE` 改 **0** → 正式循迹车（双轮速度环 + 鱼眼循线，KEY2 起停/KEY4 急停）。左右增益不同就把 `control_init` 里两个 `pid_init` 分别填。

> - VOFA+ 无在线下发，**每改一次增益都要重新编译烧录**。想"改数不重编译"→ 切 CarPID Tuner（我给你注入 `pc_protocol`），说一声。
> - 波形太粗：串口打的是整数 cm/s；要 0.1 cm/s 更细，把 `control_app.c` 里 `"%d,%d\n"` 两个值都 ×10 打印。
> - "按 KEY2 轮子不转" 十有八九是 **Kp 还是 0**，不是按键——串口有 `TUNE RUN` 就说明按键已生效。

---

## 6. 注意事项（MSPM0 专项）

- **无硬件 FPU**：控制环用定点/IQMath + MATHACL，`my_printf` 慎用 `%f`。
- **GPIO 中断**统一进 `GROUP1_IRQHandler`（不像 STM32 每线独立 EXTI）。
- **收尾**：改完必在 CCS 里 Build 验证 0 error 才算完成；下载后用串口/逻辑分析仪看真实数据再下结论。
- 本模板控制台 UART0 占 PA10/PA11 = 蓝牙/BSL 脚；若要同时用蓝牙，把控制台换到其它 UART。
