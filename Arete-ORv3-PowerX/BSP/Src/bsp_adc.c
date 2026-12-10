#include "bsp_adc.h"
#include "bsp_config.h"
#include "bsp_timer.h"
#include "main.h"

#include <stddef.h>

extern ADC_HandleTypeDef BSP_ADC_HANDLE;
extern DMA_HandleTypeDef BSP_ADC_DMA_HANDLE;

_Static_assert(
    BSP_ADC_CHANNEL_COUNT == BSP_ADC_SAMPLE_COUNT,
    "ADC channel count mismatch"
);

_Static_assert(
    BSP_ADC_RESOLUTION_BITS == 12U,
    "Unsupported ADC resolution"
);

_Static_assert(
    BSP_ADC_RAW_MAX == 4095U,
    "ADC raw range mismatch"
);

/*
 * ADC DMA working buffer.
 * DMA transfers half-words, while the HAL API accepts
 * a uint32_t pointer.
 */
_Alignas(4) static uint16_t dma_buffer[BSP_ADC_SAMPLE_COUNT];

/*
 * Published snapshot is independent of the DMA buffer.
 */
static BSP_ADC_Snapshot_t latest_snapshot;
static BSP_ADC_ErrorInfo_t last_error;

static BSP_ADC_State_t adc_state =
    BSP_ADC_STATE_UNINITIALIZED;

static bool calibrated;
static bool snapshot_valid;

static uint32_t scan_started_us;

/*
 * Interrupt-to-main-context event flags.
 */
static volatile bool accepting_events;
static volatile bool dma_complete_event;
static volatile bool adc_error_event;

static volatile uint32_t dma_completed_us;
static volatile uint32_t irq_adc_error;
static volatile uint32_t irq_dma_error;

static void adc_clear_error(void)
{
    last_error.bsp_error = BSP_ADC_ERROR_NONE;
    last_error.hal_adc_error = HAL_ADC_ERROR_NONE;
    last_error.hal_dma_error = HAL_DMA_ERROR_NONE;
}

static void adc_capture_hal_errors(void)
{
    last_error.hal_adc_error |=
        HAL_ADC_GetError(&BSP_ADC_HANDLE);

    last_error.hal_dma_error |=
        HAL_DMA_GetError(&BSP_ADC_DMA_HANDLE);

    last_error.hal_adc_error |= irq_adc_error;
    last_error.hal_dma_error |= irq_dma_error;

    if ((last_error.hal_adc_error != HAL_ADC_ERROR_NONE) ||
        (last_error.hal_dma_error != HAL_DMA_ERROR_NONE))
    {
        last_error.bsp_error |= BSP_ADC_ERROR_HAL;
    }

    if (__HAL_ADC_GET_FLAG(
            &BSP_ADC_HANDLE,
            ADC_FLAG_OVR) != RESET)
    {
        last_error.bsp_error |= BSP_ADC_ERROR_HAL;
    }
}

static void adc_enter_error(uint32_t error)
{
    last_error.bsp_error |= error;
    snapshot_valid = false;
    adc_state = BSP_ADC_STATE_ERROR;
}

