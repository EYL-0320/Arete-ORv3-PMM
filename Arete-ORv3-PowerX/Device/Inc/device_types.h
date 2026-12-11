#ifndef DEVICE_TYPES_H
#define DEVICE_TYPES_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef uint8_t Device_Id_t;

typedef enum
{
    DEVICE_STATUS_OK = 0,
    DEVICE_STATUS_INVALID_ARGUMENT,
    DEVICE_STATUS_NOT_INITIALIZED,
    DEVICE_STATUS_NOT_REGISTERED,
    DEVICE_STATUS_ALREADY_REGISTERED,
    DEVICE_STATUS_NO_RESOURCE,
    DEVICE_STATUS_INVALID_STATE,
    DEVICE_STATUS_BUSY,
    DEVICE_STATUS_TIMEOUT,
    DEVICE_STATUS_UNSUPPORTED,
    DEVICE_STATUS_ERROR
} Device_Status_t;

typedef enum
{
    DEVICE_STATE_UNREGISTERED = 0,
    DEVICE_STATE_REGISTERED,
    DEVICE_STATE_READY,
    DEVICE_STATE_ERROR
} Device_State_t;

typedef Device_Status_t (*Device_InitFn_t)(
    void *context
);

typedef Device_Status_t (*Device_ProcessFn_t)(
    void *context,
    uint32_t now_ms
);

typedef Device_Status_t (*Device_RecoverFn_t)(
    void *context
);

typedef struct
{
    Device_InitFn_t init;
    Device_ProcessFn_t process;
    Device_RecoverFn_t recover;
} Device_Ops_t;

typedef struct
{
    Device_Id_t id;
    const char *name;
    void *context;
    Device_Ops_t ops;
} Device_Descriptor_t;

typedef struct
{
    Device_Id_t id;
    Device_State_t state;
    Device_Status_t last_status;
} Device_Info_t;

#ifdef __cplusplus
}
#endif

#endif /* DEVICE_TYPES_H */
