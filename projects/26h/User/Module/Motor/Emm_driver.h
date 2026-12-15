#ifndef __EMM_DRIVER_H__
#define __EMM_DRIVER_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h" // 假设包含了 HAL 库的 usart.h 等必要的头文件
#include "stdbool.h"
#include "string.h" // For memset

/* Exported constants --------------------------------------------------------*/
#define EMM_UART_TIMEOUT  1000  /* UART传输超时时间 (ms) */
#define EMM_MAX_RESPONSE_SIZE 32 /* 最大响应包长度，根据协议中最大可能的数据包定义，例如Origin_Modify_Params响应最大20字节 */
#define EMM_FIXED_END_BYTE 0x6B /* 协议中固定在命令或响应末尾的校验字节，非动态和 */

/* SysParams_t 与原 Emm_V5.h 保持一致 */
typedef enum {
    S_VER   = 0,            /* 获取固件版本和对应硬件版本 */
    S_RL    = 1,            /* 获取电流 */
    S_PID   = 2,            /* 获取PID */
    S_VBUS  = 3,            /* 获取母线电压 */
    S_CPHA  = 5,            /* 获取电流相位 */
    S_ENCL  = 7,            /* 获取编码器校准偏差值 */
    S_TPOS  = 8,            /* 获取目标位置角度 */
    S_VEL   = 9,            /* 获取实时转速 */
    S_CPOS  = 10,           /* 获取实时位置角度 */
    S_PERR  = 11,           /* 获取位置误差角度 */
    S_FLAG  = 13,           /* 获取使能/堵转/过温状态标志位 */
    S_Conf  = 14,           /* 获取配置信息 */
    S_State = 15,           /* 获取系统状态 */
    S_ORG   = 16,           /* 获取归原成功/失败状态标志位 */
} SysParams_t;

/**
 * @brief Emm_Motor驱动状态枚举
 *        用于内部数据包接收状态机
 */
typedef enum {
    EMM_STATE_IDLE = 0,        // 空闲状态，等待包头
    EMM_STATE_RECEIVING,       // 接收数据中
    EMM_STATE_DATA_READY,      // 数据包接收完整且校验通过
    EMM_STATE_ERROR            // 接收错误（如校验和错误）
} Emm_State_t;

/**
 * @brief Emm_Motor硬件配置结构体
 */
typedef struct {
    UART_HandleTypeDef* huart;    // 串口句柄
    uint32_t timeout_ms;          // 串口传输超时时间
} Emm_HW_t;

/**
 * @brief Emm_Motor传感器数据结构体
 *        存储解析后的电机状态和数据，用户可以通过getter函数访问
 */
typedef struct {
    uint8_t  addr;                  /* 电机地址 */
    // 版本信息
    char     version[16];           /* 固件版本 */
    // 电机状态
    uint8_t  status;                /* 通用状态，如使能/堵转/过温标志 */
    uint8_t  error;                 /* 错误代码 */
    uint8_t  ctrl_mode;             /* 控制模式 */
    uint8_t  protection;            /* 保护状态 */
    uint8_t  closed_loop_state;     /* 闭环状态 */
    uint8_t  encoder_state;         /* 编码器校准状态 */
    uint8_t  sync_state;            /* 同步状态 */
    uint8_t  origin_state;          /* 归原状态 */
    // 实时数据
    uint16_t voltage;               /* 母线电压(V) */
    uint16_t current;               /* 电流(mA) */
    int32_t  encoder;               /* 编码器值 */
    uint8_t  dir;                   /* 方向 (0: CW, 1: CCW) */
    int16_t  speed;                 /* 实时速度(RPM) */
    int32_t  position;              /* 实时位置() */
    int32_t  target_pos;            /* 目标位置 */
    uint16_t target_speed;          /* 目标速度 */
    uint8_t  acceleration;          /* 加速度 */
    uint8_t  subdivision;           /* 细分 */
    uint16_t pwm_duty;              /* PWM占空比 */
    // 其他辅助信息
    uint32_t timestamp;             /* 数据更新时间戳 */
    uint8_t  data_valid;            /* 数据有效标志 */
} Emm_Data_t;

/**
 * @brief Emm_Motor驱动实体结构体
 *        代表一个具体的Emm电机实例
 */
typedef struct {
    Emm_HW_t hw;                    // 硬件配置
    uint8_t  address;               // 电机在总线上的地址
    uint8_t  enable;                // 电机实例使能标志 (1:使能, 0:失能)
    Emm_Data_t data;                // 传感器数据 (最新解析的电机状态)
    Emm_State_t state;              // 当前内部接收状态
    uint8_t rx_buffer[EMM_MAX_RESPONSE_SIZE]; // 接收缓冲区，用于 ProcessBuffer
    uint8_t rx_index;               // 接收索引
    // 内部状态，用于处理需要特定响应的命令
    SysParams_t last_read_param_req; // 记录上次请求读取的系统参数类型
} Emm_Motor_t;


