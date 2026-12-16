/*
 * Copyright (c) 2023, Texas Instruments Incorporated - http://www.ti.com
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * *  Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * *  Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * *  Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/*
 *  ============ ti_msp_dl_config.h =============
 *  Configured MSPM0 DriverLib module declarations
 *
 *  DO NOT EDIT - This file is generated for the MSPM0G351X
 *  by the SysConfig tool.
 */
#ifndef ti_msp_dl_config_h
#define ti_msp_dl_config_h

#define CONFIG_MSPM0G351X
#define CONFIG_MSPM0G3519

#if defined(__ti_version__) || defined(__TI_COMPILER_VERSION__)
#define SYSCONFIG_WEAK __attribute__((weak))
#elif defined(__IAR_SYSTEMS_ICC__)
#define SYSCONFIG_WEAK __weak
#elif defined(__GNUC__)
#define SYSCONFIG_WEAK __attribute__((weak))
#endif

#include <ti/devices/msp/msp.h>
#include <ti/driverlib/driverlib.h>
#include <ti/driverlib/m0p/dl_core.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 *  ======== SYSCFG_DL_init ========
 *  Perform all required MSP DL initialization
 *
 *  This function should be called once at a point before any use of
 *  MSP DL.
 */


/* clang-format off */

#define POWER_STARTUP_DELAY                                                (16)


#define GPIO_HFXT_PORT                                                     GPIOA
#define GPIO_HFXIN_PIN                                             DL_GPIO_PIN_5
#define GPIO_HFXIN_IOMUX                                         (IOMUX_PINCM10)
#define GPIO_HFXOUT_PIN                                            DL_GPIO_PIN_6
#define GPIO_HFXOUT_IOMUX                                        (IOMUX_PINCM11)
#define CPUCLK_FREQ                                                     80000000
/* Defines for SYSPLL_ERR_01 Workaround */
/* Represent 1.000 as 1000 */
#define FLOAT_TO_INT_SCALE                                               (1000U)
#define FCC_EXPECTED_RATIO                                                  2000
#define FCC_UPPER_BOUND                       (FCC_EXPECTED_RATIO * (1 + 0.003))
#define FCC_LOWER_BOUND                       (FCC_EXPECTED_RATIO * (1 - 0.003))

bool SYSCFG_DL_SYSCTL_SYSPLL_init(void);


/* Defines for MOTOR_PWM_LEFT */
#define MOTOR_PWM_LEFT_INST                                                TIMG7
#define MOTOR_PWM_LEFT_INST_IRQHandler                          TIMG7_IRQHandler
#define MOTOR_PWM_LEFT_INST_INT_IRQN                            (TIMG7_INT_IRQn)
#define MOTOR_PWM_LEFT_INST_CLK_FREQ                                    20000000
/* GPIO defines for channel 0 */
#define GPIO_MOTOR_PWM_LEFT_C0_PORT                                        GPIOB
#define GPIO_MOTOR_PWM_LEFT_C0_PIN                                DL_GPIO_PIN_15
#define GPIO_MOTOR_PWM_LEFT_C0_IOMUX                             (IOMUX_PINCM32)
#define GPIO_MOTOR_PWM_LEFT_C0_IOMUX_FUNC             IOMUX_PINCM32_PF_TIMG7_CCP0
#define GPIO_MOTOR_PWM_LEFT_C0_IDX                           DL_TIMER_CC_0_INDEX
/* GPIO defines for channel 1 */
#define GPIO_MOTOR_PWM_LEFT_C1_PORT                                        GPIOB
#define GPIO_MOTOR_PWM_LEFT_C1_PIN                                DL_GPIO_PIN_16
#define GPIO_MOTOR_PWM_LEFT_C1_IOMUX                             (IOMUX_PINCM33)
#define GPIO_MOTOR_PWM_LEFT_C1_IOMUX_FUNC             IOMUX_PINCM33_PF_TIMG7_CCP1
#define GPIO_MOTOR_PWM_LEFT_C1_IDX                           DL_TIMER_CC_1_INDEX

