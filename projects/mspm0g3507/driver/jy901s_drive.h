#ifndef __JY901S_DRIVE_H__
#define __JY901S_DRIVE_H__

#include <stdbool.h>
#include <stdint.h>

#define JY901S_FRAME_LEN                 11U
#define JY901S_FRAME_HEAD                0x55U

#define JY901S_FRAME_TIME                0x50U
#define JY901S_FRAME_ACC                 0x51U
#define JY901S_FRAME_GYRO                0x52U
#define JY901S_FRAME_ANGLE               0x53U
#define JY901S_FRAME_MAG                 0x54U

#define JY901S_REG_SAVE                  0x00U
#define JY901S_REG_CALSW                 0x01U
#define JY901S_REG_RSW                   0x02U
#define JY901S_REG_RRATE                 0x03U
#define JY901S_REG_BAUD                  0x04U
#define JY901S_REG_AXOFFSET              0x05U
#define JY901S_REG_AYOFFSET              0x06U
#define JY901S_REG_AZOFFSET              0x07U
#define JY901S_REG_HXOFFSET              0x0BU
#define JY901S_REG_HYOFFSET              0x0CU
#define JY901S_REG_HZOFFSET              0x0DU
#define JY901S_REG_MAGRANGX              0x1CU
#define JY901S_REG_MAGRANGY              0x1DU
#define JY901S_REG_MAGRANGZ              0x1EU
#define JY901S_REG_BANDWIDTH             0x1FU
#define JY901S_REG_ORIENT                0x23U
#define JY901S_REG_AXIS6                 0x24U
#define JY901S_REG_READADDR              0x27U
#define JY901S_REG_KEY                   0x69U

#define JY901S_KEY_UNLOCK                0xB588U
#define JY901S_SAVE_PARAM                0x0000U

#define JY901S_CALSW_NORMAL              0x0000U
#define JY901S_CALSW_ACC_GYRO            0x0001U
#define JY901S_CALSW_MAG                 0x0002U
#define JY901S_CALSW_Z_ANGLE_ZERO        0x0004U
#define JY901S_CALSW_REFERENCE_ANGLE     0x0008U

#define JY901S_RSW_TIME                  0x0001U
#define JY901S_RSW_ACC                   0x0002U
#define JY901S_RSW_GYRO                  0x0004U
#define JY901S_RSW_ANGLE                 0x0008U
#define JY901S_RSW_MAG                   0x0010U
#define JY901S_RSW_PORT                  0x0020U
#define JY901S_RSW_PRESSURE              0x0040U
#define JY901S_RSW_GPS                   0x0080U
#define JY901S_RSW_VELOCITY              0x0100U
#define JY901S_RSW_QUATERNION            0x0200U
#define JY901S_RSW_GPS_ACCURACY          0x0400U

#define JY901S_RRATE_0_2HZ               0x01U
#define JY901S_RRATE_0_5HZ               0x02U
#define JY901S_RRATE_1HZ                 0x03U
#define JY901S_RRATE_2HZ                 0x04U
#define JY901S_RRATE_5HZ                 0x05U
#define JY901S_RRATE_10HZ                0x06U
#define JY901S_RRATE_20HZ                0x07U
#define JY901S_RRATE_50HZ                0x08U
#define JY901S_RRATE_100HZ               0x09U

#define JY901S_ALGORITHM_9_AXIS          0x0000U
#define JY901S_ALGORITHM_6_AXIS          0x0001U

#define JY901S_UPDATE_TIME               0x0001U
#define JY901S_UPDATE_ACC                0x0002U
#define JY901S_UPDATE_GYRO               0x0004U
#define JY901S_UPDATE_ANGLE              0x0008U
#define JY901S_UPDATE_MAG                0x0010U

typedef void (*jy901s_write_byte_func_t)(uint8_t byte);

typedef struct {
    float roll;
    float pitch;
    float yaw;
} jy901s_angle_t;

typedef struct {
    int16_t x;
    int16_t y;
    int16_t z;
} jy901s_axis_raw_t;

typedef struct {
    uint8_t year;
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
    uint16_t ms;
} jy901s_time_t;

typedef struct {
    jy901s_time_t time;
    jy901s_axis_raw_t acc_raw;
    jy901s_axis_raw_t gyro_raw;
    jy901s_axis_raw_t mag_raw;
    jy901s_angle_t angle;
    int16_t temperature_raw;
    uint16_t version;
    uint16_t update_flags;
    uint32_t frame_ok;
    uint32_t frame_error;
} jy901s_data_t;

void jy901s_init(jy901s_write_byte_func_t write_byte);
void jy901s_set_write_byte_func(jy901s_write_byte_func_t write_byte);
void jy901s_reset_parser(void);
void jy901s_input_byte(uint8_t byte);
void jy901s_input_buffer(const uint8_t *buffer, uint16_t length);

uint8_t jy901s_get_angle(jy901s_angle_t *angle);
const jy901s_data_t *jy901s_get_data(void);

bool jy901s_write_reg(uint8_t reg, uint16_t value);
bool jy901s_read_reg(uint8_t start_reg, uint8_t read_count);
bool jy901s_unlock(void);
bool jy901s_save(void);
bool jy901s_set_output_content(uint16_t output_mask);
bool jy901s_set_output_angle_only(void);
bool jy901s_set_report_rate(uint8_t rate);
bool jy901s_set_algorithm_9_axis(void);
bool jy901s_set_algorithm_6_axis(void);
bool jy901s_start_mag_calibration(void);
bool jy901s_stop_calibration(void);
bool jy901s_stop_mag_calibration_and_save(void);
bool jy901s_set_reference_angle(void);
bool jy901s_z_angle_zero(void);

#endif
