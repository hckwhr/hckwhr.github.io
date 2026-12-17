// Author: 红尘客
/**
 * i2c_bsp.c —— MSPM0 I2C 主机阻塞读写（DL_I2C，序列取自 SDK i2c_controller_rw_multibyte_fifo_poll）
 * 要点：7-bit 地址不移位；FIFO 深 8，>8 字节 TX 随排空续填；所有忙等带超时防设备缺失死锁。
 *
 * ★超时用 uwTick 时间基（100ms），不是固定自旋次数：
 *   BNO080 走 I2C 会做很重的时钟延展(准备 Product ID / advertisement 大包时长时间拉低 SCL)。
 *   旧的 20万次自旋(~20ms)会把延展误判为失败、把包丢掉 → 陀螺读不回数据。
 *   经 24_h STM32 工作版验证：HAL 用 HAL_MAX_DELAY(无限等)才稳。这里用 100ms 时间超时对齐其思路，
 *   既扛得住延展，又不会在设备真缺失时死等卡死调度器。OLED(不延展)从不会碰到这个上限。
 *   注：依赖 SysTick 递增的 uwTick，故 I2C 必须在 __enable_irq() 之后使用(本工程 OLED/BNO 均满足)。
 */
#include "driver/i2c_bsp.h"

#define I2C_TIMEOUT_MS   100u   /* 单次忙等上限(ms)：扛 BNO 时钟延展，又防设备缺失死锁 */

static uint8_t wait_idle(I2C_Regs *inst)
{
    uint32_t t0 = uwTick;
    while (!(DL_I2C_getControllerStatus(inst) & DL_I2C_CONTROLLER_STATUS_IDLE)) {
        if ((uwTick - t0) > I2C_TIMEOUT_MS) return 1;
    }
    return 0;
}

uint8_t i2c_write(I2C_Regs *inst, uint8_t addr7, const uint8_t *buf, uint16_t len)
{
    if (wait_idle(inst)) return 1;

    uint16_t sent = DL_I2C_fillControllerTXFIFO(inst, (uint8_t *)buf, len);   /* 先填 ≤8 字节 */
    DL_I2C_startControllerTransfer(inst, addr7, DL_I2C_CONTROLLER_DIRECTION_TX, len);

    uint32_t t0 = uwTick;
    while (sent < len) {                        /* >8 字节：FIFO 一空就续填 */
        if (!DL_I2C_isControllerTXFIFOFull(inst)) {
            sent += DL_I2C_fillControllerTXFIFO(inst, (uint8_t *)&buf[sent], (uint16_t)(len - sent));
            t0 = uwTick;                        /* 有进展就刷新计时，只对“卡住不动”计超时 */
        }
        if ((uwTick - t0) > I2C_TIMEOUT_MS) return 1;
    }

    t0 = uwTick;
    while (DL_I2C_getControllerStatus(inst) & DL_I2C_CONTROLLER_STATUS_BUSY) {
        if ((uwTick - t0) > I2C_TIMEOUT_MS) return 1;
    }
    if (DL_I2C_getControllerStatus(inst) & DL_I2C_CONTROLLER_STATUS_ERROR) return 1;  /* NACK 等 */
    return 0;
}

uint8_t i2c_read(I2C_Regs *inst, uint8_t addr7, uint8_t *buf, uint16_t len)
{
    if (wait_idle(inst)) return 1;

    DL_I2C_startControllerTransfer(inst, addr7, DL_I2C_CONTROLLER_DIRECTION_RX, len);
    for (uint16_t i = 0; i < len; i++) {
        uint32_t t0 = uwTick;                   /* 每个字节独立计时：BNO 可能逐字节延展 */
        while (DL_I2C_isControllerRXFIFOEmpty(inst)) {
            if ((uwTick - t0) > I2C_TIMEOUT_MS) return 1;
        }
        buf[i] = DL_I2C_receiveControllerData(inst);
    }
    if (DL_I2C_getControllerStatus(inst) & DL_I2C_CONTROLLER_STATUS_ERROR) return 1;
    return 0;
}
