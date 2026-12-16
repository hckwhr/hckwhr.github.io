#include "gray_app.h"


/* 8 路传感器原始 ADC 采样值（12 bit，范围 0~4095） */
unsigned short Anolog[8] = {0};

/* 白色标定值：传感器置于白色表面时的 ADC 参考值（预置默认值，初始化时会被实测覆盖） */
unsigned short white[8] = {1700, 1700, 1700, 1700, 1700, 1700, 1700, 1700};

/* 黑色标定值：传感器置于黑色表面时的 ADC 参考值 */
unsigned short black[8] = {400, 400, 400, 400, 400, 400, 400, 400};

/* 归一化中间缓冲（当前未在应用层使用，由驱动层内部维护） */
//unsigned short Normal[8];

/* 传感器驱动句柄，存放校准系数、数字状态等全部运行时数据 */
No_MCU_Sensor sensor;

/* 8 路数字状态位图：bit i=1 表示第 i 路检测到黑线（已对驱动输出取反） */
uint8_t TrackN = 0;


/**
 * @brief 灰度传感器初始化
 *
 * 调用时机：系统上电后、进入主循环之前。
 * 执行步骤：
 *   1. 硬件/数据结构清零（Init_Frist）
 *   2. 执行一次完整采集，获取当前环境模拟量（Task + Get_Anolog_Value）
 *      — 此步确保 white[]/black[] 与当前光照环境匹配
 *   3. 将 white[]/black[] 写入驱动，计算归一化系数和判决门限（Init）
 *
 * @note 初始化期间传感器需放置在实际工作地面上（或至少已完成离线标定），
 *       否则默认预置值 1400/600 可能造成判决失准。
 */
void gray_init(void)
{
    No_MCU_Ganv_Sensor_Init_Frist(&sensor);           /* 清零驱动句柄所有字段     */
    No_Mcu_Ganv_Sensor_Task_Without_tick(&sensor);    /* 采集一帧，预热 ADC 通路   */
    Get_Anolog_Value(&sensor, Anolog);                /* 读取实测模拟量到 Anolog[] */
    No_MCU_Ganv_Sensor_Init(&sensor, white, black);   /* 计算门限系数，完成校准    */
	  //gray_calibrate();
}

/**
   * @brief 现场标定：先采白场再采黑场，自动写入 white[]/black[]
   *        调用前确保传感器已贴近目标表面，每次采集约 100ms
   */
void gray_calibrate(void)
  {
      /* --- 第一步：采白场 --- */
      // 提示用户把传感器放到白色地面
      my_printf(UART_0_INST, "white 3s...\r\n");
      DL_Delay(3000);

      // 多帧平均，提升稳定性
      uint32_t sum[8] = {0};
      for (uint8_t n = 0; n < 10; n++) {
          No_Mcu_Ganv_Sensor_Task_Without_tick(&sensor);
          Get_Anolog_Value(&sensor, Anolog);
          for (uint8_t i = 0; i < 8; i++)
              sum[i] += Anolog[i];
          DL_Delay(10);
      }
      for (uint8_t i = 0; i < 8; i++)
          white[i] = sum[i] / 10;

      my_printf(UART_0_INST, "white: %d-%d-%d-%d-%d-%d-%d-%d\r\n",
                white[0],white[1],white[2],white[3],
                white[4],white[5],white[6],white[7]);

      /* --- 第二步：采黑场 --- */
      my_printf(UART_0_INST, "black 3s...\r\n");
      DL_Delay(3000);

      memset(sum, 0, sizeof(sum));
      for (uint8_t n = 0; n < 10; n++) {
          No_Mcu_Ganv_Sensor_Task_Without_tick(&sensor);
          Get_Anolog_Value(&sensor, Anolog);
          for (uint8_t i = 0; i < 8; i++)
              sum[i] += Anolog[i];
          DL_Delay(10);
      }
      for (uint8_t i = 0; i < 8; i++)
          black[i] = sum[i] / 10;

      my_printf(UART_0_INST, "black: %d-%d-%d-%d-%d-%d-%d-%d\r\n",
                black[0],black[1],black[2],black[3],
                black[4],black[5],black[6],black[7]);

      /* --- 第三步：用新值重新初始化 --- */
      No_MCU_Ganv_Sensor_Init(&sensor, white, black);
      my_printf(UART_0_INST, "ok . . .\r\n");
  }

	
	
/* ------------------------------------------------------------------ */
/* 权重表：用于加权平均法计算横向偏差                                    */
/* 负值 → 黑线偏左，正值 → 黑线偏右                                     */
/* ch0(-4) … ch3(-1) | ch4(+1) … ch7(+4)                              */
/* ------------------------------------------------------------------ */
float gray_weight[8] = {-4.0f, -3.0f, -2.0f, -1.0f, 1.0f, 2.0f, 3.0f, 4.0f};

/* 巡线横向偏差（供外部 PID 控制器读取），范围约 [-4, +4] */
float g_line_position_error =0.0f;
	
/**
 * @brief 基于数字状态位图计算巡线横向偏差
 *
 * 算法：加权平均法
 *   - 遍历 TrackN 的 8 个 bit，统计所有置 1（检测到黑线）的通道
 *   - 将对应通道的权重值累加，除以检测到黑线的通道数得到平均偏差
 *   - 结果为 0 表示对中，负值偏左，正值偏右
 *
 * @return float 横向偏差，范围 [-4.0, +4.0]；未检测到黑线时返回 0.0
 */
float BlackLine_SetTurn(void)
{
    float Err = 0.0f;
    float weight_sum = 0.0f;
    uint8_t blackline_count = 0;

    for (uint8_t i = 0; i < 8; i++)
    {
        /* 逐位检查：bit i 为 1 说明第 i 路传感器压在黑线上 */
        if ((TrackN >> i & 0x01) == 1)
        {
            weight_sum += gray_weight[i];   /* 累加该通道权重 */
            blackline_count++;
        }
    }

    if (blackline_count > 0)
        Err = weight_sum / blackline_count; /* 加权平均得到偏差 */

    return Err;
}
	
	
/**
 * @brief 灰度传感器周期任务（调度器 50ms 调用一次）
 */
void Gray_Task(void)
{
    No_Mcu_Ganv_Sensor_Task_Without_tick(&sensor);
    Get_Anolog_Value(&sensor, Anolog);
    TrackN = ~Get_Digtal_For_User(&sensor);
		
//    my_printf(UART_0_INST, "Digtal %d-%d-%d-%d-%d-%d-%d-%d\r\n",
//              (TrackN >> 0) & 0x01, (TrackN >> 1) & 0x01,
//              (TrackN >> 2) & 0x01, (TrackN >> 3) & 0x01,
//              (TrackN >> 4) & 0x01, (TrackN >> 5) & 0x01,
//              (TrackN >> 6) & 0x01, (TrackN >> 7) & 0x01);

   g_line_position_error = BlackLine_SetTurn();

//  my_printf(UART_0_INST, "Anolog %d-%d-%d-%d-%d-%d-%d-%d\r\n",
//            Anolog[0],Anolog[1],Anolog[2],Anolog[3],Anolog[4],Anolog[5],Anolog[6],Anolog[7]);
//    my_printf(UART_0_INST, "error: %f\r\n", g_line_position_error);
}



