#ifndef BSP_GPIO_H
#define BSP_GPIO_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Slot indices are zero-based.
 * Valid indices: 0 through 5.
 *
 * Return value indicates operation success.
 * Output parameters contain the logical GPIO state.
 */

bool BSP_GPIO_Init(void);

bool BSP_GPIO_ReadModulePresent(
    uint8_t slot,
    bool *present);

bool BSP_GPIO_ReadModuleAlert(
    uint8_t slot,
    bool *alert);

bool BSP_GPIO_ReadPresentMask(
    uint8_t *mask);

bool BSP_GPIO_ReadAlertMask(
    uint8_t *mask);

bool BSP_GPIO_ReadAddrId(
    uint8_t *addr_id);

bool BSP_GPIO_ReadIshMissing(
    bool *missing);

#ifdef __cplusplus
}
#endif

#endif /* BSP_GPIO_H */