/* Emm_V5_Parse_Response 函数所需的数据结构，这里保持一致，但其使用将封装到 .c 中 */
// 原始 Emm_V5.h 中的 Emm_V5_Response_t
typedef struct {
  uint8_t  addr;                  /* 地址 */
  uint8_t  func;                  /* 功能码 */
  uint8_t  dir;                   /*? 0为CW, 1为CCW */
  int16_t  speed;                 /* 实时速度(RPM) */
  int32_t  position;              /* 实时位置(脉冲或角度) */
  uint8_t  status;                /* 通用状态 */
  uint8_t  error;                 /* 错误码 */
  int32_t  encoder;               /* 编码器值 */
  int16_t  temperature;           /* 温度 */
  uint16_t voltage;               /* 母线电压(V) */
  uint16_t current;               /* 电流(mA) */
  int32_t  target_pos;            /* 目标位置 */
  uint16_t target_speed;          /* 目标速度 */
  uint8_t  acceleration;          /* 加速度 */
  uint8_t  subdivision;           /* 细分 */
  uint8_t  ctrl_mode;             /* 控制模式 */
  uint8_t  protection;            /* 保护 */
  uint16_t pwm_duty;              /* PWM占空比 */
  uint8_t  closed_loop_state;     /* 闭环状态 */
  uint8_t  encoder_state;         /* 编码器校准状态 */
  uint8_t  sync_state;            /* 同步状态 */
  uint8_t  origin_state;          /* 归原状态 */
  char     version[16];           /* 固件版本 */
  uint8_t  raw_data[32];          /* 原始数据 */
  uint8_t  data_len;              /* 数据长度 */
  uint8_t s_vel_is;
  uint8_t  valid;                 /* 有效标志 */
} Emm_V5_Response_t;


/* Exported functions prototypes ---------------------------------------------*/

/**
 * @brief 创建并初始化一个Emm电机实例
 * @param emm: Emm电机实例指针
 * @param huart: 绑定的UART句柄
 * @param addr: 电机在总线上的地址 (1-255)
 * @param timeout_ms: 串口传输超时时间
 * @retval 0: 成功, -1: 参数错误
 */
int8_t Emm_Create(Emm_Motor_t* emm, UART_HandleTypeDef* huart, uint8_t addr, uint32_t timeout_ms);

/**
 * @brief 处理从UART接收到的原始数据包
 * @param emm: Emm电机实例指针
 * @param buffer: 接收到的数据缓冲区
 * @param length: 接收到的数据长度
 * @retval 0: 成功, -1: 参数错误或处理失败
 * @note 此函数应在UART DMA空闲中断或接收完成回调中调用，传入一个完整的报文。
 *       它会将解析后的数据更新到 emm->data 结构体中。
 */
int8_t Emm_ProcessBuffer(Emm_Motor_t* emm, uint8_t* buffer, uint16_t length);

/**
 * @brief 将当前位置清零
 * @param emm: Emm电机实例指针
 * @retval 0: 成功, -1: 参数错误或发送失败
 */
int8_t Emm_ResetCurrentPositionToZero(Emm_Motor_t* emm);

/**
 * @brief 重置堵转保护
 * @param emm: Emm电机实例指针
 * @retval 0: 成功, -1: 参数错误或发送失败
 */
int8_t Emm_ResetClogProtection(Emm_Motor_t* emm);

/**
 * @brief 读取系统参数
 * @param emm: Emm电机实例指针
 * @param s: 要读取的系统参数类型
 * @retval 0: 成功, -1: 参数错误或发送失败
 * @note 实际读取的数据会通过 Emm_ProcessBuffer 更新到 emm->data 中。
 */
int8_t Emm_ReadSysParams(Emm_Motor_t* emm, SysParams_t s);

/**
 * @brief 修改控制模式
 * @param emm: Emm电机实例指针
 * @param svF: 是否存储标志 (false: 不存储, true: 存储到FLASH)
 * @param ctrl_mode: 控制模式 (0: 关闭, 1: 强电流?模式, 2: 闭环模式, 3: En引脚为角度，Dir引脚为电平的步进)
 * @retval 0: 成功, -1: 参数错误或发送失败
 */
int8_t Emm_ModifyControlMode(Emm_Motor_t* emm, bool svF, uint8_t ctrl_mode);

/**
 * @brief 使能/失能电机控制
 * @param emm: Emm电机实例指针
 * @param state: 使能状态 (true: 使能, false: 失能)
 * @param snF: 同步标志 (false: 不同步, true: 同步)
 * @retval 0: 成功, -1: 参数错误或发送失败
 */
int8_t Emm_SetEnableControl(Emm_Motor_t* emm, bool state, bool snF);

