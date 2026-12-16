# MSPM0G3519 · Keil 外设模板

打开 [Keil 工程](keil/empty_LP_MSPM0G3519_nortos_keil.uvprojx)。目标为 MSPM0G3519、LQFP-64 (PM)。配置文件声明 MSPM0 SDK 2.08.00.03 和 SysConfig 1.25.0。保留原工程中的 DriverLib 配置文件，调整外设时请从 [empty.syscfg](empty.syscfg) 重新生成。

| 模块 | 文件 | 功能 |
| --- | --- | --- |
| 启动 | [main.c](main.c) | 初始化外设、RTT、传感器与调度器 |
| 调度 | [scheduler.c](app/scheduler.c) | 轮询按键、串口、姿态、编码器、PID、灰度与 OLED |
| 编码器 | [encoder_driver.c](driver/encoder_driver.c) | 使用 SysConfig 的 QEI 正交编码器接口读取计数。 |
| 姿态 | [bno080_app.c](app/bno080_app.c) | 初始化并读取 BNO08x |
| 灰度 | [gray_app.c](app/gray_app.c) | 处理灰度传感器信号 |
| 控制 | [pid_app.c](app/pid_app.c) | 周期执行控制计算 |
| 执行 | [motor_drv8871.c](driver/motor_drv8871.c)、[step_motor.c](app/step_motor.c) | 直流电机和步进电机接口 |
| 显示与调试 | [oled_app.c](app/oled_app.c)、[usart_app.c](app/usart_app.c) | OLED 刷新与串口通信 |

工程来自米醋 MSPM0 模板，保留原始代码署名。实际接线、转向和编码器方向需按所用板卡核对。
