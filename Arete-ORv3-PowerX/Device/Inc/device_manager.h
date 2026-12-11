#ifndef DEVICE_MANAGER_H
#define DEVICE_MANAGER_H

#include "device_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Initialize the manager once.
 * Repeated calls preserve registered devices.
 */
void Device_Manager_Init(void);

bool Device_Manager_IsInitialized(void);

/*
 * Register a device descriptor.
 *
 * The descriptor is copied into the manager.
 * The name and context must remain valid for the
 * lifetime of the registered device.
 */
Device_Status_t Device_Manager_Register(
    const Device_Descriptor_t *descriptor
);

/*
 * Initialize one registered device.
 */
Device_Status_t Device_Manager_InitDevice(
    Device_Id_t id
);

/*
 * Initialize all currently registered devices.
 */
Device_Status_t Device_Manager_InitAll(void);

/*
 * Process ready devices in registration order.
 * Call from main context only.
 */
void Device_Manager_Process(
    uint32_t now_ms
);

/*
 * Recover a device in ERROR state.
 */
Device_Status_t Device_Manager_Recover(
    Device_Id_t id
);

/*
 * Retrieve the current device information.
 */
Device_Status_t Device_Manager_GetInfo(
    Device_Id_t id,
    Device_Info_t *info
);

bool Device_Manager_IsRegistered(
    Device_Id_t id
);

uint32_t Device_Manager_GetCount(void);

#ifdef __cplusplus
}
#endif

#endif /* DEVICE_MANAGER_H */
