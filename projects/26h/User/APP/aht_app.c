#include "aht_app.h"

static aht20_handle_t gs_aht20_handle;

HAL_StatusTypeDef bsp_asair_aht20_init(aht20_handle_t *handle)
{
    HAL_StatusTypeDef ret = HAL_OK;
    
    if (handle == NULL) {
        my_printf("Invalid AHT20 handle");
        return HAL_ERROR;
    }
    
    /* 初始化AHT20 */
    if (aht20_init(handle) != 0) {
        my_printf("Failed to initialize AHT20");
        handle = NULL;
        return HAL_ERROR;
    }
    
    my_printf("AHT20 initialized successfully");
    return ret;
}
HAL_StatusTypeDef bsp_aht20_init(void)
{
	HAL_StatusTypeDef ret = HAL_OK;
	
	DRIVER_AHT20_LINK_INIT(&gs_aht20_handle, aht20_handle_t);
  DRIVER_AHT20_LINK_IIC_INIT(&gs_aht20_handle, aht20_interface_iic_init);
  DRIVER_AHT20_LINK_IIC_DEINIT(&gs_aht20_handle, aht20_interface_iic_deinit);
  DRIVER_AHT20_LINK_IIC_READ_CMD(&gs_aht20_handle, aht20_interface_iic_read_cmd);
  DRIVER_AHT20_LINK_IIC_WRITE_CMD(&gs_aht20_handle, aht20_interface_iic_write_cmd);
  DRIVER_AHT20_LINK_DELAY_MS(&gs_aht20_handle, aht20_interface_delay_ms);
  DRIVER_AHT20_LINK_DEBUG_PRINT(&gs_aht20_handle, aht20_interface_debug_print);
	
	ret = bsp_asair_aht20_init(&gs_aht20_handle);
	if(ret!=HAL_OK)
	{
		my_printf("AHT20 initialization failed");
	}
	my_printf( "AHT20 initialized successfully");
	return ret;
}
HAL_StatusTypeDef bsp_asair_aht20_read(aht20_handle_t *handle, float *temperature, uint8_t *humidity)
{
    uint32_t temperature_raw;
    uint32_t humidity_raw;
    
    if (handle == NULL || temperature == NULL || humidity == NULL) {
        return HAL_ERROR;
    }
    
    if (aht20_read_temperature_humidity(handle, &temperature_raw, temperature, 
                                      &humidity_raw, humidity) != 0) {
        return HAL_ERROR;
    }
    
    return HAL_OK;
}
HAL_StatusTypeDef bsp_aht20_read(float *temperature, uint8_t *humidity)
{
	 HAL_StatusTypeDef ret;
	 if(temperature ==NULL || humidity ==NULL)
	 {
		 my_printf("Invalid parameters for AHT20 read");
		 return HAL_ERROR;
	 }
	 if(gs_aht20_handle.inited!=1)
	 {
		 my_printf("AHT20 not initialized");
		 return HAL_ERROR;
	 }
	 ret = bsp_asair_aht20_read(&gs_aht20_handle, temperature, humidity);
	  if (ret != HAL_OK) {
			my_printf("Failed to read AHT20 data");
			return HAL_ERROR;
		}
		my_printf("AHT20 read: temperature=%.1f°C, humidity=%d%\r\n", *temperature, *humidity);
		return HAL_OK;
}
HAL_StatusTypeDef bsp_asair_aht20_deinit(aht20_handle_t *handle)
{
    if (handle == NULL) {
        return HAL_ERROR;
    }
    
    if (aht20_deinit(handle) != 0) {
        return HAL_ERROR;
    }
    
    handle = NULL;
    
    return HAL_OK;
}
/**
 * @brief  反初始化AHT20设备
 * @return HAL_StatusTypeDef: 
 *         - HAL_OK: 反初始化成功
 *         - HAL_ERROR: 反初始化失败
 */
HAL_StatusTypeDef bsp_aht20_deinit(void)
{
    HAL_StatusTypeDef ret;

    /* 检查设备是否已初始化 */
    if (gs_aht20_handle.inited != 1) {
        my_printf("AHT20 already deinitialized");
        return HAL_OK;
    }

    /* 反初始化设备 */
    ret = bsp_asair_aht20_deinit(&gs_aht20_handle);
    if (ret != HAL_OK) {
         my_printf("Failed to deinitialize AHT20");
        return HAL_ERROR;
    }
		my_printf("AHT20 deinitialized successfully");
		return HAL_OK;
}
void aht20_task(MultiTimer *timer, void *userData)
{
	 float temperature = 0;
    uint8_t humidity = 0;
	
	 bsp_aht20_read(&temperature,&humidity);
}
