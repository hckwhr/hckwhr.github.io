#include "bno08x_hal.h"

#include <stddef.h>
#include <string.h>

#include <ti/iqmath/include/IQmathLib.h>

#include "ti_msp_dl_config.h"

#define BNO080_PORT_TIMEOUT_LOOPS      4000000UL
#define BNO080_PACKET_MAX_LENGTH             128U
#define BNO080_I2C_READ_CHUNK_LENGTH           8U
#define BNO080_CHANNEL_EXECUTABLE               1U
#define BNO080_CHANNEL_CONTROL                  2U
#define BNO080_CHANNEL_REPORTS                  3U
#define BNO080_EXECUTABLE_RESET_COMPLETE      0x01U
#define BNO080_REPORT_PRODUCT_ID              0xF8U
#define BNO080_REPORT_PRODUCT_ID_REQUEST      0xF9U
#define BNO080_REPORT_BASE_TIMESTAMP          0xFBU
#define BNO080_REPORT_SET_FEATURE             0xFDU
#define BNO080_REPORT_ROTATION_VECTOR         0x05U
#define BNO080_RESET_LOW_MS                     20U
#define BNO080_RESET_BOOT_MS                   100U
#define BNO080_RESET_WAIT_TRIES                100U
#define BNO080_RESET_DRAIN_MAX_PACKETS          16U
#define BNO080_Q14_TO_Q24_SCALE                    1024L
#define BNO080_RAD_TO_DEG_IQ15 _IQ15(57.29577951308232)

static uint8_t bno080_address;
static uint8_t bno080_sequence[6];
static uint8_t bno080_header[4];
static uint8_t bno080_payload[BNO080_PACKET_MAX_LENGTH - 4U];
static uint16_t bno080_payload_length;
static uint8_t bno080_init_stage;

static uint32_t bno080_last_i2c_status;
static uint16_t bno080_last_requested;
static uint16_t bno080_last_transferred;

static void bno080_recover_controller(void)
{
    DL_I2C_disableController(IMU_INST);
    DL_I2C_resetControllerTransfer(IMU_INST);
    DL_I2C_flushControllerTXFIFO(IMU_INST);
    DL_I2C_flushControllerRXFIFO(IMU_INST);
    DL_I2C_enableController(IMU_INST);
    delay_cycles((CPUCLK_FREQ / IMU_BUS_SPEED_HZ) + 1U);
}

static bool bno080_wait_for_idle(void)
{
    uint32_t loops = BNO080_PORT_TIMEOUT_LOOPS;

    while (loops-- > 0U) {
        uint32_t status = DL_I2C_getControllerStatus(IMU_INST);

        if ((status & DL_I2C_CONTROLLER_STATUS_ERROR) != 0U) {
            bno080_last_i2c_status = status;
            return false;
        }
        if ((status & DL_I2C_CONTROLLER_STATUS_BUSY) == 0U) {
            return true;
        }
    }

    bno080_last_i2c_status = DL_I2C_getControllerStatus(IMU_INST);
    return false;
}

static bool bno080_i2c_write(uint8_t address, const uint8_t *data,
                             uint16_t length)
{
    uint16_t sent;
    uint32_t loops = BNO080_PORT_TIMEOUT_LOOPS;

    if ((data == NULL) || (length == 0U)) {
        return false;
    }

    bno080_last_i2c_status = 0U;
    bno080_last_requested = length;
    bno080_last_transferred = 0U;

    DL_I2C_resetControllerTransfer(IMU_INST);
    DL_I2C_flushControllerTXFIFO(IMU_INST);
    sent = (uint16_t)DL_I2C_fillControllerTXFIFO(
        IMU_INST, data, length);
    bno080_last_transferred = sent;

    DL_I2C_startControllerTransfer(
        IMU_INST, address, DL_I2C_CONTROLLER_DIRECTION_TX, length);

    while ((sent < length) && (loops-- > 0U)) {
        uint32_t status = DL_I2C_getControllerStatus(IMU_INST);

        if ((status & DL_I2C_CONTROLLER_STATUS_ERROR) != 0U) {
            bno080_last_i2c_status = status;
            bno080_recover_controller();
            return false;
        }
        if ((status & DL_I2C_CONTROLLER_STATUS_BUSY) == 0U) {
            break;
        }
        if (!DL_I2C_isControllerTXFIFOFull(IMU_INST)) {
            uint16_t filled = (uint16_t)DL_I2C_fillControllerTXFIFO(
                IMU_INST, &data[sent], (uint16_t)(length - sent));

            sent = (uint16_t)(sent + filled);
            bno080_last_transferred = sent;
        }
    }

    if (sent != length) {
        bno080_last_i2c_status = DL_I2C_getControllerStatus(IMU_INST);
        bno080_recover_controller();
        return false;
    }

    if (!bno080_wait_for_idle()) {
        bno080_recover_controller();
        return false;
    }

    return true;
}

