/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    i2c.c
  * @brief   This file provides code for the configuration
  *          of the I2C instances.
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
/* Includes ------------------------------------------------------------------*/
#include "i2c.h"

/* USER CODE BEGIN 0 */
#include "MyDefine.h"
/* USER CODE END 0 */

I2C_HandleTypeDef hi2c1;
I2C_HandleTypeDef hi2c2;

/* I2C1 init function */
void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  /* ★★必须 100kHz —— 曾提到 400kHz，导致 BNO085 "hardware reset FAIL"
   * ------------------------------------------------------------------
   * 当初提速的动机是"BNO 每 10ms 被轮询，@100k 读一包(23字节)约 2.5ms，吃掉 5ms
   * 控制节拍的一半"。**这个动机现在已经不存在**：控制律已搬进 TIM2 硬件中断
   * （ctrl_tick.c），BNO_Task 在主循环里读多久都推不动控制环。
   *
   * 而 400kHz 在本板的物理条件下**根本不达标**：
   *   · I2C1 上挂 3 个器件（ICM-20608 + AHT20 + 外接 BNO085），上拉 R60/R61 = 4.7k
   *   · BNO085 还要经 2×40 排针 + 控制板 GYROSCOPE 槽位，走线不短
   *   · I2C 规范的上升时间上限：标准模式(100k) t_r ≤ 1000ns；快速模式(400k) t_r ≤ 300ns
   *   · t_r ≈ 0.85 × R × C_bus。要在 4.7k 上拉下满足 300ns，总线电容只能 ≤ ~75pF ——
   *     而 3 个器件本身各约 10pF，再加走线/排针/飞线，轻易就超了
   *   → SCL/SDA 上升沿来不及拉到高电平，从机采样错位，通信随机失败。
   *
   * 实测依据：用户已跑通的同板工程 24_h_ok_bno08x 用的就是 **100kHz**，
   * 地址(0x4B)、RST(PD4)、复位时序都与本工程一致，唯一差别就是这个速率。
   * ⚠ 真要跑 400kHz，得把 I2C1 上拉从 4.7k 换成 ~1.5k（硬件改动）。
   */
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}
/* I2C2 init function */
void MX_I2C2_Init(void)
{

  /* USER CODE BEGIN I2C2_Init 0 */

  /* USER CODE END I2C2_Init 0 */

  /* USER CODE BEGIN I2C2_Init 1 */

  /* USER CODE END I2C2_Init 1 */
  hi2c2.Instance = I2C2;
  /* 400kHz：OLED 刷两行 8x16 要写 ~512 字节，@100kHz 约需 50ms，@400kHz 降到 ~13ms。
   * 这里可以跑 400k 而 I2C1 不行 —— 差别在负载：I2C2 上只有 OLED 一个器件、走线短，
   * 总线电容小，4.7k 上拉的上升时间能满足快速模式；I2C1 挂 3 个器件还要过排针飞线（详见上）。
   * 参考工程 24_h_ok_bno08x 的 I2C2 同为 400k，已实测可用。
   * ⚠ 原注释说"再配合运行态跳过刷新才安全"——那个规避措施已删除：控制律进 TIM2
   *   中断后，主循环刷屏 13ms 顶不飞它，跑车时也能正常显示。*/
  hi2c2.Init.ClockSpeed = 400000;
  hi2c2.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c2.Init.OwnAddress1 = 0;
  hi2c2.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c2.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c2.Init.OwnAddress2 = 0;
  hi2c2.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c2.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C2_Init 2 */

  /* USER CODE END I2C2_Init 2 */

}

void HAL_I2C_MspInit(I2C_HandleTypeDef* i2cHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(i2cHandle->Instance==I2C1)
  {
  /* USER CODE BEGIN I2C1_MspInit 0 */

  /* USER CODE END I2C1_MspInit 0 */

    __HAL_RCC_GPIOB_CLK_ENABLE();
    /**I2C1 GPIO Configuration
    PB6     ------> I2C1_SCL
    PB7     ------> I2C1_SDA
    */
    GPIO_InitStruct.Pin = GPIO_PIN_6|GPIO_PIN_7;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF4_I2C1;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    /* I2C1 clock enable */
    __HAL_RCC_I2C1_CLK_ENABLE();
  /* USER CODE BEGIN I2C1_MspInit 1 */

  /* USER CODE END I2C1_MspInit 1 */
  }
  else if(i2cHandle->Instance==I2C2)
  {
  /* USER CODE BEGIN I2C2_MspInit 0 */

  /* USER CODE END I2C2_MspInit 0 */

    __HAL_RCC_GPIOB_CLK_ENABLE();
    /**I2C2 GPIO Configuration
    PB10     ------> I2C2_SCL
    PB11     ------> I2C2_SDA
    */
    GPIO_InitStruct.Pin = GPIO_PIN_10|GPIO_PIN_11;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF4_I2C2;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    /* I2C2 clock enable */
    __HAL_RCC_I2C2_CLK_ENABLE();
  /* USER CODE BEGIN I2C2_MspInit 1 */

  /* USER CODE END I2C2_MspInit 1 */
  }
}