/* Defines for MOTOR_PWM_RIGHT */
#define MOTOR_PWM_RIGHT_INST                                               TIMA1
#define MOTOR_PWM_RIGHT_INST_IRQHandler                         TIMA1_IRQHandler
#define MOTOR_PWM_RIGHT_INST_INT_IRQN                           (TIMA1_INT_IRQn)
#define MOTOR_PWM_RIGHT_INST_CLK_FREQ                                   20000000
/* GPIO defines for channel 0 */
#define GPIO_MOTOR_PWM_RIGHT_C0_PORT                                       GPIOB
#define GPIO_MOTOR_PWM_RIGHT_C0_PIN                                DL_GPIO_PIN_2
#define GPIO_MOTOR_PWM_RIGHT_C0_IOMUX                            (IOMUX_PINCM15)
#define GPIO_MOTOR_PWM_RIGHT_C0_IOMUX_FUNC             IOMUX_PINCM15_PF_TIMA1_CCP0
#define GPIO_MOTOR_PWM_RIGHT_C0_IDX                          DL_TIMER_CC_0_INDEX
/* GPIO defines for channel 1 */
#define GPIO_MOTOR_PWM_RIGHT_C1_PORT                                       GPIOB
#define GPIO_MOTOR_PWM_RIGHT_C1_PIN                                DL_GPIO_PIN_3
#define GPIO_MOTOR_PWM_RIGHT_C1_IOMUX                            (IOMUX_PINCM16)
#define GPIO_MOTOR_PWM_RIGHT_C1_IOMUX_FUNC             IOMUX_PINCM16_PF_TIMA1_CCP1
#define GPIO_MOTOR_PWM_RIGHT_C1_IDX                          DL_TIMER_CC_1_INDEX




/* Defines for QEI_0 */
#define QEI_0_INST                                                         TIMG9
#define QEI_0_INST_IRQHandler                                   TIMG9_IRQHandler
#define QEI_0_INST_INT_IRQN                                     (TIMG9_INT_IRQn)
/* Pin configuration defines for QEI_0 PHA Pin */
#define GPIO_QEI_0_PHA_PORT                                                GPIOB
#define GPIO_QEI_0_PHA_PIN                                         DL_GPIO_PIN_7
#define GPIO_QEI_0_PHA_IOMUX                                     (IOMUX_PINCM24)
#define GPIO_QEI_0_PHA_IOMUX_FUNC                    IOMUX_PINCM24_PF_TIMG9_CCP0
/* Pin configuration defines for QEI_0 PHB Pin */
#define GPIO_QEI_0_PHB_PORT                                                GPIOB
#define GPIO_QEI_0_PHB_PIN                                         DL_GPIO_PIN_9
#define GPIO_QEI_0_PHB_IOMUX                                     (IOMUX_PINCM26)
#define GPIO_QEI_0_PHB_IOMUX_FUNC                    IOMUX_PINCM26_PF_TIMG9_CCP1

/* Defines for QEI_1 */
#define QEI_1_INST                                                         TIMG8
#define QEI_1_INST_IRQHandler                                   TIMG8_IRQHandler
#define QEI_1_INST_INT_IRQN                                     (TIMG8_INT_IRQn)
/* Pin configuration defines for QEI_1 PHA Pin */
#define GPIO_QEI_1_PHA_PORT                                                GPIOB
#define GPIO_QEI_1_PHA_PIN                                        DL_GPIO_PIN_10
#define GPIO_QEI_1_PHA_IOMUX                                     (IOMUX_PINCM27)
#define GPIO_QEI_1_PHA_IOMUX_FUNC                    IOMUX_PINCM27_PF_TIMG8_CCP0
/* Pin configuration defines for QEI_1 PHB Pin */
#define GPIO_QEI_1_PHB_PORT                                                GPIOB
#define GPIO_QEI_1_PHB_PIN                                        DL_GPIO_PIN_11
#define GPIO_QEI_1_PHB_IOMUX                                     (IOMUX_PINCM28)
#define GPIO_QEI_1_PHB_IOMUX_FUNC                    IOMUX_PINCM28_PF_TIMG8_CCP1



/* Defines for IMU */
#define IMU_INST                                                            I2C1
#define IMU_INST_IRQHandler                                      I2C1_IRQHandler
#define IMU_INST_INT_IRQN                                          I2C1_INT_IRQn
#define IMU_BUS_SPEED_HZ                                                  100000
#define GPIO_IMU_SDA_PORT                                                  GPIOA
#define GPIO_IMU_SDA_PIN                                          DL_GPIO_PIN_16
#define GPIO_IMU_IOMUX_SDA                                       (IOMUX_PINCM38)
#define GPIO_IMU_IOMUX_SDA_FUNC                        IOMUX_PINCM38_PF_I2C1_SDA
#define GPIO_IMU_SCL_PORT                                                  GPIOA
#define GPIO_IMU_SCL_PIN                                          DL_GPIO_PIN_17
#define GPIO_IMU_IOMUX_SCL                                       (IOMUX_PINCM39)
#define GPIO_IMU_IOMUX_SCL_FUNC                        IOMUX_PINCM39_PF_I2C1_SCL