static bool adc_config_valid(void)
{
    const ADC_HandleTypeDef *adc = &BSP_ADC_HANDLE;

    const DMA_HandleTypeDef *dma = &BSP_ADC_DMA_HANDLE;

    if ((adc->Instance != BSP_ADC_INSTANCE) ||
        (dma->Instance != BSP_ADC_DMA_INSTANCE))
    {
        return false;
    }

    if ((adc->DMA_Handle != dma) ||
        (dma->Parent != adc))
    {
        return false;
    }

    if ((adc->Init.Resolution != ADC_RESOLUTION_12B) ||
        (adc->Init.DataAlign != ADC_DATAALIGN_RIGHT) ||
        (adc->Init.ScanConvMode != ADC_SCAN_ENABLE) ||
        (adc->Init.NbrOfConversion != BSP_ADC_SAMPLE_COUNT) ||
        (adc->Init.ContinuousConvMode != DISABLE) ||
        (adc->Init.DiscontinuousConvMode != DISABLE) ||
        (adc->Init.ExternalTrigConv != ADC_SOFTWARE_START) ||
        (adc->Init.ExternalTrigConvEdge !=
            ADC_EXTERNALTRIGCONVEDGE_NONE) ||
        (adc->Init.DMAContinuousRequests != DISABLE) ||
        (adc->Init.Overrun != ADC_OVR_DATA_PRESERVED) ||
        (adc->Init.OversamplingMode != DISABLE))
    {
        return false;
    }

    if ((dma->Init.Request != GPDMA1_REQUEST_ADC1) ||
        (dma->Init.Direction != DMA_PERIPH_TO_MEMORY) ||
        (dma->Init.SrcInc != DMA_SINC_FIXED) ||
        (dma->Init.DestInc != DMA_DINC_INCREMENTED) ||
        (dma->Init.SrcDataWidth != DMA_SRC_DATAWIDTH_HALFWORD) ||
        (dma->Init.DestDataWidth != DMA_DEST_DATAWIDTH_HALFWORD) ||
        (dma->Init.Mode != DMA_NORMAL) ||
        (dma->Init.TransferEventMode !=
            DMA_TCEM_BLOCK_TRANSFER))
    {
        return false;
    }

    return true;
}

static bool adc_is_quiescent(void)
{
    if ((BSP_ADC_HANDLE.Instance->CR &
         (ADC_CR_ADEN |
          ADC_CR_ADSTART |
          ADC_CR_JADSTART |
          ADC_CR_ADCAL)) != 0U)
    {
        return false;
    }

    if ((BSP_ADC_DMA_HANDLE.Instance->CCR &
         DMA_CCR_EN) != 0U)
    {
        return false;
    }

    if (HAL_DMA_GetState(&BSP_ADC_DMA_HANDLE) !=
        HAL_DMA_STATE_READY)
    {
        return false;
    }

    if ((HAL_ADC_GetState(&BSP_ADC_HANDLE) &
         HAL_ADC_STATE_READY) == 0U)
    {
        return false;
    }

    return true;
}

static bool adc_can_restart(void)
{
    uint32_t state = HAL_ADC_GetState(&BSP_ADC_HANDLE);

    if (!adc_is_quiescent())
    {
        return false;
    }

    if ((state & (HAL_ADC_STATE_ERROR_INTERNAL |
                  HAL_ADC_STATE_ERROR_DMA)) != 0U)
    {
        return false;
    }

    return true;
}

static void adc_disable_events(void)
{
    uint32_t primask = __get_PRIMASK();

    __disable_irq();

    accepting_events = false;

    __DMB();

    __set_PRIMASK(primask);
}

static void adc_prepare_events(void)
{
    uint32_t primask = __get_PRIMASK();

    __disable_irq();

    dma_complete_event = false;
    adc_error_event = false;

    dma_completed_us = 0U;
    irq_adc_error = HAL_ADC_ERROR_NONE;
    irq_dma_error = HAL_DMA_ERROR_NONE;

    accepting_events = true;

    __DMB();

    __set_PRIMASK(primask);
}

/*
 * Stop ADC and DMA from main context.
 * Never reuse the DMA buffer until both peripherals stop.
 */
static bool adc_stop_dma(void)
{
    HAL_StatusTypeDef status;

    adc_disable_events();

    adc_capture_hal_errors();

    status = HAL_ADC_Stop_DMA(&BSP_ADC_HANDLE);

    adc_capture_hal_errors();

    if ((status != HAL_OK) || !adc_is_quiescent())
    {
        last_error.bsp_error |= BSP_ADC_ERROR_STOP;
        return false;
    }

    __DMB();

    return true;
}

