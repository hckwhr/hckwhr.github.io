#ifndef DRIVER_AHT20_H
#define DRIVER_AHT20_H

#include <stdint.h>
#include <stdio.h> // 例如为了 NULL 定义
#include "driver_aht20_interface.h" // 包含接口头文件，以便直接调用接口函数

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief aht20 句柄结构体定义
 */
typedef struct aht20_handle_s
{
	    uint8_t (*iic_init)(void);                                                 /**< point to an iic_init function address */
    uint8_t (*iic_deinit)(void);                                               /**< point to an iic_deinit function address */
    uint8_t (*iic_read_cmd)(uint8_t addr, uint8_t *buf, uint16_t len);         /**< point to an iic_read_cmd function address */
    uint8_t (*iic_write_cmd)(uint8_t addr, uint8_t *buf, uint16_t len);        /**< point to an iic_write_cmd function address */
    void (*delay_ms)(uint32_t ms);                                             /**< point to a delay_ms function address */
    void (*debug_print)(const char *const fmt, ...);                           /**< point to a debug_print function address */
    uint8_t inited;                               /**< inited 0 未初始化, 1 已初始化 */
} aht20_handle_t;

/**
 * @brief aht20 信息结构体定义
 */
typedef struct aht20_info_s
{
    char chip_name[32];          /**< 芯片名称 */
    char manufacturer_name[32];  /**< 制造商名称 */
	  char interface[8]; 
    float supply_voltage_min_v;  /**< 芯片最小供电电压 */
    float supply_voltage_max_v;  /**< 芯片最大供电电压 */
    float max_current_ma;        /**< 芯片最大电流 */
    float temperature_min;       /**< 芯片最小工作温度 */
    float temperature_max;       /**< 芯片最大工作温度 */
    uint32_t driver_version;     /**< 驱动版本 */
} aht20_info_t;

/**
 * @}
 */

/**
 * @defgroup aht20_link_driver aht20 link driver function
 * @brief    aht20 link driver modules
 * @ingroup  aht20_driver
 * @{
 */

/**
 * @brief     initialize aht20_handle_t structure
 * @param[in] HANDLE points to an aht20 handle structure
 * @param[in] STRUCTURE is aht20_handle_t
 * @note      none
 */
#define DRIVER_AHT20_LINK_INIT(HANDLE, STRUCTURE)      memset(HANDLE, 0, sizeof(STRUCTURE))

/**
 * @brief     link iic_init function
 * @param[in] HANDLE points to an aht20 handle structure
 * @param[in] FUC points to an iic_init function address
 * @note      none
 */
#define DRIVER_AHT20_LINK_IIC_INIT(HANDLE, FUC)        (HANDLE)->iic_init = FUC

/**
 * @brief     link iic_deinit function
 * @param[in] HANDLE points to an aht20 handle structure
 * @param[in] FUC points to an iic_deinit function address
 * @note      none
 */
#define DRIVER_AHT20_LINK_IIC_DEINIT(HANDLE, FUC)      (HANDLE)->iic_deinit = FUC

/**
 * @brief     link iic_read_cmd function
 * @param[in] HANDLE points to an aht20 handle structure
 * @param[in] FUC points to an iic_read_cmd function address
 * @note      none
 */
#define DRIVER_AHT20_LINK_IIC_READ_CMD(HANDLE, FUC)    (HANDLE)->iic_read_cmd = FUC

/**
 * @brief     link iic_write_cmd function
 * @param[in] HANDLE points to an aht20 handle structure
 * @param[in] FUC points to an iic_write_cmd function address
 * @note      none
 */
#define DRIVER_AHT20_LINK_IIC_WRITE_CMD(HANDLE, FUC)   (HANDLE)->iic_write_cmd = FUC

/**
 * @brief     link delay_ms function
 * @param[in] HANDLE points to an aht20 handle structure
 * @param[in] FUC points to a delay_ms function address
 * @note      none
 */
#define DRIVER_AHT20_LINK_DELAY_MS(HANDLE, FUC)        (HANDLE)->delay_ms = FUC

/**
 * @brief     link debug_print function
 * @param[in] HANDLE points to an aht20 handle structure
 * @param[in] FUC points to a debug_print function address
 * @note      none
 */
#define DRIVER_AHT20_LINK_DEBUG_PRINT(HANDLE, FUC)     (HANDLE)->debug_print = FUC