/* Defines for OLED_I2C */
#define OLED_I2C_INST                                                       I2C0
#define OLED_I2C_INST_IRQHandler                                 I2C0_IRQHandler
#define OLED_I2C_INST_INT_IRQN                                     I2C0_INT_IRQn
#define OLED_I2C_BUS_SPEED_HZ                                             400000
#define GPIO_OLED_I2C_SDA_PORT                                             GPIOA
#define GPIO_OLED_I2C_SDA_PIN                                      DL_GPIO_PIN_0
#define GPIO_OLED_I2C_IOMUX_SDA                                   (IOMUX_PINCM1)
#define GPIO_OLED_I2C_IOMUX_SDA_FUNC                    IOMUX_PINCM1_PF_I2C0_SDA
#define GPIO_OLED_I2C_SCL_PORT                                             GPIOA
#define GPIO_OLED_I2C_SCL_PIN                                      DL_GPIO_PIN_1
#define GPIO_OLED_I2C_IOMUX_SCL                                   (IOMUX_PINCM2)
#define GPIO_OLED_I2C_IOMUX_SCL_FUNC                    IOMUX_PINCM2_PF_I2C0_SCL


/* Defines for UART_0 */
#define UART_0_INST                                                        UART0
#define UART_0_INST_FREQUENCY                                           40000000
#define UART_0_INST_IRQHandler                                  UART0_IRQHandler
#define UART_0_INST_INT_IRQN                                      UART0_INT_IRQn
#define GPIO_UART_0_RX_PORT                                                GPIOA
#define GPIO_UART_0_TX_PORT                                                GPIOA
#define GPIO_UART_0_RX_PIN                                        DL_GPIO_PIN_11
#define GPIO_UART_0_TX_PIN                                        DL_GPIO_PIN_10
#define GPIO_UART_0_IOMUX_RX                                     (IOMUX_PINCM22)
#define GPIO_UART_0_IOMUX_TX                                     (IOMUX_PINCM21)
#define GPIO_UART_0_IOMUX_RX_FUNC                      IOMUX_PINCM22_PF_UART0_RX
#define GPIO_UART_0_IOMUX_TX_FUNC                      IOMUX_PINCM21_PF_UART0_TX
#define UART_0_BAUD_RATE                                                (115200)
#define UART_0_IBRD_40_MHZ_115200_BAUD                                      (21)
#define UART_0_FBRD_40_MHZ_115200_BAUD                                      (45)
/* Defines for STEP_MOTOR_X */
#define STEP_MOTOR_X_INST                                                  UART1
#define STEP_MOTOR_X_INST_FREQUENCY                                     40000000
#define STEP_MOTOR_X_INST_IRQHandler                            UART1_IRQHandler
#define STEP_MOTOR_X_INST_INT_IRQN                                UART1_INT_IRQn
#define GPIO_STEP_MOTOR_X_RX_PORT                                          GPIOB
#define GPIO_STEP_MOTOR_X_TX_PORT                                          GPIOB
#define GPIO_STEP_MOTOR_X_RX_PIN                                   DL_GPIO_PIN_5
#define GPIO_STEP_MOTOR_X_TX_PIN                                   DL_GPIO_PIN_4
#define GPIO_STEP_MOTOR_X_IOMUX_RX                               (IOMUX_PINCM18)
#define GPIO_STEP_MOTOR_X_IOMUX_TX                               (IOMUX_PINCM17)
#define GPIO_STEP_MOTOR_X_IOMUX_RX_FUNC                IOMUX_PINCM18_PF_UART1_RX
#define GPIO_STEP_MOTOR_X_IOMUX_TX_FUNC                IOMUX_PINCM17_PF_UART1_TX
#define STEP_MOTOR_X_BAUD_RATE                                          (115200)
#define STEP_MOTOR_X_IBRD_40_MHZ_115200_BAUD                                (21)
#define STEP_MOTOR_X_FBRD_40_MHZ_115200_BAUD                                (45)
/* Defines for STEP_MOTOR_Y */
#define STEP_MOTOR_Y_INST                                                  UART3
#define STEP_MOTOR_Y_INST_FREQUENCY                                     80000000
#define STEP_MOTOR_Y_INST_IRQHandler                            UART3_IRQHandler
#define STEP_MOTOR_Y_INST_INT_IRQN                                UART3_INT_IRQn
#define GPIO_STEP_MOTOR_Y_RX_PORT                                          GPIOB
#define GPIO_STEP_MOTOR_Y_TX_PORT                                          GPIOB
#define GPIO_STEP_MOTOR_Y_RX_PIN                                  DL_GPIO_PIN_13
#define GPIO_STEP_MOTOR_Y_TX_PIN                                  DL_GPIO_PIN_12
#define GPIO_STEP_MOTOR_Y_IOMUX_RX                               (IOMUX_PINCM30)
#define GPIO_STEP_MOTOR_Y_IOMUX_TX                               (IOMUX_PINCM29)
#define GPIO_STEP_MOTOR_Y_IOMUX_RX_FUNC                IOMUX_PINCM30_PF_UART3_RX
#define GPIO_STEP_MOTOR_Y_IOMUX_TX_FUNC                IOMUX_PINCM29_PF_UART3_TX
#define STEP_MOTOR_Y_BAUD_RATE                                          (115200)
#define STEP_MOTOR_Y_IBRD_80_MHZ_115200_BAUD                                (43)
#define STEP_MOTOR_Y_FBRD_80_MHZ_115200_BAUD                                (26)





