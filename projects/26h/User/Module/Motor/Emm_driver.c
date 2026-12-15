#include "Emm_driver.h"
/* Private function prototypes -----------------------------------------------*/
static int8_t Emm_ValidateParams(Emm_Motor_t *emm);
static int8_t Emm_SendCommand(Emm_Motor_t *emm, const uint8_t *cmd_buffer, uint8_t length);
static uint8_t Emm_ParseResponseInternal(uint8_t *buffer, uint8_t len, Emm_V5_Response_t *resp); // 原始解析函数

/* Exported functions --------------------------------------------------------*/

/**
 * @brief 创建并初始化一个Emm电机实例
 */
int8_t Emm_Create(Emm_Motor_t *emm, UART_HandleTypeDef *huart, uint8_t addr, uint32_t timeout_ms)
{
    // 参数检查
    if (emm == NULL || huart == NULL || addr == 0) // 地址0通常保留或无效
    {
        return -1;
    }

    // 初始化硬件配置
    emm->hw.huart = huart;
    emm->hw.timeout_ms = (timeout_ms == 0) ? EMM_UART_TIMEOUT : timeout_ms;

    // 初始化电机参数
    emm->address = addr;
    emm->enable = 1; // 默认使能驱动实例，不代表电机本身使能

    // 初始化数据结构
    memset(&emm->data, 0, sizeof(Emm_Data_t));
    emm->data.addr = addr; // 初始化电机地址

    // 初始化状态
    emm->state = EMM_STATE_IDLE;
    emm->rx_index = 0;
    memset(emm->rx_buffer, 0, sizeof(emm->rx_buffer));

    return 0;
}

/**
 * @brief 处理从UART接收到的原始数据包
 */
int8_t Emm_ProcessBuffer(Emm_Motor_t *emm, uint8_t *buffer, uint16_t length)
{
    // 参数检查
    if (Emm_ValidateParams(emm) != 0 || buffer == NULL || length == 0)
    {
        return -1;
    }

    // 检查是否是当前实例的响应 (通过地址判断)
    // 假设接收到的数据包的第一个字节就是地址
    if (buffer[0] != emm->address)
    {
        return -1; // 不是当前电机的响应
    }

    // 检查固定结束字节 (如果协议有)
    if (length > 0 && buffer[length - 1] != EMM_FIXED_END_BYTE)
    {
        // 校验和错误或非法的包尾，设置为错误状态
        emm->state = EMM_STATE_ERROR;
        return -1;
    }

    Emm_V5_Response_t temp_resp;
    // 调用原始的解析函数进行解析
    if (Emm_ParseResponseInternal(buffer, length, &temp_resp) == 0)
    {
        emm->state = EMM_STATE_ERROR; // 解析失败
        return -1;
    }

    // 根据解析结果更新 Emm_Motor_t 内部的 Emm_Data_t 结构
    emm->data.addr = temp_resp.addr;
    emm->data.timestamp = HAL_GetTick(); // 更新时间戳
    emm->data.data_valid = 1;            // 标记数据有效

    switch (temp_resp.func)
    {
    case 0x1F: // 版本号
        strncpy(emm->data.version, temp_resp.version, sizeof(emm->data.version) - 1);
        emm->data.version[sizeof(emm->data.version) - 1] = '\0';
        break;
    case 0x20: // 电流和电压
        emm->data.current = temp_resp.current;
        emm->data.voltage = temp_resp.voltage;
        break;
    case 0x21: // PID (这里 Emm_Data_t 没有对应的PID字段，如果需要可以添加)
        // emm->data.pid_kp = temp_resp.pid_kp;
        break;
    case 0x24: // 母线电压
        emm->data.voltage = temp_resp.voltage;
        break;
    case 0x27:                                 // 电流相位
        emm->data.current = temp_resp.current; // 借用current字段存储相位电流
        break;
    case 0x31: // 编码器值
        emm->data.encoder = temp_resp.encoder;
        break;
    case 0x33: // 状态
        emm->data.status = temp_resp.status;
        break;
    case 0x35: // 实时转速
        emm->data.dir = temp_resp.dir;
        emm->data.speed = temp_resp.speed;
        break;
    case 0x36: // 实时位置
        emm->data.dir = temp_resp.dir;
        emm->data.position = temp_resp.position;
        break;
    case 0x37: // 位置误差 (借用position字段存储)
        emm->data.position = temp_resp.position;
        break;
    case 0x39: // 错误码
        emm->data.error = temp_resp.error;
        break;
    case 0x3A: // 使能/过温标志
        emm->data.status = temp_resp.status;
        break;
    case 0x3B: // 归原状态
        emm->data.origin_state = temp_resp.origin_state;
        break;
    case 0x3D: // 目标位置
        emm->data.target_pos = temp_resp.target_pos;
        break;
    case 0x3E: // 目标速度
        emm->data.target_speed = temp_resp.target_speed;
        break;
    case 0x3F: // 加速度
        emm->data.acceleration = temp_resp.acceleration;
        break;
    case 0x40: // 细分
        emm->data.subdivision = temp_resp.subdivision;
        break;
    case 0x41: // 控制模式
        emm->data.ctrl_mode = temp_resp.ctrl_mode;
        break;
    case 0x42: // 保护状态
        emm->data.protection = temp_resp.protection;
        break;
    case 0x43: // PWM占空比
        emm->data.pwm_duty = temp_resp.pwm_duty;
        break;
    case 0x44: // 闭环状态
        emm->data.closed_loop_state = temp_resp.closed_loop_state;
        break;
    case 0x45: // 编码器校准状态
        emm->data.encoder_state = temp_resp.encoder_state;
        break;
    case 0x46: // 同步状态
        emm->data.sync_state = temp_resp.sync_state;
        break;
    case 0x47: // 归原状态 (重复，根据协议选择一个合适的字段)
        emm->data.origin_state = temp_resp.origin_state;
        break;
    // ... 其他功能码的响应处理 ...
    default:
        // 如果不需要更新emm->data中的特定字段，但响应有效，
        // 只需要更新data_valid和timestamp即可
        break;
    }

    emm->state = EMM_STATE_DATA_READY; // 解析成功，数据就绪
    return 0;
}

