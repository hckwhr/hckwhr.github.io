# 电赛 26H · 摆杆钢球控制板

在 Keil MDK 中打开 [bar_ctrl.uvprojx](MDK-ARM/bar_ctrl.uvprojx)。目标为 STM32F407VETx，使用 STM32F4 HAL。原始 CubeMX 配置沿用模板名 `2023.E.ioc`，实际任务以本目录内的 Keil 工程与源码为准。

## 阅读顺序

| 模块 | 源文件 | 作用 |
| --- | --- | --- |
| 启动与调度 | [main.c](Core/Src/main.c)、[task.c](User/task.c) | 配置外设，初始化任务，通过 MultiTimer 运行按键、显示和状态上报 |
| 位置接收 | [ballcam_app.c](User/APP/ballcam_app.c) | USART6 接收数据，校验 CRC，记录有效性、丢帧和超时 |
| 控制节拍 | [ctrl_tick.c](User/Driver/ctrl_tick.c) | TIM2 每 1 ms 中断一次，每 5 次调用 `BarC_Loop` |
| 钢球控制 | [bar_cascade.c](User/APP/bar_cascade.c)、[bar_mech.h](User/APP/bar_mech.h) | 按速度迟滞判断运动状态，用位置误差和速度反馈计算倾角，并换算为脉冲数 |
| 步进电机 | [step_ctrl.c](User/Module/Motor/step_ctrl.c)、[Emm_driver.c](User/Module/Motor/Emm_driver.c) | 通过 UART4 发送步进指令 |
| 行程标定 | [step_calib.c](User/APP/step_calib.c) | 点动、记录机械参考位置、回位 |
| 赛题流程 | [mission_app.c](User/APP/mission_app.c) | 管理复位、选题、启动、停止、折返和超时 |
| 按键与屏幕 | [key_app.c](User/APP/key_app.c)、[display_app.c](User/APP/display_app.c) | 分发按键事件并刷新 OLED |

## 当前范围

第三问先以 +5 cm 为目标，满足位置、速度和保持时间条件后折返至 −5 cm。题号 0 是标定模式，第 4 至 6 问仅有选题入口。原工程保留了部分循迹车模块，实际调度以 `User/task.c` 和 `User/Driver/ctrl_tick.c` 为准。

这里仅提供控制板端。USART6 配置为 115200 波特率，接收 10 字节帧。前两字节为 `AA 55`，随后依次是有符号位置（每单位 0.01 cm）、有符号速度（每单位 0.1 cm/s）、有效标志、帧号和 CRC16-MODBUS。多字节字段采用小端序，CRC 覆盖前 8 字节。外部数据源需匹配此协议。

保留原始代码编码与库许可证。编译输出、调试器个人配置和外部相机应用均未收录。机械参数与装配有关，未对本次公开副本做实机验证。