void HAL_I2C_MspDeInit(I2C_HandleTypeDef* i2cHandle)
{

  if(i2cHandle->Instance==I2C1)
  {
  /* USER CODE BEGIN I2C1_MspDeInit 0 */

  /* USER CODE END I2C1_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_I2C1_CLK_DISABLE();

    /**I2C1 GPIO Configuration
    PB6     ------> I2C1_SCL
    PB7     ------> I2C1_SDA
    */
    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_6);

    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_7);

  /* USER CODE BEGIN I2C1_MspDeInit 1 */

  /* USER CODE END I2C1_MspDeInit 1 */
  }
  else if(i2cHandle->Instance==I2C2)
  {
  /* USER CODE BEGIN I2C2_MspDeInit 0 */

  /* USER CODE END I2C2_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_I2C2_CLK_DISABLE();

    /**I2C2 GPIO Configuration
    PB10     ------> I2C2_SCL
    PB11     ------> I2C2_SDA
    */
    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_10);

    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_11);

  /* USER CODE BEGIN I2C2_MspDeInit 1 */

  /* USER CODE END I2C2_MspDeInit 1 */
  }
}

/* USER CODE BEGIN 1 */

/* ===================== I2C2 总线死锁恢复 =====================
 * 原理与必要性见 i2c.h 里 I2C2_BusRecover() 的注释。
 * 这是"接上鱼眼后 OLED 卡死"的根治手段，必须在任何 I2C2 通信之前调用。
 */
#define I2C2_REC_SCL_PIN   GPIO_PIN_10      /* PB10 = I2C2_SCL = AF_SCL(槽位 pin9)  */
#define I2C2_REC_SDA_PIN   GPIO_PIN_11      /* PB11 = I2C2_SDA = AF_SDA(槽位 pin10) */
#define I2C2_REC_PORT      GPIOB

/* 半周期延时：@168MHz 约 20µs → 等效 ~25kHz。
 * 故意放慢：恢复阶段不追速度，慢时钟对"反应迟钝的从机"更容易解救。*/
static void i2c2_rec_delay(void)
{
    for (volatile uint32_t i = 0; i < 900U; i++) { __NOP(); }
}

uint8_t I2C2_BusRecover(void)
{
    GPIO_InitTypeDef gi = {0};
    uint8_t free_ok;

    __HAL_RCC_GPIOB_CLK_ENABLE();

    /* 1. 收回引脚：关掉 I2C2 外设，把 SCL/SDA 变成开漏 GPIO（带上拉） */
    HAL_I2C_DeInit(&hi2c2);

    gi.Pin   = I2C2_REC_SCL_PIN | I2C2_REC_SDA_PIN;
    gi.Mode  = GPIO_MODE_OUTPUT_OD;
    gi.Pull  = GPIO_PULLUP;
    gi.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(I2C2_REC_PORT, &gi);

    HAL_GPIO_WritePin(I2C2_REC_PORT, I2C2_REC_SCL_PIN | I2C2_REC_SDA_PIN, GPIO_PIN_SET);
    i2c2_rec_delay();

    /* 2. 若 SDA 被从机拉低，打最多 9 个时钟让它把剩余位移完并释放 SDA */
    for (uint8_t i = 0; i < 9U; i++) {
        if (HAL_GPIO_ReadPin(I2C2_REC_PORT, I2C2_REC_SDA_PIN) == GPIO_PIN_SET) {
            break;                                   /* SDA 已释放，不用再打 */
        }
        HAL_GPIO_WritePin(I2C2_REC_PORT, I2C2_REC_SCL_PIN, GPIO_PIN_RESET);
        i2c2_rec_delay();
        HAL_GPIO_WritePin(I2C2_REC_PORT, I2C2_REC_SCL_PIN, GPIO_PIN_SET);
        i2c2_rec_delay();
    }

    /* 3. 补一个 STOP（SCL 高电平期间 SDA 由低变高），让从机状态机复位到空闲 */
    HAL_GPIO_WritePin(I2C2_REC_PORT, I2C2_REC_SDA_PIN, GPIO_PIN_RESET);
    i2c2_rec_delay();
    HAL_GPIO_WritePin(I2C2_REC_PORT, I2C2_REC_SCL_PIN, GPIO_PIN_SET);
    i2c2_rec_delay();
    HAL_GPIO_WritePin(I2C2_REC_PORT, I2C2_REC_SDA_PIN, GPIO_PIN_SET);
    i2c2_rec_delay();

    free_ok = (HAL_GPIO_ReadPin(I2C2_REC_PORT, I2C2_REC_SDA_PIN) == GPIO_PIN_SET) ? 1U : 0U;

    /* 4. 重建 I2C2 外设（MspInit 会把引脚重新配回 AF_OD） */
    MX_I2C2_Init();

    return free_ok;
}