/**
 * @brief    将当前位置清零
 */
int8_t Emm_ResetCurrentPositionToZero(Emm_Motor_t *emm)
{
    if (Emm_ValidateParams(emm) != 0)
        return -1;
    uint8_t cmd[4] = {0};
    cmd[0] = emm->address;
    cmd[1] = 0x0A;
    cmd[2] = 0x6D;
    cmd[3] = EMM_FIXED_END_BYTE; // 校验字节
    return Emm_SendCommand(emm, cmd, sizeof(cmd));
}

/**
 * @brief    重置堵转保护
 */
int8_t Emm_ResetClogProtection(Emm_Motor_t *emm)
{
    if (Emm_ValidateParams(emm) != 0)
        return -1;
    uint8_t cmd[4] = {0};
    cmd[0] = emm->address;
    cmd[1] = 0x0E;
    cmd[2] = 0x52;
    cmd[3] = EMM_FIXED_END_BYTE; // 校验字节
    return Emm_SendCommand(emm, cmd, sizeof(cmd));
}

/**
 * @brief    读取系统参数
 */
int8_t Emm_ReadSysParams(Emm_Motor_t *emm, SysParams_t s)
{
    if (Emm_ValidateParams(emm) != 0)
        return -1;
    uint8_t i = 0;
    uint8_t cmd[16] = {0};
    cmd[i] = emm->address;
    ++i;
    switch (s)
    {
    case S_VER:
        cmd[i] = 0x1F;
        ++i;
        break;
    case S_RL:
        cmd[i] = 0x20;
        ++i;
        break;
    case S_PID:
        cmd[i] = 0x21;
        ++i;
        break;
    case S_VBUS:
        cmd[i] = 0x24;
        ++i;
        break;
    case S_CPHA:
        cmd[i] = 0x27;
        ++i;
        break;
    case S_ENCL:
        cmd[i] = 0x31;
        ++i;
        break;
    case S_TPOS:
        cmd[i] = 0x33;
        ++i;
        break;
    case S_VEL:
        cmd[i] = 0x35;
        ++i;
        break;
    case S_CPOS:
        cmd[i] = 0x36;
        ++i;
        break;
    case S_PERR:
        cmd[i] = 0x37;
        ++i;
        break;
    case S_FLAG:
        cmd[i] = 0x3A;
        ++i;
        break;
    case S_ORG:
        cmd[i] = 0x3B;
        ++i;
        break;
    case S_Conf:
        cmd[i] = 0x42;
        ++i;
        cmd[i] = 0x6C;
        ++i;
        break; // 注意：原协议此处有0x6C
    case S_State:
        cmd[i] = 0x43;
        ++i;
        cmd[i] = 0x7A;
        ++i;
        break; // 注意：原协议此处有0x7A
    default:
        return -1; // 无效参数
    }
    cmd[i] = EMM_FIXED_END_BYTE;
    ++i; // 校验字节

    emm->last_read_param_req = s; // 记录上次请求的参数类型
    return Emm_SendCommand(emm, cmd, i);
}