/**
 * @}
 */

/**
 * @defgroup aht20_base_driver aht20 base driver function
 * @brief    aht20 base driver modules
 * @ingroup  aht20_driver
 * @{
 */

/**
 * @brief      get chip's information
 * @param[out] *info points to an aht20 info structure
 * @return     status code
 *             - 0 success
 *             - 2 handle is NULL
 * @note       none
 */
uint8_t aht20_info(aht20_info_t *info);

/**
 * @brief     initialize the chip
 * @param[in] *handle points to an aht20 handle structure
 * @return    status code
 *            - 0 success
 *            - 1 iic failed
 *            - 2 handle is NULL
 *            - 3 linked functions is NULL
 *            - 4 read status failed
 *            - 5 reset reg failed
 * @note      none
 */
uint8_t aht20_init(aht20_handle_t *handle);

/**
 * @brief     close the chip
 * @param[in] *handle points to an aht20 handle structure
 * @return    status code
 *            - 0 success
 *            - 1 deinit failed
 *            - 2 handle is NULL
 *            - 3 handle is not initialized
 * @note      none
 */
uint8_t aht20_deinit(aht20_handle_t *handle);

/**
 * @brief      read the temperature and humidity data
 * @param[in]  *handle points to an aht20 handle structure
 * @param[out] *temperature_raw points to a raw temperature buffer
 * @param[out] *temperature_s points to a converted temperature buffer
 * @param[out] *humidity_raw points to a raw humidity buffer
 * @param[out] *humidity_s points to a converted humidity buffer
 * @return     status code
 *             - 0 success
 *             - 1 read temperature humidity failed
 *             - 2 handle is NULL
 *             - 3 handle is not initialized
 *             - 4 data is not ready
 *             - 5 crc is error
 * @note       none
 */
uint8_t aht20_read_temperature_humidity(aht20_handle_t *handle, uint32_t *temperature_raw, float *temperature_s,
                                        uint32_t *humidity_raw, uint8_t *humidity_s);

/**
 * @brief      read the temperature
 * @param[in]  *handle points to an aht20 handle structure
 * @param[out] *temperature_raw points to a raw temperature buffer
 * @param[out] *temperature_s points to a converted temperature buffer
 * @return     status code
 *             - 0 success
 *             - 1 read temperature failed
 *             - 2 handle is NULL
 *             - 3 handle is not initialized
 *             - 4 data is not ready
 *             - 5 crc is error
 * @note       none
 */
uint8_t aht20_read_temperature(aht20_handle_t *handle, uint32_t *temperature_raw, float *temperature_s);

/**
 * @brief      read the humidity data
 * @param[in]  *handle points to an aht20 handle structure
 * @param[out] *humidity_raw points to a raw humidity buffer
 * @param[out] *humidity_s points to a converted humidity buffer
 * @return     status code
 *             - 0 success
 *             - 1 read humidity failed
 *             - 2 handle is NULL
 *             - 3 handle is not initialized
 *             - 4 data is not ready
 *             - 5 crc is error
 * @note       none
 */
uint8_t aht20_read_humidity(aht20_handle_t *handle, uint32_t *humidity_raw, uint8_t *humidity_s);

/**
 * @}
 */

/**
 * @defgroup aht20_extend_driver aht20 extend driver function
 * @brief    aht20 extend driver modules
 * @ingroup  aht20_driver
 * @{
 */

/**
 * @brief     set the chip register
 * @param[in] *handle points to an aht20 handle structure
 * @param[in] *buf points to a data buffer
 * @param[in] len is the data buffer length
 * @return    status code
 *            - 0 success
 *            - 1 write failed
 *            - 2 handle is NULL
 *            - 3 handle is not initialized
 * @note      none
 */
uint8_t aht20_set_reg(aht20_handle_t *handle, uint8_t *buf, uint16_t len);

/**
 * @brief      get the chip register
 * @param[in]  *handle points to an aht20 handle structure
 * @param[out] *buf points to a data buffer
 * @param[in]  len is the data buffer length
 * @return     status code
 *             - 0 success
 *             - 1 read failed
 *             - 2 handle is NULL
 *             - 3 handle is not initialized
 * @note       none
 */
uint8_t aht20_get_reg(aht20_handle_t *handle, uint8_t *buf, uint16_t len);

/**
 * @}
 */

/**
 * @}
 */


#ifdef __cplusplus
}
#endif

#endif


