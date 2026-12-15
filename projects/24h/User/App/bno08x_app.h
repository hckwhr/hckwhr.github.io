#ifndef __BNO08X_APP_H
#define __BNO08X_APP_H

#include "mydefine.h"

int8_t my_bno080_init(void);
void bno080_task(void);
float get_roll(void);
float get_pitch(void);
float get_yaw(void);
uint8_t bno_probe_addr(uint8_t addr7); // 探测I2C1某7位地址是否ACK（诊断BNO地址）
void yaw_reset(void);                  // 把当前朝向记为0°（重新捕获初始航向+清连续化）

#endif