/**
 * @brief    修改控制模式
 */
int8_t Emm_ModifyControlMode(Emm_Motor_t *emm, bool svF, uint8_t ctrl_mode)
{
    if (Emm_ValidateParams(emm) != 0)
        return -1;
    uint8_t cmd[6] = {0};
    cmd[0] = emm->address;
    cmd[1] = 0x46;
    cmd[2] = 0x69;
    cmd[3] = svF;
    cmd[4] = ctrl_mode;
    cmd[5] = EMM_FIXED_END_BYTE; // 校验字节
    return Emm_SendCommand(emm, cmd, sizeof(cmd));
}

/**
 * @brief    使能/失能电机控制
 */
int8_t Emm_SetEnableControl(Emm_Motor_t *emm, bool state, bool snF)
{
    if (Emm_ValidateParams(emm) != 0)
        return -1;
    uint8_t cmd[6] = {0};
    cmd[0] = emm->address;
    cmd[1] = 0xF3;
    cmd[2] = 0xAB;
    cmd[3] = (uint8_t)state;
    cmd[4] = snF;
    cmd[5] = EMM_FIXED_END_BYTE; // 校验字节
    return Emm_SendCommand(emm, cmd, sizeof(cmd));
}

/**
  * @brief    速度模式
  * @param    huart：串口句柄
  * @param    addr：电机地址
  * @param    dir ：方向       ，0为CW，其余值为CCW
  * @param    vel ：速度       ，范围0 - 5000RPM
  * @param    acc ：加速度     ，范围0 - 255，注意：0是直接启动
  * @param    snF ：多机同步标志，false为不启用，true为启用
  * @retval   地址 + 功能码 + 命令状态 + 校验字节
  */
int8_t Emm_VelocityControl(Emm_Motor_t *emm, uint8_t dir, uint16_t vel, uint8_t acc, bool snF)
{
    if (Emm_ValidateParams(emm) != 0)
        return -1;
    uint8_t cmd[8] = {0};
    cmd[0] = emm->address;
    cmd[1] = 0xF6;
    cmd[2] = dir;
    cmd[3] = (uint8_t)(vel >> 8);
    cmd[4] = (uint8_t)(vel >> 0);
    cmd[5] = acc;
    cmd[6] = snF;
    cmd[7] = EMM_FIXED_END_BYTE; // 校验字节
    return Emm_SendCommand(emm, cmd, sizeof(cmd));
}

/**
 * @brief    位置模式控制
 */
int8_t Emm_PositionControl(Emm_Motor_t *emm, uint8_t dir, uint16_t vel, uint8_t acc, uint32_t clk, bool raF, bool snF)
{
    if (Emm_ValidateParams(emm) != 0)
        return -1;
    uint8_t cmd[13] = {0};
    cmd[0] = emm->address;
    cmd[1] = 0xFD;
    cmd[2] = dir;
    cmd[3] = (uint8_t)(vel >> 8);
    cmd[4] = (uint8_t)(vel >> 0);
    cmd[5] = acc;
    cmd[6] = (uint8_t)(clk >> 24);
    cmd[7] = (uint8_t)(clk >> 16);
    cmd[8] = (uint8_t)(clk >> 8);
    cmd[9] = (uint8_t)(clk >> 0);
    cmd[10] = raF;
    cmd[11] = snF;
    cmd[12] = EMM_FIXED_END_BYTE; // 校验字节
    return Emm_SendCommand(emm, cmd, sizeof(cmd));
}

/**
 * @brief    立即停止运动
 */
