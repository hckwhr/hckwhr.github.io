# 天猛星 MSPM0G3507 引脚对照：**裸板** vs **M0 转接板**

> 作者：红尘客 ｜ 依据：`立创·天猛星MSPM0G3507开发板原理图.pdf`(2024-11-14，裸板) + 米醋 M0 转接板原理图 V1.0(2026-04-18，转接板)
> **本文专治"两套引脚混用"的坑**。写任何引脚代码前，先确定你现在是哪种硬件形态。

---

## 0. 一句话

**同一个 MSPM0 引脚，在"裸板"和"装在 M0 转接板上"是完全不同的功能。** 例如 `PB22` 裸板是用户 LED、转接板上没用；`PB1` 裸板是普通 IO、转接板上是 LED1；`PB6/PB7/PB8/PB9` 裸板是板载 SPI FLASH、转接板上是灰度/舵机使能/右编码器。**别拿一套的引脚往另一套上套。**

---

## 1. 你现在用的是哪种？（先判断）

| 形态 | 长相 | 板载 LED 在哪 | 典型场景 |
|---|---|---|---|
| **① 天猛星 M0 裸板**（立创·天猛星红板） | 单独一块红色小板 + XDS110/串口，没接米醋 | **PB22**（用户）+ PWR1（电源常亮） | 学习/验证工具链、跑本模板 |
| **② 天猛星 + 米醋 M0 转接板** | 天猛星插在米醋 M0 转接板上，转接板再插控制板 | **PB1/PA23/PB14/PA7**（转接板 4 灯） | 做循迹小车（电机/编码器/舵机/灰度…） |

> 现在跑本模板、看 PB22 闪 = 形态①。做小车 = 形态②，届时按第 3 节改引脚。

---

## 2. 【形态①】天猛星 M0 裸板 板载引脚（原理图核实）

| 板载外设 | MSPM0 引脚 | 说明 |
|---|---|---|
| **用户 LED**（唯一可控） | **PB22** | PB22→R19(2k)→LED→GND，**高电平点亮** |
| 电源指示灯 PWR1 | —（接 3V3） | 常亮，**不可控** |
| **用户按键 S2** | **PB21** | 按下触发 |
| BSL 按键 S1 | **PA18** | 上电按住进 BSL |
| **SWD 调试** | **PA19**(SWDIO) **PA20**(SWCLK) **NRST** | XDS110/J-Link 接这 |
| **板载 USB 串口**（CH340E） | **PA10**(U0TX) **PA11**(U0RX) | UART0，插 USB 即虚拟 COM，**本模板控制台走这** |
| 板载 SPI FLASH（W25Q） | **PB6**(CS) **PB7**(POCI) **PB8**(PICO) **PB9**(SCK) | SPI1 |
| SPI-LCD/OLED 接口（选装 H8） | **PB9**(SCL) **PB8**(SDA) **PB10**(RES) **PB11**(DC) **PB14**(CS) **PB26**(BLK) | 与 FLASH 共 SPI1，另用 CS |
| HFXT 40MHz 晶振 | **PA5**(HFXIN) **PA6**(HFXOUT) | 主时钟源（→80MHz） |
| LFXT 32.768k 晶振 | **PA3**(LFXIN) **PA4**(LFXOUT) | RTC |
| ROSC | **PA2** | R18 100k 精密电阻 |
| VREF | **PA23**(VREF+) **PA21**(VREF-) | 参考电压 |
| I2C 开漏上拉 | **PA0** **PA1** | R20/R21 4.7k（给 I2C0） |
| 全 GPIO 引出 | U21/U22（2×40×2 排针） | 其余脚都引到排针 |

> ⚠️ 旧笔记（"红板引脚占用.md"）曾误载 **PA0 红 LED / PB22-26-27 RGB / 光敏 / 热敏 / OPA**——本原理图（3 页：core/power/extension）**没有**这些，只有上表所列。以本表为准。

---

## 3. 【形态②】天猛星 + 米醋 M0 转接板 引脚（小车）

> 天猛星插上 M0 转接板后，引脚经电平转换连到米醋控制板的外设槽位。详见 `~/.claude/rules/embedded/boards/micu-v2/08_M0转接板.md`。

