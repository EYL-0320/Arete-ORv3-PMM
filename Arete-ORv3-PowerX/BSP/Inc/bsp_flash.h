#ifndef BSP_FLASH_H
#define BSP_FLASH_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    BSP_FLASH_REGION_A = 0,
    BSP_FLASH_REGION_B,
    BSP_FLASH_REGION_COUNT
} BSP_Flash_Region_t;

typedef enum
{
    BSP_FLASH_OK = 0,
    BSP_FLASH_ERROR_INVALID_ARGUMENT,
    BSP_FLASH_ERROR_INVALID_REGION,
    BSP_FLASH_ERROR_OUT_OF_RANGE,
    BSP_FLASH_ERROR_ALIGNMENT,
    BSP_FLASH_ERROR_NOT_INITIALIZED,
    BSP_FLASH_ERROR_HW_DISABLED,
    BSP_FLASH_ERROR_BUSY,
    BSP_FLASH_ERROR_UNLOCK,
    BSP_FLASH_ERROR_LOCK,
    BSP_FLASH_ERROR_ERASE,
    BSP_FLASH_ERROR_PROGRAM,
    BSP_FLASH_ERROR_VERIFY,
    BSP_FLASH_ERROR_PROTECTION,
    BSP_FLASH_ERROR_GEOMETRY
} BSP_Flash_Status_t;

typedef struct
{
    uint32_t start_address;
    uint32_t end_address;
    uint32_t size;
    uint32_t bank;
    uint32_t sector;
    uint32_t program_unit;
} BSP_Flash_RegionInfo_t;

/*
 * Initialize the software-side flash configuration.
 *
 * Success does not imply that physical flash access
 * has been enabled or hardware validation completed.
 */
bool BSP_Flash_Init(void);

/*
 * Return true only when physical storage access is ready.
 */
bool BSP_Flash_IsAvailable(void);

/*
 * Return the configured region information.
 * The end address is exclusive.
 */
BSP_Flash_Status_t BSP_Flash_GetRegionInfo(
    BSP_Flash_Region_t region,
    BSP_Flash_RegionInfo_t *info);

/*
 * Validate a non-empty address range.
 * A request must remain within one storage region.
 */
bool BSP_Flash_IsRangeValid(
    BSP_Flash_Region_t region,
    uint32_t address,
    size_t length);

/*
 * Read from a storage region.
 * The offset is relative to the region start.
 */
BSP_Flash_Status_t BSP_Flash_Read(
    BSP_Flash_Region_t region,
    uint32_t offset,
    void *buffer,
    size_t length);

/*
 * Erase exactly one configured storage sector.
 * Mass erase is not supported.
 */
BSP_Flash_Status_t BSP_Flash_Erase(
    BSP_Flash_Region_t region);

/*
 * Program one or more complete 16-byte units.
 * Offset and length must be program-unit aligned.
 */
BSP_Flash_Status_t BSP_Flash_Program(
    BSP_Flash_Region_t region,
    uint32_t offset,
    const void *buffer,
    size_t length);

/*
 * Compare storage contents with the expected buffer.
 */
BSP_Flash_Status_t BSP_Flash_Verify(
    BSP_Flash_Region_t region,
    uint32_t offset,
    const void *buffer,
    size_t length);

#ifdef __cplusplus
}
#endif

#endif /* BSP_FLASH_H */