static bool bno080_i2c_receive(uint8_t address, uint8_t *data,
                               uint16_t length,
                               DL_I2C_CONTROLLER_START start,
                               DL_I2C_CONTROLLER_STOP stop,
                               DL_I2C_CONTROLLER_ACK ack,
                               bool newTransaction)
{
    uint16_t received = 0U;
    uint32_t loops = BNO080_PORT_TIMEOUT_LOOPS;

    if ((data == NULL) || (length == 0U)) {
        return false;
    }

    bno080_last_i2c_status = 0U;
    bno080_last_requested = length;
    bno080_last_transferred = 0U;

    if (newTransaction) {
        DL_I2C_resetControllerTransfer(IMU_INST);
    }
    DL_I2C_flushControllerRXFIFO(IMU_INST);
    DL_I2C_startControllerTransferAdvanced(
        IMU_INST, address, DL_I2C_CONTROLLER_DIRECTION_RX,
        length, start, stop, ack);

    while ((received < length) && (loops-- > 0U)) {
        uint32_t status = DL_I2C_getControllerStatus(IMU_INST);

        if ((status & DL_I2C_CONTROLLER_STATUS_ERROR) != 0U) {
            bno080_last_i2c_status = status;
            bno080_recover_controller();
            return false;
        }
        if (!DL_I2C_isControllerRXFIFOEmpty(IMU_INST)) {
            data[received++] = DL_I2C_receiveControllerData(IMU_INST);
            bno080_last_transferred = received;
        }
    }

    if (received != length) {
        bno080_last_i2c_status = DL_I2C_getControllerStatus(IMU_INST);
        bno080_recover_controller();
        return false;
    }

    if (!bno080_wait_for_idle()) {
        bno080_recover_controller();
        return false;
    }

    return true;
}

static bool bno080_i2c_read_begin(uint8_t address, uint8_t *data,
                                  uint16_t length)
{
    return bno080_i2c_receive(
        address, data, length,
        DL_I2C_CONTROLLER_START_ENABLE,
        DL_I2C_CONTROLLER_STOP_DISABLE,
        DL_I2C_CONTROLLER_ACK_ENABLE, true);
}

static bool bno080_i2c_read_continue(uint8_t address, uint8_t *data,
                                     uint16_t length, bool finish)
{
    return bno080_i2c_receive(
        address, data, length,
        DL_I2C_CONTROLLER_START_DISABLE,
        finish ? DL_I2C_CONTROLLER_STOP_ENABLE
               : DL_I2C_CONTROLLER_STOP_DISABLE,
        finish ? DL_I2C_CONTROLLER_ACK_DISABLE
               : DL_I2C_CONTROLLER_ACK_ENABLE,
        false);
}

static bool bno080_i2c_read_finish(void)
{
    bno080_last_i2c_status = 0U;
    bno080_last_requested = 0U;
    bno080_last_transferred = 0U;

    DL_I2C_startControllerTransferAdvanced(
        IMU_INST, 0U, DL_I2C_CONTROLLER_DIRECTION_TX, 0U,
        DL_I2C_CONTROLLER_START_DISABLE,
        DL_I2C_CONTROLLER_STOP_ENABLE,
        DL_I2C_CONTROLLER_ACK_DISABLE);

    if (!bno080_wait_for_idle()) {
        bno080_recover_controller();
        return false;
    }
    return true;
}