/* Defines for ADC12_0 */
#define ADC12_0_INST                                                        ADC0
#define ADC12_0_INST_IRQHandler                                  ADC0_IRQHandler
#define ADC12_0_INST_INT_IRQN                                    (ADC0_INT_IRQn)
#define ADC12_0_ADCMEM_0                                      DL_ADC12_MEM_IDX_0
#define ADC12_0_ADCMEM_0_REF                DL_ADC12_REFERENCE_VOLTAGE_VDDA_VSSA
#define GPIO_ADC12_0_C6_PORT                                               GPIOB
#define GPIO_ADC12_0_C6_PIN                                       DL_GPIO_PIN_20
#define GPIO_ADC12_0_IOMUX_C6                                    (IOMUX_PINCM48)
#define GPIO_ADC12_0_IOMUX_C6_FUNC                (IOMUX_PINCM48_PF_UNCONNECTED)



/* Defines for DMA_CH0 */
#define DMA_CH0_CHAN_ID                                                      (0)
#define UART_0_INST_DMA_TRIGGER                              (DMA_UART0_RX_TRIG)


/* Port definition for Pin Group LED_1 */
#define LED_1_PORT                                                       (GPIOB)

/* Defines for PIN_0: GPIOB.17 with pinCMx 43 on package pin 14 */
#define LED_1_PIN_0_PIN                                         (DL_GPIO_PIN_17)
#define LED_1_PIN_0_IOMUX                                        (IOMUX_PINCM43)
/* Port definition for Pin Group LED_2 */
#define LED_2_PORT                                                       (GPIOA)

/* Defines for PIN_2: GPIOA.23 with pinCMx 53 on package pin 24 */
#define LED_2_PIN_2_PIN                                         (DL_GPIO_PIN_23)
#define LED_2_PIN_2_IOMUX                                        (IOMUX_PINCM53)
/* Port definition for Pin Group LED_3 */
#define LED_3_PORT                                                       (GPIOB)

/* Defines for PIN_3: GPIOB.14 with pinCMx 31 on package pin 2 */
#define LED_3_PIN_3_PIN                                         (DL_GPIO_PIN_14)
#define LED_3_PIN_3_IOMUX                                        (IOMUX_PINCM31)
/* Port definition for Pin Group LED_4 */
#define LED_4_PORT                                                       (GPIOA)

/* Defines for PIN_4: GPIOA.7 with pinCMx 14 on package pin 49 */
#define LED_4_PIN_4_PIN                                          (DL_GPIO_PIN_7)
#define LED_4_PIN_4_IOMUX                                        (IOMUX_PINCM14)
/* Port definition for Pin Group KEY_2 */
#define KEY_2_PORT                                                       (GPIOB)

/* Defines for PIN_1: GPIOB.24 with pinCMx 52 on package pin 23 */
#define KEY_2_PIN_1_PIN                                         (DL_GPIO_PIN_24)
#define KEY_2_PIN_1_IOMUX                                        (IOMUX_PINCM52)
/* Port definition for Pin Group KEY_3 */
#define KEY_3_PORT                                                       (GPIOA)