/**
 * @brief 速度模式控制
 * @param emm: Emm电机实例指针
 * @param dir: 方向 (0: CW, 1: CCW)
 * @param vel: 速度 (0 - 5000 RPM)
 * @param acc: 加速度 (0 - 255, 0为直接达到)
 * @param snF: 同步标志 (false: 不同步, true: 同步)
 * @retval 0: 成功, -1: 参数错误或发送失败
 */
int8_t Emm_VelocityControl(Emm_Motor_t* emm, uint8_t dir, uint16_t vel, uint8_t acc, bool snF);

/**
 * @brief 位置模式控制
 * @param emm: Emm电机实例指针
 * @param dir: 方向 (0: CW, 1: CCW)
 * @param vel: 速度 (0 - 5000 RPM)
 * @param acc: 加速度 (0 - 255, 0为直接达到)
 * @param clk: 脉冲数 (0 - 2^32 - 1)
 * @param raF: 相对/绝对标志 (false: 相对, true: 绝对)
 * @param snF: 同步标志 (false: 不同步, true: 同步)
 * @retval 0: 成功, -1: 参数错误或发送失败
 */
int8_t Emm_PositionControl(Emm_Motor_t* emm, uint8_t dir, uint16_t vel, uint8_t acc, uint32_t clk, bool raF, bool snF);

/**
 * @brief 立即停止运动
 * @param emm: Emm电机实例指针
 * @param snF: 同步标志 (false: 不同步, true: 同步)
 * @retval 0: 成功, -1: 参数错误或发送失败
 */
int8_t Emm_StopNow(Emm_Motor_t* emm, bool snF);

/**
 * @brief 触发同步运动
 * @param emm: Emm电机实例指针
 * @retval 0: 成功, -1: 参数错误或发送失败
 */
int8_t Emm_SynchronousMotion(Emm_Motor_t* emm);

/**
 * @brief 设置当前位置为原点
 * @param emm: Emm电机实例指针
 * @param svF: 是否存储标志 (false: 不存储, true: 存储到FLASH)
 * @retval 0: 成功, -1: 参数错误或发送失败
 */
int8_t Emm_SetOrigin(Emm_Motor_t* emm, bool svF);

/**
 * @brief 修改归原参数
 * @param emm: Emm电机实例指针
 * @param svF: 是否存储标志
 * @param o_mode: 归原模式
 * @param o_dir: 归原方向
 * @param o_vel: 归原速度
 * @param o_tm: 归原超时时间
 * @param sl_vel: 撞限后反转速度
 * @param sl_ma: 撞限后回弹行程
 * @param sl_ms: 撞限后回弹时间
 * @param potF: 硬件自动归原使能
 * @retval 0: 成功, -1: 参数错误或发送失败
 */
int8_t Emm_ModifyOriginParams(Emm_Motor_t* emm, bool svF, uint8_t o_mode, uint8_t o_dir, uint16_t o_vel, uint32_t o_tm, uint16_t sl_vel, uint16_t sl_ma, uint16_t sl_ms, bool potF);

/**
 * @brief 触发归原运动
 * @param emm: Emm电机实例指针
 * @param o_mode: 归原模式
 * @param snF: 同步标志
 * @retval 0: 成功, -1: 参数错误或发送失败
 */
int8_t Emm_TriggerOriginReturn(Emm_Motor_t* emm, uint8_t o_mode, bool snF);

/**
 * @brief 强制中断归原过程
 * @param emm: Emm电机实例指针
 * @retval 0: 成功, -1: 参数错误或发送失败
 */
int8_t Emm_InterruptOrigin(Emm_Motor_t* emm);

/**
 * @brief 获取固件版本
 * @param emm: Emm电机实例指针
 * @param version_buf: 存储版本字符串的缓冲区
 * @param buf_len: 缓冲区大小
 * @retval 0: 成功, -1: 参数错误或数据无效
 */
int8_t Emm_GetVersion(Emm_Motor_t* emm, char* version_buf, uint8_t buf_len);

/**
 * @brief 获取实时转速
 * @param emm: Emm电机实例指针
 * @retval 实时转速值 (RPM)，数据无效时返回0
 */
int16_t Emm_GetSpeed(Emm_Motor_t* emm);

/**
 * @brief 获取实时位置
 * @param emm: Emm电机实例指针
 * @retval 实时位置值 (脉冲或角度)，数据无效时返回0
 */
int32_t Emm_GetPosition(Emm_Motor_t* emm);

/**
 * @brief 获取电机使能状态
 * @param emm: Emm电机实例指针
 * @retval true: 使能, false: 失能 (数据无效时返回false)
 */
bool Emm_IsEnabled(Emm_Motor_t* emm);

/**
 * @brief 获取完整电机数据结构
 * @param emm: Emm电机实例指针
 * @retval Emm_Data_t指针，数据无效时返回NULL
 */
Emm_Data_t* Emm_GetData(Emm_Motor_t* emm);

#ifdef __cplusplus
}
#endif

#endif /* __EMM_DRIVER_H__ */

