#include "oled.h"

#include <stddef.h>
#include <string.h>

#include "oled_font.h"
#include "ti_msp_dl_config.h"

#define OLED_CONTROL_COMMAND          (0x00U)
#define OLED_CONTROL_DATA             (0x40U)
#define OLED_TX_PACKET_SIZE           (OLED_WIDTH + 1U)
#define OLED_I2C_TIMEOUT_ITERATIONS   (CPUCLK_FREQ / 10U)
#define OLED_I2C_ERROR_MASK                                                \
    (DL_I2C_CONTROLLER_STATUS_ERROR |                                     \
        DL_I2C_CONTROLLER_STATUS_ARBITRATION_LOST)

static uint8_t sTxPacket[OLED_TX_PACKET_SIZE];
static uint8_t sLineBuffer[OLED_WIDTH];
static bool sOnline;
static uint32_t sTransportError;
static uint32_t sLastError;
static uint32_t sErrorCount;

static void OLED_ResetController(void)
{
    DL_I2C_disableController(OLED_I2C_INST);
    DL_I2C_resetControllerTransfer(OLED_I2C_INST);
    DL_I2C_flushControllerTXFIFO(OLED_I2C_INST);
    DL_I2C_flushControllerRXFIFO(OLED_I2C_INST);
    DL_I2C_clearInterruptStatus(OLED_I2C_INST,
        DL_I2C_INTERRUPT_CONTROLLER_TX_DONE |
            DL_I2C_INTERRUPT_CONTROLLER_NACK |
            DL_I2C_INTERRUPT_CONTROLLER_ARBITRATION_LOST);
    DL_I2C_enableController(OLED_I2C_INST);
}

static bool OLED_TransportFail(uint32_t error)
{
    sTransportError = error;
    OLED_ResetController();
    return false;
}

static void OLED_SetOffline(uint32_t error)
{
    sOnline = false;
    if (error != 0U) {
        sLastError = error;
        sErrorCount++;
    }
}

static bool OLED_I2CWrite(const uint8_t *data, uint16_t length)
{
    uint16_t bytesQueued;
    uint16_t bytesToQueue;
    uint32_t freeBytes;
    uint32_t status;
    uint32_t timeout;

    if ((data == NULL) || (length == 0U)) {
        return OLED_TransportFail(OLED_ERROR_TRANSFER_FAILED);
    }

    timeout = OLED_I2C_TIMEOUT_ITERATIONS;
    do {
        status = DL_I2C_getControllerStatus(OLED_I2C_INST);
        if ((status & OLED_I2C_ERROR_MASK) != 0U) {
            return OLED_TransportFail(status & OLED_I2C_ERROR_MASK);
        }
        if ((status & DL_I2C_CONTROLLER_STATUS_IDLE) != 0U) {
            break;
        }
        timeout--;
    } while (timeout != 0U);

    if (timeout == 0U) {
        return OLED_TransportFail(OLED_ERROR_TIMEOUT);
    }

    DL_I2C_flushControllerTXFIFO(OLED_I2C_INST);
    bytesQueued = DL_I2C_fillControllerTXFIFO(
        OLED_I2C_INST, data, length);
    if (bytesQueued == 0U) {
        return OLED_TransportFail(OLED_ERROR_TRANSFER_FAILED);
    }

    DL_I2C_startControllerTransfer(OLED_I2C_INST, OLED_I2C_ADDRESS,
        DL_I2C_CONTROLLER_DIRECTION_TX, length);

    /* Keep status polling after the I2C_ERR_13 observation window. */
    delay_cycles((CPUCLK_FREQ / OLED_I2C_BUS_SPEED_HZ) + 1U);

    timeout = OLED_I2C_TIMEOUT_ITERATIONS;
    while (bytesQueued < length) {
        status = DL_I2C_getControllerStatus(OLED_I2C_INST);
        if ((status & OLED_I2C_ERROR_MASK) != 0U) {
            return OLED_TransportFail(status & OLED_I2C_ERROR_MASK);
        }

        freeBytes = DL_I2C_getControllerTXFIFOCounter(OLED_I2C_INST);
        if (freeBytes != 0U) {
            bytesToQueue = (uint16_t) (length - bytesQueued);
            if (bytesToQueue > freeBytes) {
                bytesToQueue = (uint16_t) freeBytes;
            }
            bytesQueued += DL_I2C_fillControllerTXFIFO(
                OLED_I2C_INST, &data[bytesQueued], bytesToQueue);
        }

        timeout--;
        if (timeout == 0U) {
            return OLED_TransportFail(OLED_ERROR_TIMEOUT);
        }
    }

    do {
        status = DL_I2C_getControllerStatus(OLED_I2C_INST);
        if ((status & OLED_I2C_ERROR_MASK) != 0U) {
            return OLED_TransportFail(status & OLED_I2C_ERROR_MASK);
        }
        if ((status & DL_I2C_CONTROLLER_STATUS_BUSY) == 0U) {
            break;
        }
        timeout--;
    } while (timeout != 0U);

    if (timeout == 0U) {
        return OLED_TransportFail(OLED_ERROR_TIMEOUT);
    }

    sTransportError = 0U;
    return true;
}

