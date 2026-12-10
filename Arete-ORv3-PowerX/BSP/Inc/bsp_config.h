
#ifndef BSP_CONFIG_H
#define BSP_CONFIG_H

/*
 * Temporary board configuration.
 * Update after the official schematic is available.
 */

#define BSP_BOARD_NAME              "Arete-ORv3-PMM"
#define BSP_BOARD_MCU               "STM32H563ZIT6"

/* Logical UART availability */
#define BSP_UART_UPSTREAM_ENABLED    1U
#define BSP_UART_DOWNSTREAM_ENABLED  1U
#define BSP_UART_DAISY_ENABLED       1U

/* CubeMX-generated UART handles */
#define BSP_UART_UPSTREAM_HANDLE     huart1
#define BSP_UART_DOWNSTREAM_HANDLE   huart3
#define BSP_UART_DAISY_HANDLE        huart2

/* Timer Configuration */
#define BSP_TIMER_HANDLE          htim2
#define BSP_TIMER_INSTANCE        TIM2
#define BSP_TIMER_CLOCK_HZ        32000000U
#define BSP_TIMER_FREQUENCY_HZ    1000000U
#define BSP_TIMER_PERIOD          0xFFFFFFFFU


/* I2C configuration */
#define BSP_I2C_SHELF_HANDLE          hi2c1
#define BSP_I2C_BOARD_HANDLE          hi2c2
#define BSP_I2C_DEFAULT_TIMEOUT_MS    50U
#define BSP_I2C_DEFAULT_TRIALS        3U

/* GPIO configuration */
#define BSP_GPIO_MODULE_COUNT            6U
#define BSP_GPIO_ADDR_ID_BITS            3U

/* GPIO signal polarity */
#define BSP_GPIO_PRESENT_ACTIVE_LOW      1U
#define BSP_GPIO_ALERT_ACTIVE_LOW        1U
#define BSP_GPIO_ISH_MISSING_ACTIVE_LOW  0U

/* ADC configuration */
#define BSP_ADC_HANDLE                hadc1
#define BSP_ADC_INSTANCE              ADC1
#define BSP_ADC_DMA_HANDLE            handle_GPDMA1_Channel4
#define BSP_ADC_DMA_INSTANCE          GPDMA1_Channel4

#define BSP_ADC_SAMPLE_COUNT          12U
#define BSP_ADC_RESOLUTION_BITS       12U
#define BSP_ADC_RAW_MAX               4095U
#define BSP_ADC_TIMEOUT_US            5000U


/* Flash configuration */
#define BSP_FLASH_BASE_ADDRESS          0x08000000U
#define BSP_FLASH_END_ADDRESS           0x08200000U
#define BSP_FLASH_TOTAL_SIZE            0x00200000U

#define BSP_FLASH_BANK_SIZE             0x00100000U
#define BSP_FLASH_SECTOR_SIZE           0x00002000U
#define BSP_FLASH_SECTORS_PER_BANK      128U
#define BSP_FLASH_PROGRAM_UNIT          16U

/* PMM application flash region */
#define BSP_FLASH_APP_START             0x08000000U
#define BSP_FLASH_APP_END               0x081FC000U
#define BSP_FLASH_APP_SIZE              0x001FC000U

/* Reserved persistent storage regions */
#define BSP_FLASH_STORAGE_A_START       0x081FC000U
#define BSP_FLASH_STORAGE_A_END         0x081FE000U

#define BSP_FLASH_STORAGE_B_START       0x081FE000U
#define BSP_FLASH_STORAGE_B_END         0x08200000U

#define BSP_FLASH_STORAGE_START         BSP_FLASH_STORAGE_A_START
#define BSP_FLASH_STORAGE_END           BSP_FLASH_STORAGE_B_END

#define BSP_FLASH_STORAGE_SLOT_SIZE     0x00002000U
#define BSP_FLASH_STORAGE_SIZE          0x00004000U
#define BSP_FLASH_STORAGE_SLOT_COUNT    2U

/*
 * Physical sector mapping assumes:
 * - Bank swap disabled
 * - EDATA disabled
 * - 2 MiB main flash
 *
 * Hardware configuration has not yet been verified.
 */
#define BSP_FLASH_STORAGE_BANK          2U
#define BSP_FLASH_STORAGE_A_SECTOR      126U
#define BSP_FLASH_STORAGE_B_SECTOR      127U

/*
 * End addresses are exclusive.
 * Do not enable hardware access before option-byte,
 * protection and physical board validation.
 */
#define BSP_FLASH_HW_ACCESS_ENABLED     0U

#endif /* BSP_CONFIG_H */