bool BSP_ADC_Init(void)
{
    if (adc_state == BSP_ADC_STATE_IDLE)
    {
        return true;
    }

    if (adc_state != BSP_ADC_STATE_UNINITIALIZED)
    {
        return false;
    }

    adc_clear_error();

    accepting_events = false;
    snapshot_valid = false;
    calibrated = false;

    if (!adc_config_valid() || !adc_can_restart())
    {
        adc_enter_error(BSP_ADC_ERROR_CONFIG);
        return false;
    }

    if (HAL_ADCEx_Calibration_Start(
            &BSP_ADC_HANDLE,
            ADC_SINGLE_ENDED) != HAL_OK)
    {
        adc_capture_hal_errors();
        adc_enter_error(BSP_ADC_ERROR_CALIBRATION);
        return false;
    }

    if (!adc_can_restart())
    {
        adc_capture_hal_errors();
        adc_enter_error(BSP_ADC_ERROR_CALIBRATION);
        return false;
    }

    calibrated = true;
    adc_state = BSP_ADC_STATE_IDLE;

    return true;
}

bool BSP_ADC_Start(void)
{
    if (!calibrated ||
        (adc_state != BSP_ADC_STATE_IDLE))
    {
        return false;
    }

    adc_clear_error();

    if (!adc_config_valid() || !adc_can_restart())
    {
        adc_enter_error(BSP_ADC_ERROR_CONFIG);
        return false;
    }

    for (uint32_t i = 0U; i < BSP_ADC_SAMPLE_COUNT; ++i)
    {
        dma_buffer[i] = UINT16_MAX;
    }

    __DMB();

    scan_started_us = BSP_Timer_GetUs();

    adc_state = BSP_ADC_STATE_BUSY;

    adc_prepare_events();

    /*
     * Length is the number of ADC samples.
     * HAL calculates the byte count from DMA data width.
     */
    if (HAL_ADC_Start_DMA(
            &BSP_ADC_HANDLE,
            (uint32_t *)dma_buffer,
            BSP_ADC_SAMPLE_COUNT) != HAL_OK)
    {
        last_error.bsp_error |= BSP_ADC_ERROR_START;

        (void)adc_stop_dma();

        adc_enter_error(BSP_ADC_ERROR_START);

        return false;
    }

    return true;
}

void BSP_ADC_Process(void)
{
    bool complete;
    bool error;
    bool expired;
    uint32_t completed_us;
    uint32_t primask;

    if (adc_state != BSP_ADC_STATE_BUSY)
    {
        return;
    }

    primask = __get_PRIMASK();

    __disable_irq();

    complete = dma_complete_event;
    error = adc_error_event;
    completed_us = dma_completed_us;

    if (complete)
    {
        expired =
            ((uint32_t)(completed_us - scan_started_us) >=
             BSP_ADC_TIMEOUT_US);
    }
    else
    {
        expired =
            ((uint32_t)(BSP_Timer_GetUs() - scan_started_us) >=
             BSP_ADC_TIMEOUT_US);
    }

    if (complete || error || expired)
    {
        accepting_events = false;
    }

    __DMB();

    __set_PRIMASK(primask);

    if (!complete && !error && !expired)
    {
        return;
    }

    if (error)
    {
        last_error.bsp_error |= BSP_ADC_ERROR_HAL;
    }

    if (expired)
    {
        last_error.bsp_error |= BSP_ADC_ERROR_TIMEOUT;
    }

    if (!adc_stop_dma())
    {
        adc_enter_error(BSP_ADC_ERROR_STOP);
        return;
    }

    if (last_error.bsp_error != BSP_ADC_ERROR_NONE)
    {
        adc_enter_error(last_error.bsp_error);
        return;
    }

    if (!complete)
    {
        adc_enter_error(BSP_ADC_ERROR_DATA);
        return;
    }

    /*
     * Validate the full scan before publishing it.
     * UINT16_MAX also detects an unwritten DMA entry.
     */
    for (uint32_t i = 0U; i < BSP_ADC_SAMPLE_COUNT; ++i)
    {
        if (dma_buffer[i] > BSP_ADC_RAW_MAX)
        {
            adc_enter_error(BSP_ADC_ERROR_DATA);
            return;
        }
    }

    for (uint32_t i = 0U; i < BSP_ADC_SAMPLE_COUNT; ++i)
    {
        latest_snapshot.raw[i] = dma_buffer[i];
    }

    latest_snapshot.sequence++;
    latest_snapshot.timestamp_us = completed_us;

    snapshot_valid = true;
    adc_state = BSP_ADC_STATE_COMPLETE;
}

