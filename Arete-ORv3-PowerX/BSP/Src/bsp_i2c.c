#include "bsp_i2c.h"
#include "bsp_config.h"

#include <stddef.h>

extern I2C_HandleTypeDef BSP_I2C_SHELF_HANDLE;
extern I2C_HandleTypeDef BSP_I2C_BOARD_HANDLE;

static I2C_HandleTypeDef *const i2c_map[BSP_I2C_BUS_COUNT] =
{
    [BSP_I2C_SHELF] = &BSP_I2C_SHELF_HANDLE,
    [BSP_I2C_BOARD] = &BSP_I2C_BOARD_HANDLE
};

static bool BSP_I2C_IsValidAddress(uint8_t address)
{
    return (address >= 0x08U) && (address <= 0x77U);
}

static bool BSP_I2C_IsValidTimeout(uint32_t timeout_ms)
{
    return (timeout_ms > 0U) && (timeout_ms != HAL_MAX_DELAY);
}

static bool BSP_I2C_IsValidMemAddress(
    uint16_t mem_address,
    uint16_t mem_address_size)
{
    if (mem_address_size == I2C_MEMADD_SIZE_8BIT)
    {
        return mem_address <= 0xFFU;
    }

    return mem_address_size == I2C_MEMADD_SIZE_16BIT;
}

static uint16_t BSP_I2C_ToHALAddress(uint8_t address)
{
    return (uint16_t)((uint16_t)address << 1U);
}

I2C_HandleTypeDef *BSP_I2C_GetHandle(BSP_I2C_Bus_t bus)
{
    if ((uint32_t)bus >= BSP_I2C_BUS_COUNT)
    {
        return NULL;
    }

    return i2c_map[bus];
}

bool BSP_I2C_IsAvailable(BSP_I2C_Bus_t bus)
{
    I2C_HandleTypeDef *handle = BSP_I2C_GetHandle(bus);

    if ((handle == NULL) || (handle->Instance == NULL))
    {
        return false;
    }

    if (handle->Init.AddressingMode != I2C_ADDRESSINGMODE_7BIT)
    {
        return false;
    }

    if (handle->Init.Timing == 0U)
    {
        return false;
    }

    return HAL_I2C_GetState(handle) != HAL_I2C_STATE_RESET;
}

bool BSP_I2C_Init(void)
{
    I2C_HandleTypeDef *shelf;
    I2C_HandleTypeDef *board;

    if (!BSP_I2C_IsAvailable(BSP_I2C_SHELF) ||
        !BSP_I2C_IsAvailable(BSP_I2C_BOARD))
    {
        return false;
    }

    shelf = BSP_I2C_GetHandle(BSP_I2C_SHELF);
    board = BSP_I2C_GetHandle(BSP_I2C_BOARD);

    if ((shelf == board) ||
        (shelf->Instance == board->Instance))
    {
        return false;
    }

    if ((HAL_I2C_GetState(shelf) != HAL_I2C_STATE_READY) ||
        (HAL_I2C_GetState(board) != HAL_I2C_STATE_READY))
    {
        return false;
    }

    return true;
}

HAL_StatusTypeDef BSP_I2C_IsDeviceReady(
    BSP_I2C_Bus_t bus,
    uint8_t address,
    uint32_t trials,
    uint32_t timeout_ms)
{
    if (!BSP_I2C_IsAvailable(bus) ||
        !BSP_I2C_IsValidAddress(address) ||
        !BSP_I2C_IsValidTimeout(timeout_ms) ||
        (trials == 0U))
    {
        return HAL_ERROR;
    }

    return HAL_I2C_IsDeviceReady(
        BSP_I2C_GetHandle(bus),
        BSP_I2C_ToHALAddress(address),
        trials,
        timeout_ms);
}

HAL_StatusTypeDef BSP_I2C_Read(
    BSP_I2C_Bus_t bus,
    uint8_t address,
    uint8_t *data,
    uint16_t size,
    uint32_t timeout_ms)
{
    if (!BSP_I2C_IsAvailable(bus) ||
        !BSP_I2C_IsValidAddress(address) ||
        !BSP_I2C_IsValidTimeout(timeout_ms) ||
        (data == NULL) ||
        (size == 0U))
    {
        return HAL_ERROR;
    }

    return HAL_I2C_Master_Receive(
        BSP_I2C_GetHandle(bus),
        BSP_I2C_ToHALAddress(address),
        data,
        size,
        timeout_ms);
}

HAL_StatusTypeDef BSP_I2C_Write(
    BSP_I2C_Bus_t bus,
    uint8_t address,
    const uint8_t *data,
    uint16_t size,
    uint32_t timeout_ms)
{
    if (!BSP_I2C_IsAvailable(bus) ||
        !BSP_I2C_IsValidAddress(address) ||
        !BSP_I2C_IsValidTimeout(timeout_ms) ||
        (data == NULL) ||
        (size == 0U))
    {
        return HAL_ERROR;
    }

    return HAL_I2C_Master_Transmit(
        BSP_I2C_GetHandle(bus),
        BSP_I2C_ToHALAddress(address),
        (uint8_t *)data,
        size,
        timeout_ms);
}

HAL_StatusTypeDef BSP_I2C_MemRead(
    BSP_I2C_Bus_t bus,
    uint8_t address,
    uint16_t mem_address,
    uint16_t mem_address_size,
    uint8_t *data,
    uint16_t size,
    uint32_t timeout_ms)
{
    if (!BSP_I2C_IsAvailable(bus) ||
        !BSP_I2C_IsValidAddress(address) ||
        !BSP_I2C_IsValidTimeout(timeout_ms) ||
        !BSP_I2C_IsValidMemAddress(mem_address, mem_address_size) ||
        (data == NULL) ||
        (size == 0U))
    {
        return HAL_ERROR;
    }

    return HAL_I2C_Mem_Read(
        BSP_I2C_GetHandle(bus),
        BSP_I2C_ToHALAddress(address),
        mem_address,
        mem_address_size,
        data,
        size,
        timeout_ms);
}

HAL_StatusTypeDef BSP_I2C_MemWrite(
    BSP_I2C_Bus_t bus,
    uint8_t address,
    uint16_t mem_address,
    uint16_t mem_address_size,
    const uint8_t *data,
    uint16_t size,
    uint32_t timeout_ms)
{
    if (!BSP_I2C_IsAvailable(bus) ||
        !BSP_I2C_IsValidAddress(address) ||
        !BSP_I2C_IsValidTimeout(timeout_ms) ||
        !BSP_I2C_IsValidMemAddress(mem_address, mem_address_size) ||
        (data == NULL) ||
        (size == 0U))
    {
        return HAL_ERROR;
    }

    return HAL_I2C_Mem_Write(
        BSP_I2C_GetHandle(bus),
        BSP_I2C_ToHALAddress(address),
        mem_address,
        mem_address_size,
        (uint8_t *)data,
        size,
        timeout_ms);
}
