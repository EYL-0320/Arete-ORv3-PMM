#ifndef BSP_TIMER_H
#define BSP_TIMER_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Start the BSP free-running microsecond timer.
 * @return true on success, false on failure.
 */
bool BSP_Timer_Init(void);

/**
 * @brief Get the current 32-bit microsecond counter.
 * @note BSP_Timer_Init() must succeed before use.
 */
uint32_t BSP_Timer_GetUs(void);

/**
 * @brief Get elapsed microseconds since start_us.
 * @note Supports counter wraparound within one full period.
 */
uint32_t BSP_Timer_GetElapsedUs(uint32_t start_us);

/**
 * @brief Check whether the specified timeout has elapsed.
 */
bool BSP_Timer_IsExpired(uint32_t start_us,
                         uint32_t timeout_us);

#ifdef __cplusplus
}
#endif

#endif /* BSP_TIMER_H */