static void bno080_reset(bool releaseReset)
{
    if (releaseReset) {
        DL_GPIO_setPins(BNO_RST_PORT, BNO_RST_PIN_RST_PIN);
    }
    else {
        DL_GPIO_clearPins(BNO_RST_PORT, BNO_RST_PIN_RST_PIN);
    }
}

static bool bno080_int_active(void)
{
    return (DL_GPIO_readPins(
                BNO_INT_PORT, BNO_INT_PIN_INT_PIN) == 0U);
}

static void bno080_delay_ms(uint32_t delayMs)
{
    while (delayMs-- > 0U) {
        delay_cycles(CPUCLK_FREQ / 1000U);
    }
}

static int16_t bno080_make_i16(uint8_t low, uint8_t high)
{
    return (int16_t)((uint16_t)low | ((uint16_t)high << 8));
}

static _iq24 bno080_q14_to_iq24(int16_t value)
{
    return (_iq24)((int32_t)value * BNO080_Q14_TO_Q24_SCALE);
}

static float bno080_iq24_rad_to_degrees(_iq24 radians)
{
    _iq15 degrees = _IQ15mpy(
        _IQ24toIQ15(radians), BNO080_RAD_TO_DEG_IQ15);

    return _IQ15toF(degrees);
}

static bool bno080_read_packet(void)
{
    uint16_t packetLength;
    uint16_t payloadLength;
    uint16_t consumed = 0U;
    uint16_t storedLength;

    if (!bno080_i2c_read_begin(
            bno080_address, bno080_header, sizeof(bno080_header))) {
        return false;
    }

    packetLength = (uint16_t)((uint16_t)bno080_header[0] |
                              ((uint16_t)bno080_header[1] << 8));
    packetLength &= 0x7FFFU;
    if (packetLength < sizeof(bno080_header)) {
        (void)bno080_i2c_read_finish();
        return false;
    }

    payloadLength =
        (uint16_t)(packetLength - sizeof(bno080_header));
    storedLength = payloadLength;
    if (storedLength > sizeof(bno080_payload)) {
        storedLength = sizeof(bno080_payload);
    }
    bno080_payload_length = storedLength;

    if ((payloadLength == 0U) && !bno080_i2c_read_finish()) {
        return false;
    }

    while (consumed < payloadLength) {
        uint8_t packet[BNO080_I2C_READ_CHUNK_LENGTH];
        uint16_t chunkLength =
            (uint16_t)(payloadLength - consumed);
        uint16_t copyLength = 0U;
        bool finish;

        if (chunkLength > BNO080_I2C_READ_CHUNK_LENGTH) {
            chunkLength = BNO080_I2C_READ_CHUNK_LENGTH;
        }
        finish =
            ((uint16_t)(consumed + chunkLength) == payloadLength);

        if (!bno080_i2c_read_continue(
                bno080_address, packet, chunkLength, finish)) {
            return false;
        }

        if (consumed < storedLength) {
            copyLength = (uint16_t)(storedLength - consumed);
            if (copyLength > chunkLength) {
                copyLength = chunkLength;
            }
            memcpy(&bno080_payload[consumed], packet, copyLength);
        }
        consumed = (uint16_t)(consumed + chunkLength);
    }

    return true;
}

static bool bno080_send_packet(uint8_t channel,
                               const uint8_t *payload,
                               uint8_t payloadLength)
{
    uint8_t packet[21];
    uint16_t packetLength =
        (uint16_t)(payloadLength + 4U);

    if ((payload == NULL) ||
        (payloadLength > (sizeof(packet) - 4U)) ||
        (channel >= 6U)) {
        return false;
    }

    packet[0] = (uint8_t)(packetLength & 0xFFU);
    packet[1] = (uint8_t)(packetLength >> 8);
    packet[2] = channel;
    packet[3] = bno080_sequence[channel]++;
    memcpy(&packet[4], payload, payloadLength);

    return bno080_i2c_write(
        bno080_address, packet, packetLength);
}