static bool OLED_Transfer(
    uint8_t control, const uint8_t *data, uint16_t length)
{
    uint16_t chunkLength;

    if ((data == NULL) || (length == 0U)) {
        return false;
    }

    while (length != 0U) {
        chunkLength = (length > OLED_WIDTH) ? OLED_WIDTH : length;
        sTxPacket[0] = control;
        memcpy(&sTxPacket[1], data, chunkLength);

        if (!OLED_I2CWrite(sTxPacket, (uint16_t) (chunkLength + 1U))) {
            return false;
        }

        data += chunkLength;
        length -= chunkLength;
    }

    return true;
}

static bool OLED_Send(uint8_t control, const uint8_t *data, uint16_t length)
{
    if (!sOnline) {
        return false;
    }

    if (!OLED_Transfer(control, data, length)) {
        OLED_SetOffline(OLED_ERROR_TRANSFER_FAILED | sTransportError);
        return false;
    }

    return true;
}

static uint32_t OLED_Pow(uint8_t base, uint8_t exponent)
{
    uint32_t result;

    result = 1U;
    while (exponent != 0U) {
        result *= base;
        exponent--;
    }

    return result;
}

static uint8_t OLED_CharWidth(uint8_t fontSize)
{
    return (fontSize == OLED_FONT_SIZE_16) ? 8U : 6U;
}

static uint8_t OLED_CharPages(uint8_t fontSize)
{
    return (fontSize == OLED_FONT_SIZE_16) ? 2U : 1U;
}

bool OLED_Init(void)
{
    static const uint8_t initCommands[] = {
        0xAEU,
        0xD5U, 0x80U,
        0xA8U, 0x1FU,
        0xD3U, 0x00U,
        0x40U,
        0x8DU, 0x14U,
        0x20U, 0x02U,
        0xA1U,
        0xC8U,
        0xDAU, 0x00U,
        0x81U, 0x80U,
        0xD9U, 0x1FU,
        0xDBU, 0x40U,
        0xA4U,
        0xA6U,
        0xAFU
    };

    sOnline = false;
    OLED_ResetController();

    /* The reference module requires its power-on stabilization delay. */
    delay_cycles(CPUCLK_FREQ / 10U);

    if (!OLED_Transfer(OLED_CONTROL_COMMAND, initCommands,
            (uint16_t) sizeof(initCommands))) {
        OLED_SetOffline(OLED_ERROR_INIT_FAILED | sTransportError);
        return false;
    }

    sOnline = true;
    OLED_Clear();
    if (!sOnline) {
        return false;
    }

    OLED_Set_Position(0U, 0U);
    return sOnline;
}

void OLED_Write_cmd(uint8_t command)
{
    (void) OLED_Send(OLED_CONTROL_COMMAND, &command, 1U);
}

void OLED_Write_data(uint8_t data)
{
    (void) OLED_Send(OLED_CONTROL_DATA, &data, 1U);
}

void OLED_ShowPic(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1,
    const uint8_t *bitmap)
{
    uint8_t page;
    uint8_t width;

    if (!sOnline || (bitmap == NULL) || (x0 >= x1) ||
        (x1 > OLED_WIDTH) || (y0 >= y1) || (y1 > OLED_PAGE_COUNT)) {
        return;
    }

    width = (uint8_t) (x1 - x0);
    for (page = y0; page < y1; page++) {
        OLED_Set_Position(x0, page);
        if (!OLED_Send(OLED_CONTROL_DATA, bitmap, width)) {
            return;
        }
        bitmap += width;
    }
}