int8_t Emm_StopNow(Emm_Motor_t *emm, bool snF)
{
    if (Emm_ValidateParams(emm) != 0)
        return -1;
    uint8_t cmd[5] = {0};
    cmd[0] = emm->address;
    cmd[1] = 0xFE;
    cmd[2] = 0x98;
    cmd[3] = snF;
    cmd[4] = EMM_FIXED_END_BYTE; // 校验字节
    return Emm_SendCommand(emm, cmd, sizeof(cmd));
}

/**
 * @brief    触发同步运动
 */
int8_t Emm_SynchronousMotion(Emm_Motor_t *emm)
{
    if (Emm_ValidateParams(emm) != 0)
        return -1;
    uint8_t cmd[4] = {0};
    cmd[0] = emm->address;
    cmd[1] = 0xFF;
    cmd[2] = 0x66;
    cmd[3] = EMM_FIXED_END_BYTE; // 校验字节
    return Emm_SendCommand(emm, cmd, sizeof(cmd));
}

/**
 * @brief    设置当前位置为原点
 */
int8_t Emm_SetOrigin(Emm_Motor_t *emm, bool svF)
{
    if (Emm_ValidateParams(emm) != 0)
        return -1;
    uint8_t cmd[5] = {0};
    cmd[0] = emm->address;
    cmd[1] = 0x93;
    cmd[2] = 0x88;
    cmd[3] = svF;
    cmd[4] = EMM_FIXED_END_BYTE; // 校验字节
    return Emm_SendCommand(emm, cmd, sizeof(cmd));
}

/**
 * @brief    修改归原参数
 */
int8_t Emm_ModifyOriginParams(Emm_Motor_t *emm, bool svF, uint8_t o_mode, uint8_t o_dir, uint16_t o_vel, uint32_t o_tm, uint16_t sl_vel, uint16_t sl_ma, uint16_t sl_ms, bool potF)
{
    if (Emm_ValidateParams(emm) != 0)
        return -1;
    uint8_t cmd[20] = {0};
    cmd[0] = emm->address;
    cmd[1] = 0x4C;
    cmd[2] = 0xAE;
    cmd[3] = svF;
    cmd[4] = o_mode;
    cmd[5] = o_dir;
    cmd[6] = (uint8_t)(o_vel >> 8);
    cmd[7] = (uint8_t)(o_vel >> 0);
    cmd[8] = (uint8_t)(o_tm >> 24);
    cmd[9] = (uint8_t)(o_tm >> 16);
    cmd[10] = (uint8_t)(o_tm >> 8);
    cmd[11] = (uint8_t)(o_tm >> 0);
    cmd[12] = (uint8_t)(sl_vel >> 8);
    cmd[13] = (uint8_t)(sl_vel >> 0);
    cmd[14] = (uint8_t)(sl_ma >> 8);
    cmd[15] = (uint8_t)(sl_ma >> 0);
    cmd[16] = (uint8_t)(sl_ms >> 8);
    cmd[17] = (uint8_t)(sl_ms >> 0);
    cmd[18] = potF;
    cmd[19] = EMM_FIXED_END_BYTE; // 校验字节
    return Emm_SendCommand(emm, cmd, sizeof(cmd));
}

/**
 * @brief    触发归原运动?
 */
int8_t Emm_TriggerOriginReturn(Emm_Motor_t *emm, uint8_t o_mode, bool snF)
{
    if (Emm_ValidateParams(emm) != 0)
        return -1;
    uint8_t cmd[5] = {0};
    cmd[0] = emm->address;
    cmd[1] = 0x9A;
    cmd[2] = o_mode;
    cmd[3] = snF;
    cmd[4] = EMM_FIXED_END_BYTE; // 校验字节
    return Emm_SendCommand(emm, cmd, sizeof(cmd));
}

/**
 * @brief    强制中断归原过程
 */
int8_t Emm_InterruptOrigin(Emm_Motor_t *emm)
{
    if (Emm_ValidateParams(emm) != 0)
        return -1;
    uint8_t cmd[4] = {0};
    cmd[0] = emm->address;
    cmd[1] = 0x9C;
    cmd[2] = 0x48;
    cmd[3] = EMM_FIXED_END_BYTE; // 校验字节
    return Emm_SendCommand(emm, cmd, sizeof(cmd));
}

/* Exported getter functions -------------------------------------------------*/

/**
 * @brief 获取固件版本
 */