BSP_ADC_State_t BSP_ADC_GetState(void)
{
    return adc_state;
}

bool BSP_ADC_IsBusy(void)
{
    return adc_state == BSP_ADC_STATE_BUSY;
}

bool BSP_ADC_IsDataReady(void)
{
    return snapshot_valid &&
           (adc_state == BSP_ADC_STATE_COMPLETE);
}

bool BSP_ADC_ReadRaw(
    BSP_ADC_Channel_t channel,
    uint16_t *value)
{
    if ((value == NULL) ||
        ((uint32_t)channel >= BSP_ADC_CHANNEL_COUNT) ||
        !snapshot_valid)
    {
        return false;
    }

    *value = latest_snapshot.raw[channel];

    return true;
}

bool BSP_ADC_ReadAllRaw(BSP_ADC_Snapshot_t *snapshot)
{
    if ((snapshot == NULL) || !BSP_ADC_IsDataReady())
    {
        return false;
    }

    *snapshot = latest_snapshot;

    adc_state = BSP_ADC_STATE_IDLE;

    return true;
}

bool BSP_ADC_GetLastError(BSP_ADC_ErrorInfo_t *error)
{
    if (error == NULL)
    {
        return false;
    }

    *error = last_error;

    return true;
}

bool BSP_ADC_Abort(void)
{
    if (!calibrated ||
        (adc_state == BSP_ADC_STATE_ERROR))
    {
        return false;
    }

    if (adc_state == BSP_ADC_STATE_BUSY)
    {
        if (!adc_stop_dma())
        {
            adc_enter_error(BSP_ADC_ERROR_STOP);
            return false;
        }

        if (last_error.bsp_error != BSP_ADC_ERROR_NONE)
        {
            adc_enter_error(last_error.bsp_error);
            return false;
        }
    }

    adc_disable_events();

    snapshot_valid = false;
    adc_state = BSP_ADC_STATE_IDLE;

    return true;
}

bool BSP_ADC_Recover(void)
{
    if (!calibrated ||
        (adc_state != BSP_ADC_STATE_ERROR))
    {
        return false;
    }

    if (!adc_config_valid())
    {
        adc_enter_error(BSP_ADC_ERROR_CONFIG);
        return false;
    }

    if (!adc_is_quiescent())
    {
        if (!adc_stop_dma())
        {
            adc_enter_error(BSP_ADC_ERROR_STOP);
            return false;
        }
    }

    if (!adc_can_restart())
    {
        adc_enter_error(BSP_ADC_ERROR_HAL);
        return false;
    }

    snapshot_valid = false;
    adc_state = BSP_ADC_STATE_IDLE;

    return true;
}

/*
 * HAL callbacks execute in interrupt context.
 * Only record events. Do not stop ADC or publish data here.
 */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if ((hadc != &BSP_ADC_HANDLE) ||
        !accepting_events)
    {
        return;
    }

    dma_completed_us = BSP_Timer_GetUs();

    __DMB();

    dma_complete_event = true;
}

void HAL_ADC_ErrorCallback(ADC_HandleTypeDef *hadc)
{
    if ((hadc != &BSP_ADC_HANDLE) ||
        !accepting_events)
    {
        return;
    }

    irq_adc_error |= HAL_ADC_GetError(hadc);

    irq_dma_error |=
        HAL_DMA_GetError(&BSP_ADC_DMA_HANDLE);

    __DMB();

    adc_error_event = true;
}
