# 电赛 24H · BNO085 自动行驶小车

这是在 STM32F407VETx 上实现的 2024 年 H 题练习工程。使用 Keil MDK 打开 [ctrl_c_project.uvprojx](MDK-ARM/ctrl_c_project.uvprojx)，CubeMX 文件为 [ctrl_c_project.ioc](ctrl_c_project.ioc)。

## 模块索引

| 模块 | 源文件 | 作用 |
| --- | --- | --- |
| 启动与调度 | [main.c](Core/Src/main.c)、[my_scheduler.c](User/my_scheduler.c) | 初始化传感器、编码器和驱动，轮询串口、按键、LED、OLED 与诊断任务 |
| 控制周期与路线 | [my_timer.c](User/my_timer.c) | TIM2 中断分频，过点检测、计圈和路线状态切换 |
| 姿态 | [bno08x_app.c](User/App/bno08x_app.c)、[bno08x_hal.c](User/Module/bno08x/bno08x_hal.c) | I²C1 上读取 BNO08x 旋转向量并处理连续航向角 |
| 灰度 | [gray_app.c](User/App/gray_app.c)、[software_iic.c](User/Module/grayscale/software_iic.c) | 软件 I²C 采集八路灰度信号，计算循迹偏差 |
| 车轮反馈 | [encoder_app.c](User/App/encoder_app.c)、[encoder_driver.c](User/Module/encoder/encoder_driver.c) | 读取左右轮编码器速度 |
| 运动控制 | [pid_app.c](User/App/pid_app.c)、[motor_app.c](User/App/motor_app.c) | 根据路段选择航向环或循迹环，控制两侧电机 |
| 参数与诊断 | [usart_app.c](User/App/usart_app.c)、[pid_tune.inc](User/App/pid_tune.inc) | 调参命令与诊断数据输出 |
| 人机交互 | [key_app.c](User/App/key_app.c)、[oled_app.c](User/App/oled_app.c)、[led_app.c](User/App/led_app.c) | 处理选题与状态提示 |

## 从一个控制周期读起

每 5 ms 依次执行 `Encoder_Task`、`Gray_Task`、`bno080_task` 和 `PID_Task`。传感器实际更新频率取决于其配置。起步阶段先等待连续白地，之后根据黑白切换更新点位，由 `Car_State_Update` 决定下一段动作。

模式 1 为直线停车，模式 2 为绕场一圈，模式 3 为八字一圈，模式 4 为八字四圈。当前版本以 BNO08x 为姿态来源，目录中保留的 JY901S 驱动没有在启动流程中启用。

保留原始代码编码和库许可证。未收录重复压缩包、独立外设演示、报告和编译输出。本次公开副本未做实车验证。