static bool bno080_process_startup_packets(bool *resetComplete)
{
    uint8_t packetCount = 0U;
    uint8_t quietCount = 0U;
    uint8_t tries;

    *resetComplete = false;

    for (tries = 0U; tries < BNO080_RESET_WAIT_TRIES; tries++) {
        if (bno080_int_active()) {
            quietCount = 0U;
            if ((packetCount >= BNO080_RESET_DRAIN_MAX_PACKETS) ||
                !bno080_read_packet()) {
                return false;
            }
            packetCount++;

            if ((bno080_header[2] == BNO080_CHANNEL_EXECUTABLE) &&
                (bno080_payload_length > 0U) &&
                (bno080_payload[0] ==
                 BNO080_EXECUTABLE_RESET_COMPLETE)) {
                *resetComplete = true;
            }
            if ((bno080_header[2] == BNO080_CHANNEL_CONTROL) &&
                (bno080_payload_length > 0U) &&
                (bno080_payload[0] == BNO080_REPORT_PRODUCT_ID)) {
                return true;
            }
            continue;
        }

        if (*resetComplete) {
            quietCount++;
            if (quietCount >= 3U) {
                return false;
            }
        }
        bno080_delay_ms(10U);
    }

    return false;
}

static bool bno080_request_product_id(void)
{
    const uint8_t request[2] = {
        BNO080_REPORT_PRODUCT_ID_REQUEST, 0U
    };
    uint8_t tries;

    bno080_init_stage = BNO080_INIT_STAGE_PRODUCT_SEND;
    if (!bno080_send_packet(
            BNO080_CHANNEL_CONTROL, request, sizeof(request))) {
        return false;
    }

    bno080_init_stage = BNO080_INIT_STAGE_PRODUCT_WAIT;
    for (tries = 0U; tries < BNO080_RESET_WAIT_TRIES; tries++) {
        if (bno080_int_active() &&
            bno080_read_packet() &&
            (bno080_header[2] == BNO080_CHANNEL_CONTROL) &&
            (bno080_payload_length > 0U) &&
            (bno080_payload[0] == BNO080_REPORT_PRODUCT_ID)) {
            return true;
        }
        bno080_delay_ms(10U);
    }

    return false;
}

static bool bno080_enable_rotation_vector(uint16_t intervalMs)
{
    uint8_t payload[17] = {0};
    uint32_t intervalUs = (uint32_t)intervalMs * 1000U;

    payload[0] = BNO080_REPORT_SET_FEATURE;
    payload[1] = BNO080_REPORT_ROTATION_VECTOR;
    payload[5] = (uint8_t)(intervalUs & 0xFFU);
    payload[6] = (uint8_t)((intervalUs >> 8) & 0xFFU);
    payload[7] = (uint8_t)((intervalUs >> 16) & 0xFFU);
    payload[8] = (uint8_t)((intervalUs >> 24) & 0xFFU);

    return bno080_send_packet(
        BNO080_CHANNEL_CONTROL, payload, sizeof(payload));
}