uint8_t iic_init(void)
{
    __HAL_RCC_I2C1_CLK_ENABLE();
    
    hi2c1.Instance = I2C1;
    hi2c1.Init.ClockSpeed = 100000;
    hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
    hi2c1.Init.OwnAddress1 = 0;
    hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c1.Init.OwnAddress2 = 0;
    hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
    
    if (HAL_I2C_Init(&hi2c1) != HAL_OK)
    {
        return 1;
    }
    
    return 0;
}
/**
 * @brief  iic bus deinit
 * @return status code
 *         - 0 success
 * @note   none
 */
uint8_t iic_deinit(void)
{
    HAL_I2C_DeInit(&hi2c1);
    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_6|GPIO_PIN_7);
    
    return 0;
}

/**
 * @brief     iic bus write command
 * @param[in] addr is the iic device write address
 * @param[in] *buf points to a data buffer
 * @param[in] len is the length of the data buffer
 * @return    status code
 *            - 0 success
 *            - 1 write failed
 * @note      addr = device_address_7bits << 1
 */
uint8_t iic_write_cmd(uint8_t addr, uint8_t *buf, uint16_t len)
{
    if (HAL_I2C_Master_Transmit(&hi2c1, addr, buf, len, 1000) != HAL_OK)
    {
        return 1;
    }
    
    return 0;
}

/**
 * @brief     iic bus write
 * @param[in] addr is the iic device write address
 * @param[in] reg is the iic register address
 * @param[in] *buf points to a data buffer
 * @param[in] len is the length of the data buffer
 * @return    status code
 *            - 0 success
 *            - 1 write failed
 * @note      addr = device_address_7bits << 1
 */
uint8_t iic_write(uint8_t addr, uint8_t reg, uint8_t *buf, uint16_t len)
{
    if (HAL_I2C_Mem_Write(&hi2c1, addr << 1, reg, I2C_MEMADD_SIZE_8BIT, buf, len, 1000) != HAL_OK)
    {
        return 1;
    }
    
    return 0;
}

/**
 * @brief     iic bus write with 16 bits register address
 * @param[in] addr is the iic device write address
 * @param[in] reg is the iic register address
 * @param[in] *buf points to a data buffer
 * @param[in] len is the length of the data buffer
 * @return    status code
 *            - 0 success
 *            - 1 write failed
 * @note      addr = device_address_7bits << 1
 */
uint8_t iic_write_address16(uint8_t addr, uint16_t reg, uint8_t *buf, uint16_t len)
{
    if (HAL_I2C_Mem_Write(&hi2c1, addr << 1, reg, I2C_MEMADD_SIZE_16BIT, buf, len, 1000) != HAL_OK)
    {
        return 1;
    }
    
    return 0;
}

/**
 * @brief      iic bus read command
 * @param[in]  addr is the iic device write address
 * @param[out] *buf points to a data buffer
 * @param[in]  len is the length of the data buffer
 * @return     status code
 *             - 0 success
 *             - 1 read failed
 * @note       addr = device_address_7bits << 1
 */
uint8_t iic_read_cmd(uint8_t addr, uint8_t *buf, uint16_t len)
{
    if (HAL_I2C_Master_Receive(&hi2c1, addr, buf, len, 1000) != HAL_OK)
    {
        return 1;
    }
    
    return 0;
}

/**
 * @brief      iic bus read
 * @param[in]  addr is the iic device write address
 * @param[in]  reg is the iic register address
 * @param[out] *buf points to a data buffer
 * @param[in]  len is the length of the data buffer
 * @return     status code
 *             - 0 success
 *             - 1 read failed
 * @note       addr = device_address_7bits << 1
 */
uint8_t iic_read(uint8_t addr, uint8_t reg, uint8_t *buf, uint16_t len)
{
    if (HAL_I2C_Mem_Read(&hi2c1, addr << 1, reg, I2C_MEMADD_SIZE_8BIT, buf, len, 1000) != HAL_OK)
    {
        return 1;
    }
    
    return 0;
}

/**
 * @brief      iic bus read with 16 bits register address
 * @param[in]  addr is the iic device write address
 * @param[in]  reg is the iic register address
 * @param[out] *buf points to a data buffer
 * @param[in]  len is the length of the data buffer
 * @return     status code
 *             - 0 success
 *             - 1 read failed
 * @note       addr = device_address_7bits << 1
 */
uint8_t iic_read_address16(uint8_t addr, uint16_t reg, uint8_t *buf, uint16_t len)
{
    if (HAL_I2C_Mem_Read(&hi2c1, addr << 1, reg, I2C_MEMADD_SIZE_16BIT, buf, len, 1000) != HAL_OK)
    {
        return 1;
    }
    
    return 0;
} 
/* USER CODE END 1 */
