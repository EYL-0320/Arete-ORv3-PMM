#include "bsp_flash.h"
#include "bsp_config.h"

/*
 * Hardware access is intentionally disabled until
 * physical MCU option bytes and protection settings
 * have been verified.
 */
#if BSP_FLASH_HW_ACCESS_ENABLED != 0U
#error "Physical flash backend has not been validated"
#endif

_Static_assert(
    BSP_FLASH_TOTAL_SIZE == (2U * BSP_FLASH_BANK_SIZE),
    "Flash bank size mismatch");

_Static_assert(
    BSP_FLASH_BANK_SIZE ==
        (BSP_FLASH_SECTOR_SIZE *
         BSP_FLASH_SECTORS_PER_BANK),
    "Flash sector count mismatch");

_Static_assert(
    BSP_FLASH_SECTOR_SIZE == 0x2000U,
    "Unexpected flash sector size");

_Static_assert(
    BSP_FLASH_PROGRAM_UNIT == 16U,
    "Unexpected flash program unit");

_Static_assert(
    BSP_FLASH_APP_START == BSP_FLASH_BASE_ADDRESS,
    "Application start mismatch");

_Static_assert(
    BSP_FLASH_APP_END == BSP_FLASH_STORAGE_A_START,
    "Application and storage boundaries mismatch");

_Static_assert(
    BSP_FLASH_APP_END - BSP_FLASH_APP_START ==
        BSP_FLASH_APP_SIZE,
    "Application size mismatch");

_Static_assert(
    BSP_FLASH_STORAGE_A_END ==
        BSP_FLASH_STORAGE_B_START,
    "Storage regions are not contiguous");

_Static_assert(
    BSP_FLASH_STORAGE_A_END -
        BSP_FLASH_STORAGE_A_START ==
        BSP_FLASH_STORAGE_SLOT_SIZE,
    "Storage A size mismatch");

_Static_assert(
    BSP_FLASH_STORAGE_B_END -
        BSP_FLASH_STORAGE_B_START ==
        BSP_FLASH_STORAGE_SLOT_SIZE,
    "Storage B size mismatch");

_Static_assert(
    BSP_FLASH_STORAGE_B_END ==
        BSP_FLASH_END_ADDRESS,
    "Storage end mismatch");

_Static_assert(
    BSP_FLASH_STORAGE_SLOT_SIZE ==
        BSP_FLASH_SECTOR_SIZE,
    "Storage slot must occupy one sector");

_Static_assert(
    BSP_FLASH_STORAGE_SIZE ==
        BSP_FLASH_STORAGE_SLOT_SIZE *
        BSP_FLASH_STORAGE_SLOT_COUNT,
    "Storage total size mismatch");

_Static_assert(
    BSP_FLASH_STORAGE_SLOT_COUNT ==
        BSP_FLASH_REGION_COUNT,
    "Storage region count mismatch");

_Static_assert(
    BSP_FLASH_STORAGE_BANK == 2U,
    "Storage bank mismatch");

_Static_assert(
    BSP_FLASH_STORAGE_A_START ==
        BSP_FLASH_BASE_ADDRESS +
        BSP_FLASH_BANK_SIZE +
        BSP_FLASH_STORAGE_A_SECTOR *
        BSP_FLASH_SECTOR_SIZE,
    "Storage A sector mapping mismatch");

_Static_assert(
    BSP_FLASH_STORAGE_B_START ==
        BSP_FLASH_BASE_ADDRESS +
        BSP_FLASH_BANK_SIZE +
        BSP_FLASH_STORAGE_B_SECTOR *
        BSP_FLASH_SECTOR_SIZE,
    "Storage B sector mapping mismatch");

_Static_assert(
    BSP_FLASH_STORAGE_SLOT_SIZE %
        BSP_FLASH_PROGRAM_UNIT == 0U,
    "Storage size must be program-unit aligned");