/* Defines for PIN_5: GPIOA.27 with pinCMx 60 on package pin 31 */
#define KEY_3_PIN_5_PIN                                         (DL_GPIO_PIN_27)
#define KEY_3_PIN_5_IOMUX                                        (IOMUX_PINCM60)
/* Port definition for Pin Group KEY_4 */
#define KEY_4_PORT                                                       (GPIOA)

/* Defines for PIN_6: GPIOA.26 with pinCMx 59 on package pin 30 */
#define KEY_4_PIN_6_PIN                                         (DL_GPIO_PIN_26)
#define KEY_4_PIN_6_IOMUX                                        (IOMUX_PINCM59)
/* Port definition for Pin Group GRAY_AD0 */
#define GRAY_AD0_PORT                                                    (GPIOB)

/* Defines for PIN_7: GPIOB.6 with pinCMx 23 on package pin 58 */
#define GRAY_AD0_PIN_7_PIN                                       (DL_GPIO_PIN_6)
#define GRAY_AD0_PIN_7_IOMUX                                     (IOMUX_PINCM23)
/* Port definition for Pin Group GRAY_AD1 */
#define GRAY_AD1_PORT                                                    (GPIOA)

/* Defines for PIN_8: GPIOA.9 with pinCMx 20 on package pin 55 */
#define GRAY_AD1_PIN_8_PIN                                       (DL_GPIO_PIN_9)
#define GRAY_AD1_PIN_8_IOMUX                                     (IOMUX_PINCM20)
/* Port definition for Pin Group GRAY_AD2 */
#define GRAY_AD2_PORT                                                    (GPIOB)

/* Defines for PIN_9: GPIOB.21 with pinCMx 49 on package pin 20 */
#define GRAY_AD2_PIN_9_PIN                                      (DL_GPIO_PIN_21)
#define GRAY_AD2_PIN_9_IOMUX                                     (IOMUX_PINCM49)
/* Port definition for Pin Group GPIO_8 */
#define GPIO_8_PORT                                                      (GPIOB)

/* Defines for PIN_10: GPIOB.8 with pinCMx 25 on package pin 60 */
#define GPIO_8_PIN_10_PIN                                        (DL_GPIO_PIN_8)
#define GPIO_8_PIN_10_IOMUX                                      (IOMUX_PINCM25)
/* Port definition for Pin Group BNO_RST */
#define BNO_RST_PORT                                                     (GPIOA)

/* Defines for PIN_RST: GPIOA.2 with pinCMx 7 on package pin 42 */
#define BNO_RST_PIN_RST_PIN                                      (DL_GPIO_PIN_2)
#define BNO_RST_PIN_RST_IOMUX                                     (IOMUX_PINCM7)
/* Port definition for Pin Group BNO_INT */
#define BNO_INT_PORT                                                     (GPIOA)

/* Defines for PIN_INT: GPIOA.21 with pinCMx 46 on package pin 17 */
#define BNO_INT_PIN_INT_PIN                                     (DL_GPIO_PIN_21)
#define BNO_INT_PIN_INT_IOMUX                                    (IOMUX_PINCM46)






/* clang-format on */

void SYSCFG_DL_init(void);
void SYSCFG_DL_initPower(void);
void SYSCFG_DL_GPIO_init(void);
void SYSCFG_DL_SYSCTL_init(void);
void SYSCFG_DL_SYSCTL_CLK_init(void);

bool SYSCFG_DL_SYSCTL_SYSPLL_init(void);
void SYSCFG_DL_MOTOR_PWM_LEFT_init(void);
void SYSCFG_DL_MOTOR_PWM_RIGHT_init(void);
void SYSCFG_DL_QEI_0_init(void);
void SYSCFG_DL_QEI_1_init(void);
void SYSCFG_DL_IMU_init(void);
void SYSCFG_DL_OLED_I2C_init(void);
void SYSCFG_DL_UART_0_init(void);
void SYSCFG_DL_STEP_MOTOR_X_init(void);
void SYSCFG_DL_STEP_MOTOR_Y_init(void);
void SYSCFG_DL_ADC12_0_init(void);
void SYSCFG_DL_DMA_init(void);

void SYSCFG_DL_SYSTICK_init(void);


bool SYSCFG_DL_saveConfiguration(void);
bool SYSCFG_DL_restoreConfiguration(void);

#ifdef __cplusplus
}
#endif

#endif /* ti_msp_dl_config_h */
