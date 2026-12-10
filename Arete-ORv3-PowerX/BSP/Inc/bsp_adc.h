#ifndef BSP_ADC_H
#define BSP_ADC_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Logical ADC channel mapping.
 *
 * The channel index corresponds to the ADC regular
 * conversion rank minus one.
 */
typedef enum
{
    BSP_ADC_NTC_01 = 0,
    BSP_ADC_NTC_02,
    BSP_ADC_NTC_03,
    BSP_ADC_NTC_04,
    BSP_ADC_NTC_05,
    BSP_ADC_NTC_06,
    BSP_ADC_NTC_07,
    BSP_ADC_NTC_08,
    BSP_ADC_NTC_09,
    BSP_ADC_NTC_10,
    BSP_ADC_NTC_11,
    BSP_ADC_NTC_12,

    BSP_ADC_CHANNEL_COUNT

} BSP_ADC_Channel_t;

/*
 * ADC driver state.
 */
typedef enum
{
    BSP_ADC_STATE_UNINITIALIZED = 0,
    BSP_ADC_STATE_IDLE,
    BSP_ADC_STATE_BUSY,
    BSP_ADC_STATE_COMPLETE,
    BSP_ADC_STATE_ERROR

} BSP_ADC_State_t;

/*
 * BSP-level ADC error flags.
 */
typedef enum
{
    BSP_ADC_ERROR_NONE        = 0U,
    BSP_ADC_ERROR_CONFIG      = (1U << 0),
    BSP_ADC_ERROR_CALIBRATION = (1U << 1),
    BSP_ADC_ERROR_START       = (1U << 2),
    BSP_ADC_ERROR_TIMEOUT     = (1U << 3),
    BSP_ADC_ERROR_HAL         = (1U << 4),
    BSP_ADC_ERROR_STOP        = (1U << 5),
    BSP_ADC_ERROR_DATA        = (1U << 6)

} BSP_ADC_Error_t;

/*
 * ADC error information.
 */
typedef struct
{
    uint32_t bsp_error;
    uint32_t hal_adc_error;
    uint32_t hal_dma_error;

} BSP_ADC_ErrorInfo_t;

/*
 * Complete ADC sample snapshot.
 */
typedef struct
{
    uint16_t raw[BSP_ADC_CHANNEL_COUNT];

    uint32_t sequence;
    uint32_t timestamp_us;

} BSP_ADC_Snapshot_t;

/*
 * Initialize the ADC BSP and perform calibration.
 */
bool BSP_ADC_Init(void);

/*
 * Start one asynchronous ADC DMA scan.
 */
bool BSP_ADC_Start(void);

/*
 * Process DMA completion, timeout and error recovery.
 *
 * Call from the main application context.
 */
void BSP_ADC_Process(void);

/*
 * Return the current ADC driver state.
 */
BSP_ADC_State_t BSP_ADC_GetState(void);

/*
 * Return true while a conversion is in progress.
 */
bool BSP_ADC_IsBusy(void);

/*
 * Return true when a new valid snapshot is available.
 */
bool BSP_ADC_IsDataReady(void);

/*
 * Read one channel from the latest valid snapshot.
 *
 * This function does not consume the snapshot.
 */
bool BSP_ADC_ReadRaw(
    BSP_ADC_Channel_t channel,
    uint16_t *value
);

/*
 * Read all channels and snapshot metadata.
 *
 * A successful read consumes the data-ready indication.
 */
bool BSP_ADC_ReadAllRaw(
    BSP_ADC_Snapshot_t *snapshot
);

/*
 * Read the last recorded ADC error information.
 */
bool BSP_ADC_GetLastError(
    BSP_ADC_ErrorInfo_t *error
);

/*
 * Abort the current ADC operation safely.
 */
bool BSP_ADC_Abort(void);

/*
 * Attempt to recover the ADC from the error state.
 */
bool BSP_ADC_Recover(void);

#ifdef __cplusplus
}
#endif

#endif /* BSP_ADC_H */