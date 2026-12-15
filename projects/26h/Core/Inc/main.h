/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define KEY3_Pin GPIO_PIN_2
#define KEY3_GPIO_Port GPIOE
#define KEY4_Pin GPIO_PIN_3
#define KEY4_GPIO_Port GPIOE
#define LED4_Pin GPIO_PIN_8
#define LED4_GPIO_Port GPIOC
#define LED3_Pin GPIO_PIN_9
#define LED3_GPIO_Port GPIOC
#define LED1_Pin GPIO_PIN_11
#define LED1_GPIO_Port GPIOA
#define LED2_Pin GPIO_PIN_12
#define LED2_GPIO_Port GPIOA
#define KEY1_Pin GPIO_PIN_0
#define KEY1_GPIO_Port GPIOE
#define KEY2_Pin GPIO_PIN_1
#define KEY2_GPIO_Port GPIOE

/* USER CODE BEGIN Private defines */

/* ===================== 移植新增引脚（据控制板原理图 V3 逐行核对） =====================
 *
 * 【鱼眼循迹 Path Fish】插「8 路灰度 / AF 口」，走软件 I2C（PC4/PC5 无硬件 I2C 复用）
 *   AF_CLK / AF_AD1（槽位 pin7）= PC4 → SCL
 *   AF_DAT / AF_AD0（槽位 pin8）= PC5 → SDA
 *   ⚠ 这两脚**无板载上拉**（4.7k 上拉 R58~R61 只给 I2C1/I2C2）→ 驱动用内部上拉；
 *     若通信不稳，各外加 4.7kΩ 到 3V3。
 */
#define FE_SCL_Pin              GPIO_PIN_4
#define FE_SCL_GPIO_Port        GPIOC
#define FE_SDA_Pin              GPIO_PIN_5
#define FE_SDA_GPIO_Port        GPIOC

/* 【BNO085 九轴】插「GYROSCOPE 槽 U29」，I2C1(PB6/PB7) + 复位/中断
 *   G_RST = PD4（低有效复位，平时保持高）
 *   G_INT = PD3（数据就绪，低有效；本工程用轮询，EXTI 可选）
 */
#define BNO_RST_Pin             GPIO_PIN_4
#define BNO_RST_GPIO_Port       GPIOD
#define BNO_INT_Pin             GPIO_PIN_3
#define BNO_INT_GPIO_Port       GPIOD

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
