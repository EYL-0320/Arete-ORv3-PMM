#ifndef BSP_I2C_H
#define BSP_I2C_H

#include <stdbool.h>
#include <stdint.h>
#include "stm32h5xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    BSP_I2C_SHELF = 0,
    BSP_I2C_BOARD,
    BSP_I2C_BUS_COUNT
} BSP_I2C_Bus_t;

bool BSP_I2C_Init(void);

bool BSP_I2C_IsAvailable(BSP_I2C_Bus_t bus);

I2C_HandleTypeDef *BSP_I2C_GetHandle(BSP_I2C_Bus_t bus);

HAL_StatusTypeDef BSP_I2C_IsDeviceReady(
    BSP_I2C_Bus_t bus,
    uint8_t address,
    uint32_t trials,
    uint32_t timeout_ms);

HAL_StatusTypeDef BSP_I2C_Read(
    BSP_I2C_Bus_t bus,
    uint8_t address,
    uint8_t *data,
    uint16_t size,
    uint32_t timeout_ms);

HAL_StatusTypeDef BSP_I2C_Write(
    BSP_I2C_Bus_t bus,
    uint8_t address,
    const uint8_t *data,
    uint16_t size,
    uint32_t timeout_ms);

HAL_StatusTypeDef BSP_I2C_MemRead(
    BSP_I2C_Bus_t bus,
    uint8_t address,
    uint16_t mem_address,
    uint16_t mem_address_size,
    uint8_t *data,
    uint16_t size,
    uint32_t timeout_ms);

HAL_StatusTypeDef BSP_I2C_MemWrite(
    BSP_I2C_Bus_t bus,
    uint8_t address,
    uint16_t mem_address,
    uint16_t mem_address_size,
    const uint8_t *data,
    uint16_t size,
    uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif /* BSP_I2C_H */