void OLED_ShowHanzi(uint8_t x, uint8_t page, uint8_t index)
{
    if (!sOnline || (index >= OLED_FONT_HANZI16_COUNT) ||
        (x > (OLED_WIDTH - 16U)) || (page > (OLED_PAGE_COUNT - 2U))) {
        return;
    }

    OLED_Set_Position(x, page);
    if (!OLED_Send(OLED_CONTROL_DATA, OLED_FontHanzi16[index * 2U], 16U)) {
        return;
    }
    OLED_Set_Position(x, (uint8_t) (page + 1U));
    (void) OLED_Send(
        OLED_CONTROL_DATA, OLED_FontHanzi16[index * 2U + 1U], 16U);
}

void OLED_ShowHzbig(uint8_t x, uint8_t page, uint8_t index)
{
    uint8_t row;

    if (!sOnline || (index >= OLED_FONT_HANZI32_COUNT) ||
        (x > (OLED_WIDTH - 32U)) || (page != 0U)) {
        return;
    }

    for (row = 0U; row < 4U; row++) {
        OLED_Set_Position(x, row);
        if (!OLED_Send(OLED_CONTROL_DATA,
                OLED_FontHanzi32[index * 4U + row], 32U)) {
            return;
        }
    }
}

void OLED_ShowFloat(uint8_t x, uint8_t page, float number,
    uint8_t accuracy, uint8_t fontSize)
{
    uint8_t digit;
    uint8_t position;
    uint8_t width;
    uint32_t divisor;
    uint32_t integer;
    float fraction;

    if (!sOnline || ((fontSize != OLED_FONT_SIZE_8) &&
        (fontSize != OLED_FONT_SIZE_16))) {
        return;
    }

    width = OLED_CharWidth(fontSize);
    position = 0U;
    if (number < 0.0F) {
        OLED_ShowChar(x, page, '-', fontSize);
        number = -number;
        position++;
    }

    integer = (uint32_t) number;
    fraction = number - (float) integer;
    divisor = 1U;
    while ((integer / divisor) >= 10U) {
        divisor *= 10U;
    }

    do {
        digit = (uint8_t) ((integer / divisor) % 10U);
        OLED_ShowChar((uint8_t) (x + width * position), page,
            (uint8_t) ('0' + digit), fontSize);
        position++;
        divisor /= 10U;
    } while (divisor != 0U);

    if (accuracy > 6U) {
        accuracy = 6U;
    }
    if (accuracy == 0U) {
        return;
    }

    OLED_ShowChar((uint8_t) (x + width * position), page, '.', fontSize);
    position++;
    while (accuracy != 0U) {
        fraction *= 10.0F;
        digit = (uint8_t) fraction;
        OLED_ShowChar((uint8_t) (x + width * position), page,
            (uint8_t) ('0' + digit), fontSize);
        fraction -= (float) digit;
        position++;
        accuracy--;
    }
}

void OLED_ShowNum(uint8_t x, uint8_t page, uint32_t number,
    uint8_t length, uint8_t fontSize)
{
    uint8_t digit;
    uint8_t position;
    uint8_t width;
    bool started;

    if (!sOnline || (length == 0U) ||
        ((fontSize != OLED_FONT_SIZE_8) &&
            (fontSize != OLED_FONT_SIZE_16))) {
        return;
    }
    if (length > 10U) {
        length = 10U;
    }

    width = OLED_CharWidth(fontSize);
    started = false;
    for (position = 0U; position < length; position++) {
        digit = (uint8_t) ((number /
            OLED_Pow(10U, (uint8_t) (length - position - 1U))) % 10U);
        if (!started && (position < (length - 1U)) && (digit == 0U)) {
            OLED_ShowChar((uint8_t) (x + width * position), page,
                ' ', fontSize);
        } else {
            started = true;
            OLED_ShowChar((uint8_t) (x + width * position), page,
                (uint8_t) ('0' + digit), fontSize);
        }
    }
}

