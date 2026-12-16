#ifndef __BNO08X_HAL_H_
#define __BNO08X_HAL_H_

#include <stdbool.h>
#include <stdint.h>

#define BNO080_DEFAULT_ADDRESS  0x4BU

#define BNO080_INIT_STAGE_STARTUP       1U
#define BNO080_INIT_STAGE_PRODUCT_SEND  2U
#define BNO080_INIT_STAGE_PRODUCT_WAIT  3U
#define BNO080_INIT_STAGE_ENABLE_REPORT 4U
#define BNO080_INIT_STAGE_READY         5U

typedef struct {
    float roll;
    float pitch;
    float yaw;
    uint8_t accuracy;
} BNO080_Euler;

bool BNO080_Init(uint8_t address, uint16_t reportIntervalMs);
bool BNO080_Poll(BNO080_Euler *euler);
bool BNO080_DataPending(void);
uint8_t BNO080_GetInitStage(void);
uint32_t BNO080_GetI2CStatus(void);
void BNO080_GetTransferCounts(uint16_t *requested, uint16_t *transferred);

#endif