int8_t Emm_GetVersion(Emm_Motor_t *emm, char *version_buf, uint8_t buf_len)
{
    if (Emm_ValidateParams(emm) != 0 || version_buf == NULL || buf_len == 0 || !emm->data.data_valid)
        return -1;
    strncpy(version_buf, emm->data.version, buf_len - 1);
    version_buf[buf_len - 1] = '\0';
    return 0;
}

/**
 * @brief 获取实时转速
 */
int16_t Emm_GetSpeed(Emm_Motor_t *emm)
{
    if (Emm_ValidateParams(emm) != 0 || !emm->data.data_valid)
        return 0;
    return emm->data.speed;
}

/**
 * @brief 获取实时位置
 */
int32_t Emm_GetPosition(Emm_Motor_t *emm)
{
    if (Emm_ValidateParams(emm) != 0 || !emm->data.data_valid)
        return 0;
    return emm->data.position;
}

/**
 * @brief 获取电机使能状态 (此处指emm_Motor_t实例的使能状态，与实际电机使能无关)
 */
bool Emm_IsEnabled(Emm_Motor_t *emm)
{
    if (Emm_ValidateParams(emm) != 0)
        return false;
    return (bool)emm->enable;
}

/**
 * @brief 获取完整电机数据结构
 */
Emm_Data_t *Emm_GetData(Emm_Motor_t *emm)
{
    if (Emm_ValidateParams(emm) != 0 || !emm->data.data_valid)
        return NULL;
    return &(emm->data);
}

/* Private functions ---------------------------------------------------------*/

/**
 * @brief 验证Emm_Motor_t实例参数有效性
 */
static int8_t Emm_ValidateParams(Emm_Motor_t *emm)
{
    if (emm == NULL || emm->hw.huart == NULL || emm->address == 0)
    {
        return -1;
    }
    return 0;
}

/**
 * @brief 发送命令到Emm电机
 */
static int8_t Emm_SendCommand(Emm_Motor_t *emm, const uint8_t *cmd_buffer, uint8_t length)
{
    if (Emm_ValidateParams(emm) != 0 || cmd_buffer == NULL || length == 0)
    {
        return -1;
    }

    // 假设此处可以直接发送命令
    HAL_StatusTypeDef status = HAL_UART_Transmit(emm->hw.huart, (uint8_t *)cmd_buffer, length, emm->hw.timeout_ms);

    // 原HWT101驱动中每个命令后都有延时，这里也保留
    HAL_Delay(50); // 适当的延时，等待电机处理

    return (status == HAL_OK) ? 0 : -1;
}

/**
 * @brief 原始 Emm_V5_Parse_Response 函数的内部实现
 *        此函数不再暴露为公共API，仅供 Emm_ProcessBuffer 内部调用
 */