static bool bno080_decode_rotation_vector(BNO080_Euler *euler)
{
    const uint8_t reportStart = 5U;
    _iq24 x;
    _iq24 y;
    _iq24 z;
    _iq24 w;
    _iq24 normSquared;
    _iq24 norm;
    _iq24 sinp;
    _iq24 term;
    _iq24 rollRadians;
    _iq24 pitchRadians;
    _iq24 yawRadians;

    if ((euler == NULL) ||
        (bno080_payload_length < 17U) ||
        (bno080_payload[0] != BNO080_REPORT_BASE_TIMESTAMP) ||
        (bno080_payload[reportStart] !=
         BNO080_REPORT_ROTATION_VECTOR)) {
        return false;
    }

    x = bno080_q14_to_iq24(bno080_make_i16(
            bno080_payload[9], bno080_payload[10]));
    y = bno080_q14_to_iq24(bno080_make_i16(
            bno080_payload[11], bno080_payload[12]));
    z = bno080_q14_to_iq24(bno080_make_i16(
            bno080_payload[13], bno080_payload[14]));
    w = bno080_q14_to_iq24(bno080_make_i16(
            bno080_payload[15], bno080_payload[16]));

    normSquared = _IQ24mpy(x, x) + _IQ24mpy(y, y) +
                  _IQ24mpy(z, z) + _IQ24mpy(w, w);
    if (normSquared <= 0) {
        return false;
    }

    norm = _IQ24sqrt(normSquared);
    if (norm <= 0) {
        return false;
    }

    x = _IQ24div(x, norm);
    y = _IQ24div(y, norm);
    z = _IQ24div(z, norm);
    w = _IQ24div(w, norm);

    term = _IQ24mpy(w, y) - _IQ24mpy(z, x);
    sinp = term + term;
    if (sinp > _IQ24(1.0)) {
        sinp = _IQ24(1.0);
    }
    else if (sinp < _IQ24(-1.0)) {
        sinp = _IQ24(-1.0);
    }

    term = _IQ24mpy(w, x) + _IQ24mpy(y, z);
    rollRadians = _IQ24atan2(
        term + term,
        _IQ24(1.0) -
            (_IQ24mpy(x, x) + _IQ24mpy(y, y)) * 2);
    pitchRadians = _IQ24asin(sinp);
    term = _IQ24mpy(w, z) + _IQ24mpy(x, y);
    yawRadians = _IQ24atan2(
        term + term,
        _IQ24(1.0) -
            (_IQ24mpy(y, y) + _IQ24mpy(z, z)) * 2);

    euler->roll = bno080_iq24_rad_to_degrees(rollRadians);
    euler->pitch = bno080_iq24_rad_to_degrees(pitchRadians);
    euler->yaw = bno080_iq24_rad_to_degrees(yawRadians);
    euler->accuracy = bno080_payload[7] & 0x03U;

    return true;
}

bool BNO080_Init(uint8_t address, uint16_t reportIntervalMs)
{
    bool productIdSeen;
    bool resetCompleteSeen;

    bno080_address = address;
    memset(bno080_sequence, 0, sizeof(bno080_sequence));
    bno080_payload_length = 0U;
    bno080_init_stage = BNO080_INIT_STAGE_STARTUP;
    bno080_last_i2c_status = 0U;
    bno080_last_requested = 0U;
    bno080_last_transferred = 0U;

    bno080_reset(false);
    bno080_delay_ms(BNO080_RESET_LOW_MS);
    bno080_reset(true);
    bno080_delay_ms(BNO080_RESET_BOOT_MS);

    productIdSeen =
        bno080_process_startup_packets(&resetCompleteSeen);
    if (!productIdSeen && !resetCompleteSeen &&
        !bno080_request_product_id()) {
        return false;
    }

    bno080_init_stage = BNO080_INIT_STAGE_ENABLE_REPORT;
    if (!bno080_enable_rotation_vector(reportIntervalMs)) {
        return false;
    }

    bno080_init_stage = BNO080_INIT_STAGE_READY;
    return true;
}

bool BNO080_Poll(BNO080_Euler *euler)
{
    if (!bno080_int_active()) {
        return false;
    }
    if (!bno080_read_packet()) {
        return false;
    }
    if (bno080_header[2] != BNO080_CHANNEL_REPORTS) {
        return false;
    }

    return bno080_decode_rotation_vector(euler);
}

bool BNO080_DataPending(void)
{
    return bno080_int_active();
}

uint8_t BNO080_GetInitStage(void)
{
    return bno080_init_stage;
}

uint32_t BNO080_GetI2CStatus(void)
{
    return bno080_last_i2c_status;
}

void BNO080_GetTransferCounts(uint16_t *requested,
                              uint16_t *transferred)
{
    if (requested != NULL) {
        *requested = bno080_last_requested;
    }
    if (transferred != NULL) {
        *transferred = bno080_last_transferred;
    }
}