| 外设 | MSPM0 引脚 | 定时器/总线 | 使能脚 |
|---|---|---|---|
| 左电机 PWM | AIN1=**PB16** / AIN2=**PB15** | TIMG7_C1 / C0 | — |
| 右电机 PWM | BIN1=**PB3** / BIN2=**PB2** | TIMA1_C1 / C0 | — |
| 左编码器 QEI | M1A=**PB11** / M1B=**PB10** | TIMG8 | **ENCODER1_EN=PA30** |
| 右编码器 QEI | M2A=**PB9** / M2B=**PB8** | TIMA0 | **ENCODER2_EN=PA29** |
| 步进 STEP1 | TX=**PB4** / RX=**PB5** | UART1 | — |
| 步进 STEP2 | TX=**PB12** / RX=**PB13** | UART3 | — |
| 舵机（半双工） | TX=**PB17** / RX=**PB18** | UART2 | LPTX_EN=**PA12** / LPRX_EN=**PB23** / SERVO_UART_EN=**PB7** |
| 摄像头 CAM | UART=**PB17/PB18**（与舵机共用） · I2C=**PA16/PA17**（与陀螺共用） | UART2 / I2C1 | CAM_UART_EN=**PB0** |
| 陀螺 BNO085 | SDA=**PA16** / SCL=**PA17** | I2C1 | RST=**PA2** / INT=**PA21** |
| OLED | SDA=**PA0** / SCL=**PA1** | I2C0 | — |
| 灰度（感为无MCU+辅助板，2 线串行） | CLK=**PA9** / DAT=**PB6** | 位带串行 | ERR=**PA13** / KEY=**PB21** |
| 灰度（感为 I2C 版，二选一） | SDA=**PA0** / SCL=**PA1** | I2C0（与 OLED 共线） | — |
| 蓝牙 | TX=**PA10** / RX=**PA11** | UART0 | — |
| **LED1~4** | **PB1 / PA23 / PB14 / PA7** | GPIO 低有效 | — |
| 按键 KEY1~4 | **NRST** / **PB24** / **PA27** / **PA26** | GPIO | KEY1=NRST 慎用 |
| SWD | **PA19** / **PA20** / NRST | — | — |

---

## 4. ⚠️ 同一引脚，两板含义完全不同（**最容易踩的坑**）

| MSPM0 引脚 | 【①裸板】 | 【②M0 转接板】 |
|---|---|---|
| **PB22** | **用户 LED** ← 本模板心跳灯 | 未用（引出） |
| **PB1** | 普通 IO / SPI1_CS3 | **LED1** |
| **PA23** | VREF+ | **LED2** |
| **PB14** | LCD_CS（引出） | **LED3** |
| **PA7** | 引出 | **LED4** |
| **PB21** | **用户按键 S2** | 灰度 AF_KEY |
| **PA0 / PA1** | I2C 开漏上拉 | **OLED / 灰度 I2C0** |
| **PA2** | ROSC | 陀螺 G_RST |
| **PA21** | VREF- | 陀螺 G_INT |
| **PB6** | SPI FLASH CS | 灰度 AF_DAT |
| **PB7** | SPI FLASH POCI | SERVO_UART_EN |
| **PB8 / PB9** | SPI FLASH PICO/SCK（也是 LCD） | **右编码器 M2B/M2A** |
| **PB10 / PB11** | LCD RES/DC（引出） | **左编码器 M1B/M1A** |
| **PB2 / PB3** | 引出 | 右电机 BIN2/BIN1 |
| **PB15 / PB16** | 引出 | 左电机 AIN2/AIN1 |
| **PB17 / PB18** | 引出 | 舵机/CAM UART2 |
| **PA9** | 引出 | 灰度 AF_CLK |
| **PA12 / PB23** | 引出 | 舵机 LPTX_EN / LPRX_EN |
| **PA16 / PA17** | 引出 | 陀螺/CAM I2C1 |
| **PA29 / PA30** | 引出 | 编码器使能 EN |
| **PB0** | 引出 | CAM_UART_EN |

---

## 5. ✅ 两板**通用**的引脚（放心用，不用改）

| 引脚 | 功能 | 两板一致原因 |
|---|---|---|
| **PA5 / PA6** | HFXT 40MHz 晶振 → MCLK 80MHz | 时钟源硬件相同 |
| **PA19 / PA20 / NRST** | SWD 调试下载 | 调试口固定 |
| **PA10 / PA11** | **UART0 控制台**（裸板=CH340 USB 串口；转接板=蓝牙口） | 都是 UART0，都能当串口用 |
| PA18 | BSL 按键 | 都保留 |

> 本模板的**时钟、SWD、UART0 控制台**都落在通用脚上 → **裸板和小车都不用改**。唯一要改的是 **LED**。

---

## 6. 对本模板（Micu_MSPM0_Template）的影响

| 项 | 裸板（现在） | 换到 M0 转接板小车 |
|---|---|---|
| 心跳 LED | **PB22**（`empty.syscfg` LED_1 + `led_app.h` LED1_PIN 已配这个） | 改成 **PB1**（或 PB1/PA23/PB14/PA7 四灯） |
| 控制台 UART0 | PA10/PA11 ✓ | 不变 ✓ |
| 时钟 / SysTick / SWD | PA5-6 / — / PA19-20 ✓ | 不变 ✓ |

**改 LED 只需两处**（都在本模板里，已标注释）：
1. `empty.syscfg`：`GPIO1.associatedPins[0].pin.$assign = "PB22"` → `"PB1"`，`port` → `"PORTB"`
2. `app/led_app.h`：`#define LED1_PIN DL_GPIO_PIN_22` → `DL_GPIO_PIN_1`

---

## 附：权威来源

- 裸板：`立创·天猛星MSPM0G3507开发板原理图.pdf`（core/power/extension 三页）+ `天猛星MSPM0G3507开发板引脚图.pdf`
- 转接板：米醋 M0 转接板原理图 V1.0 → `~/.claude/rules/embedded/boards/micu-v2/08_M0转接板.md` §四
- 芯片：`mspm0g3507芯片手册（中文）.pdf`