/*
 * These symbols are supplied by
 * STM32H563xx_PMM_FLASH.ld.
 *
 * Use the symbol address, not the memory contents.
 */
extern const uint8_t __pmm_flash_start__[];
extern const uint8_t __pmm_flash_end__[];

extern const uint8_t __pmm_storage_a_start__[];
extern const uint8_t __pmm_storage_a_end__[];

extern const uint8_t __pmm_storage_b_start__[];
extern const uint8_t __pmm_storage_b_end__[];

extern const uint8_t __pmm_storage_start__[];
extern const uint8_t __pmm_storage_end__[];

static bool initialized = false;

static const BSP_Flash_RegionInfo_t region_table[
    BSP_FLASH_REGION_COUNT] =
{
    [BSP_FLASH_REGION_A] =
    {
        .start_address = BSP_FLASH_STORAGE_A_START,
        .end_address = BSP_FLASH_STORAGE_A_END,
        .size = BSP_FLASH_STORAGE_SLOT_SIZE,
        .bank = BSP_FLASH_STORAGE_BANK,
        .sector = BSP_FLASH_STORAGE_A_SECTOR,
        .program_unit = BSP_FLASH_PROGRAM_UNIT
    },

    [BSP_FLASH_REGION_B] =
    {
        .start_address = BSP_FLASH_STORAGE_B_START,
        .end_address = BSP_FLASH_STORAGE_B_END,
        .size = BSP_FLASH_STORAGE_SLOT_SIZE,
        .bank = BSP_FLASH_STORAGE_BANK,
        .sector = BSP_FLASH_STORAGE_B_SECTOR,
        .program_unit = BSP_FLASH_PROGRAM_UNIT
    }
};

static bool Flash_IsRegionValid(
    BSP_Flash_Region_t region)
{
    return (uint32_t)region <
           (uint32_t)BSP_FLASH_REGION_COUNT;
}

static bool Flash_IsLayoutValid(void)
{
    return
        (uintptr_t)__pmm_flash_start__ ==
            BSP_FLASH_APP_START &&

        (uintptr_t)__pmm_flash_end__ ==
            BSP_FLASH_APP_END &&

        (uintptr_t)__pmm_storage_a_start__ ==
            BSP_FLASH_STORAGE_A_START &&

        (uintptr_t)__pmm_storage_a_end__ ==
            BSP_FLASH_STORAGE_A_END &&

        (uintptr_t)__pmm_storage_b_start__ ==
            BSP_FLASH_STORAGE_B_START &&

        (uintptr_t)__pmm_storage_b_end__ ==
            BSP_FLASH_STORAGE_B_END &&

        (uintptr_t)__pmm_storage_start__ ==
            BSP_FLASH_STORAGE_START &&

        (uintptr_t)__pmm_storage_end__ ==
            BSP_FLASH_STORAGE_END;
}

static BSP_Flash_Status_t Flash_CheckOffsetRange(
    BSP_Flash_Region_t region,
    uint32_t offset,
    size_t length)
{
    const BSP_Flash_RegionInfo_t *info;

    if (!Flash_IsRegionValid(region))
    {
        return BSP_FLASH_ERROR_INVALID_REGION;
    }

    if (length == 0U)
    {
        return BSP_FLASH_ERROR_INVALID_ARGUMENT;
    }

    info = &region_table[region];

    if (offset >= info->size)
    {
        return BSP_FLASH_ERROR_OUT_OF_RANGE;
    }

    /*
     * Subtraction avoids overflow caused by
     * evaluating offset + length directly.
     */
    if (length > (size_t)(info->size - offset))
    {
        return BSP_FLASH_ERROR_OUT_OF_RANGE;
    }

    return BSP_FLASH_OK;
}

bool BSP_Flash_Init(void)
{
    initialized = Flash_IsLayoutValid();

    return initialized;
}