void OLED_ShowStr(
    uint8_t x, uint8_t page, const char *text, uint8_t fontSize)
{
    uint8_t pageStep;
    uint8_t width;

    if (!sOnline || (text == NULL) ||
        ((fontSize != OLED_FONT_SIZE_8) &&
            (fontSize != OLED_FONT_SIZE_16))) {
        return;
    }

    width = OLED_CharWidth(fontSize);
    pageStep = OLED_CharPages(fontSize);
    while ((*text != '\0') && (page < OLED_PAGE_COUNT)) {
        if ((uint16_t) x + width > OLED_WIDTH) {
            x = 0U;
            page = (uint8_t) (page + pageStep);
            if ((uint16_t) page + pageStep > OLED_PAGE_COUNT) {
                break;
            }
        }

        OLED_ShowChar(x, page, (uint8_t) *text, fontSize);
        if (!sOnline) {
            return;
        }
        x = (uint8_t) (x + width);
        text++;
    }
}

void OLED_ShowChar(
    uint8_t x, uint8_t page, uint8_t character, uint8_t fontSize)
{
    uint8_t index;

    if (!sOnline || (character < ' ') || (character > '~')) {
        return;
    }

    index = (uint8_t) (character - ' ');
    if (fontSize == OLED_FONT_SIZE_16) {
        if ((x > (OLED_WIDTH - 8U)) ||
            (page > (OLED_PAGE_COUNT - 2U))) {
            return;
        }

        OLED_Set_Position(x, page);
        if (!OLED_Send(OLED_CONTROL_DATA, OLED_Font8x16[index], 8U)) {
            return;
        }
        OLED_Set_Position(x, (uint8_t) (page + 1U));
        (void) OLED_Send(
            OLED_CONTROL_DATA, &OLED_Font8x16[index][8], 8U);
    } else if (fontSize == OLED_FONT_SIZE_8) {
        if ((x > (OLED_WIDTH - 6U)) || (page >= OLED_PAGE_COUNT)) {
            return;
        }

        OLED_Set_Position(x, page);
        (void) OLED_Send(OLED_CONTROL_DATA, OLED_Font6x8[index], 6U);
    }
}

void OLED_Allfill(void)
{
    uint8_t page;

    memset(sLineBuffer, 0xFF, sizeof(sLineBuffer));
    for (page = 0U; page < OLED_PAGE_COUNT; page++) {
        OLED_Set_Position(0U, page);
        if (!OLED_Send(
                OLED_CONTROL_DATA, sLineBuffer, sizeof(sLineBuffer))) {
            return;
        }
    }
}

void OLED_Set_Position(uint8_t x, uint8_t page)
{
    uint8_t commands[3];

    if (!sOnline || (x >= OLED_WIDTH) || (page >= OLED_PAGE_COUNT)) {
        return;
    }

    commands[0] = (uint8_t) (0xB0U | page);
    commands[1] = (uint8_t) (x & 0x0FU);
    commands[2] = (uint8_t) (0x10U | (x >> 4U));
    (void) OLED_Send(OLED_CONTROL_COMMAND, commands, sizeof(commands));
}

void OLED_Clear(void)
{
    uint8_t page;

    memset(sLineBuffer, 0, sizeof(sLineBuffer));
    for (page = 0U; page < OLED_PAGE_COUNT; page++) {
        OLED_Set_Position(0U, page);
        if (!OLED_Send(
                OLED_CONTROL_DATA, sLineBuffer, sizeof(sLineBuffer))) {
            return;
        }
    }
}

void OLED_Display_On(void)
{
    static const uint8_t commands[] = {0x8DU, 0x14U, 0xAFU};

    (void) OLED_Send(
        OLED_CONTROL_COMMAND, commands, (uint16_t) sizeof(commands));
}

void OLED_Display_Off(void)
{
    static const uint8_t commands[] = {0xAEU, 0x8DU, 0x10U};

    (void) OLED_Send(
        OLED_CONTROL_COMMAND, commands, (uint16_t) sizeof(commands));
}

bool OLED_IsOnline(void)
{
    return sOnline;
}

uint32_t OLED_GetLastError(void)
{
    return sLastError;
}

uint32_t OLED_GetErrorCount(void)
{
    return sErrorCount;
}