static uint8_t Emm_ParseResponseInternal(uint8_t *buffer, uint8_t len, Emm_V5_Response_t *resp)
{
    uint8_t i;

    // 校验基本参数
    if (buffer == NULL || resp == NULL || len < 3)
        return 0; // 无效输入

    // 初始化结构体
    memset(resp, 0, sizeof(Emm_V5_Response_t));

    // 原始数据赋值
    resp->addr = buffer[0]; // 地址
    resp->func = buffer[1]; // 功能码
    resp->data_len = len;   // 数据长度
    for (i = 0; i < len && i < sizeof(resp->raw_data); i++)
        resp->raw_data[i] = buffer[i]; // 原始数据拷贝

    // 根据功能码解析具体数据
    switch (resp->func)
    {
    case 0x1F: // 获取固件版本
        if (len >= 4)
        {
            for (i = 0; i < len - 3 && i < (sizeof(resp->version) - 1); i++)
                resp->version[i] = buffer[2 + i];
            resp->version[i] = '\0';
            resp->valid = 1;
        }
        break;
    case 0x20: // 获取电流和电压
        if (len >= 6)
        {
            resp->current = (buffer[2] << 8) | buffer[3];
            resp->voltage = (buffer[4] << 8) | buffer[5];
            resp->valid = 1;
        }
        break;
    case 0x21: // 获取PID (实际协议可能更复杂，这里仅根据原始代码结构)
        if (len >= 8)
        { // 原始代码这里只是检查长度，没有实际解析PID参数
            resp->valid = 1;
        }
        break;
    case 0x24: // 获取母线电压
        if (len >= 4)
        {
            resp->voltage = (buffer[2] << 8) | buffer[3];
            resp->valid = 1;
        }
        break;
    case 0x27: // 获取电流相位
        if (len >= 4)
        {
            resp->current = (buffer[2] << 8) | buffer[3];
            resp->valid = 1;
        }
        break;
    case 0x31: // 获取编码器值
        if (len >= 6)
        {
            resp->encoder = (buffer[2] << 24) | (buffer[3] << 16) | (buffer[4] << 8) | buffer[5];
            resp->valid = 1;
        }
        break;
    case 0x33: // 获取状态
        if (len >= 3)
        {
            resp->status = buffer[2];
            resp->valid = 1;
        }
        break;
    case 0x35: // 获取实时转速
        if (len >= 5)
        {
            resp->dir = buffer[2];
            resp->speed = (buffer[3] << 8) | buffer[4];
            if (resp->dir)
                resp->speed = -resp->speed;
            resp->valid = 1;
        }
        break;
    case 0x36: // 获取实时位置
        if (len >= 7)
        {
            resp->dir = buffer[2];
            uint32_t full_position = (buffer[3] << 24) | (buffer[4] << 16) | (buffer[5] << 8) | buffer[6];
            resp->position = full_position % 65536; // 假设是角度或16位周期
            if (resp->dir)
                resp->position = -resp->position;
            resp->valid = 1;
        }
        break;
    case 0x37: // 获取位置误差
        if (len >= 7)
        {
            int32_t perr = (buffer[2] << 24) | (buffer[3] << 16) | (buffer[4] << 8) | buffer[5];
            resp->position = perr; // 借用position字段
            resp->valid = 1;
        }
        break;
    case 0x39: // 获取错误
        if (len >= 3)
        {
            resp->error = buffer[2];
            resp->valid = 1;
        }
        break;
    case 0x3A: // 获取过温/使能标志
        if (len >= 3)
        {
            resp->status = buffer[2];
            resp->valid = 1;
        }
        break;
    case 0x3B: // 获取归原状态
        if (len >= 3)
        {
            resp->origin_state = buffer[2];
            resp->valid = 1;
        }
        break;
    case 0x3D: // 获取目标位置
        if (len >= 6)
        {
            resp->target_pos = (buffer[2] << 24) | (buffer[3] << 16) | (buffer[4] << 8) | buffer[5];
            resp->valid = 1;
        }
        break;
    case 0x3E: // 获取目标速度
        if (len >= 4)
        {
            resp->target_speed = (buffer[2] << 8) | buffer[3];
            resp->valid = 1;
        }
        break;
    case 0x3F: // 获取加速度
        if (len >= 3)
        {
            resp->acceleration = buffer[2];
            resp->valid = 1;
        }
        break;
    case 0x40: // 获取细分
        if (len >= 3)
        {
            resp->subdivision = buffer[2];
            resp->valid = 1;
        }
        break;
    case 0x41: // 获取模式
        if (len >= 3)
        {
            resp->ctrl_mode = buffer[2];
            resp->valid = 1;
        }
        break;
    case 0x42: // 获取保护
        if (len >= 3)
        {
            resp->protection = buffer[2];
            resp->valid = 1;
        }
        break;
    case 0x43: // 获取PWM占空比
        if (len >= 4)
        {
            resp->pwm_duty = (buffer[2] << 8) | buffer[3];
            resp->valid = 1;
        }
        break;
    case 0x44: // 获取闭环状态
        if (len >= 3)
        {
            resp->closed_loop_state = buffer[2];
            resp->valid = 1;
        }
        break;
    case 0x45: // 获取校准状态
        if (len >= 3)
        {
            resp->encoder_state = buffer[2];
            resp->valid = 1;
        }
        break;
    case 0x46: // 获取同步状态
        if (len >= 3)
        {
            resp->sync_state = buffer[2];
            resp->valid = 1;
        }
        break;
    case 0x47: // 获取归原状态 (再次出现)
        if (len >= 3)
        {
            resp->origin_state = buffer[2];
            resp->valid = 1;
        }
        break;
    default:
        // 未知功能码，但如果接收到，也算有效（只是无法详细解析）
        resp->valid = 1;
        break;
    }
    return resp->valid; // 返回解析结果
}