bool BSP_Flash_IsAvailable(void)
{
    /*
     * Software initialization and physical
     * hardware availability are different states.
     */
    return false;
}

BSP_Flash_Status_t BSP_Flash_GetRegionInfo(
    BSP_Flash_Region_t region,
    BSP_Flash_RegionInfo_t *info)
{
    if (!Flash_IsRegionValid(region))
    {
        return BSP_FLASH_ERROR_INVALID_REGION;
    }

    if (info == NULL)
    {
        return BSP_FLASH_ERROR_INVALID_ARGUMENT;
    }

    *info = region_table[region];

    return BSP_FLASH_OK;
}

bool BSP_Flash_IsRangeValid(
    BSP_Flash_Region_t region,
    uint32_t address,
    size_t length)
{
    const BSP_Flash_RegionInfo_t *info;

    if (!Flash_IsRegionValid(region))
    {
        return false;
    }

    if (length == 0U)
    {
        return false;
    }

    info = &region_table[region];

    if (address < info->start_address ||
        address >= info->end_address)
    {
        return false;
    }

    return length <=
           (size_t)(info->end_address - address);
}

BSP_Flash_Status_t BSP_Flash_Read(
    BSP_Flash_Region_t region,
    uint32_t offset,
    void *buffer,
    size_t length)
{
    BSP_Flash_Status_t status;

    if (buffer == NULL)
    {
        return BSP_FLASH_ERROR_INVALID_ARGUMENT;
    }

    status = Flash_CheckOffsetRange(
        region, offset, length);

    if (status != BSP_FLASH_OK)
    {
        return status;
    }

    if (!initialized)
    {
        return BSP_FLASH_ERROR_NOT_INITIALIZED;
    }

    /*
     * No memory-mapped flash reads are performed
     * before hardware validation.
     */
    return BSP_FLASH_ERROR_HW_DISABLED;
}

BSP_Flash_Status_t BSP_Flash_Erase(
    BSP_Flash_Region_t region)
{
    if (!Flash_IsRegionValid(region))
    {
        return BSP_FLASH_ERROR_INVALID_REGION;
    }

    if (!initialized)
    {
        return BSP_FLASH_ERROR_NOT_INITIALIZED;
    }

    /*
     * No physical sector erase is performed.
     */
    return BSP_FLASH_ERROR_HW_DISABLED;
}

BSP_Flash_Status_t BSP_Flash_Program(
    BSP_Flash_Region_t region,
    uint32_t offset,
    const void *buffer,
    size_t length)
{
    BSP_Flash_Status_t status;

    if (buffer == NULL)
    {
        return BSP_FLASH_ERROR_INVALID_ARGUMENT;
    }

    status = Flash_CheckOffsetRange(
        region, offset, length);

    if (status != BSP_FLASH_OK)
    {
        return status;
    }

    if ((offset % BSP_FLASH_PROGRAM_UNIT) != 0U ||
        (length % BSP_FLASH_PROGRAM_UNIT) != 0U)
    {
        return BSP_FLASH_ERROR_ALIGNMENT;
    }

    if (!initialized)
    {
        return BSP_FLASH_ERROR_NOT_INITIALIZED;
    }

    /*
     * No physical flash programming is performed.
     */
    return BSP_FLASH_ERROR_HW_DISABLED;
}

BSP_Flash_Status_t BSP_Flash_Verify(
    BSP_Flash_Region_t region,
    uint32_t offset,
    const void *buffer,
    size_t length)
{
    BSP_Flash_Status_t status;

    if (buffer == NULL)
    {
        return BSP_FLASH_ERROR_INVALID_ARGUMENT;
    }

    status = Flash_CheckOffsetRange(
        region, offset, length);

    if (status != BSP_FLASH_OK)
    {
        return status;
    }

    if (!initialized)
    {
        return BSP_FLASH_ERROR_NOT_INITIALIZED;
    }

    return BSP_FLASH_ERROR_HW_DISABLED;
}
