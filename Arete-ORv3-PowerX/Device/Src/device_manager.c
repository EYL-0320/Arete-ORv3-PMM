#include "device_manager.h"
#include "device_config.h"

#include <stddef.h>

_Static_assert(
    DEVICE_MANAGER_MAX_DEVICES > 0U,
    "Device manager must have at least one slot"
);

_Static_assert(
    DEVICE_MANAGER_MAX_DEVICES <= 256U,
    "Device manager capacity exceeds ID range"
);

typedef struct
{
    Device_Descriptor_t descriptor;
    Device_State_t state;
    Device_Status_t last_status;
} Device_Slot_t;

static Device_Slot_t device_slots[
    DEVICE_MANAGER_MAX_DEVICES
];

static uint32_t device_count = 0U;

static bool manager_initialized = false;

static Device_Slot_t *FindDevice(
    Device_Id_t id
)
{
    uint32_t index;

    for (index = 0U; index < device_count; index++)
    {
        if (device_slots[index].descriptor.id == id)
        {
            return &device_slots[index];
        }
    }

    return NULL;
}

static Device_Status_t UpdateState(
    Device_Slot_t *slot,
    Device_Status_t status
)
{
    slot->last_status = status;

    if (status == DEVICE_STATUS_OK)
    {
        slot->state = DEVICE_STATE_READY;
    }
    else
    {
        slot->state = DEVICE_STATE_ERROR;
    }

    return status;
}

void Device_Manager_Init(void)
{
    /*
     * Static storage is zero-initialized by the C runtime.
     * Do not reset registered devices on repeated calls.
     */
    if (!manager_initialized)
    {
        device_count = 0U;
        manager_initialized = true;
    }
}

bool Device_Manager_IsInitialized(void)
{
    return manager_initialized;
}

Device_Status_t Device_Manager_Register(
    const Device_Descriptor_t *descriptor
)
{
    Device_Slot_t *slot;

    if (!manager_initialized)
    {
        return DEVICE_STATUS_NOT_INITIALIZED;
    }

    if ((descriptor == NULL) ||
        (descriptor->name == NULL) ||
        (descriptor->name[0] == '\0') ||
        (descriptor->ops.init == NULL))
    {
        return DEVICE_STATUS_INVALID_ARGUMENT;
    }

    if (FindDevice(descriptor->id) != NULL)
    {
        return DEVICE_STATUS_ALREADY_REGISTERED;
    }

    if (device_count >= DEVICE_MANAGER_MAX_DEVICES)
    {
        return DEVICE_STATUS_NO_RESOURCE;
    }

    slot = &device_slots[device_count];

    slot->descriptor = *descriptor;
    slot->state = DEVICE_STATE_REGISTERED;
    slot->last_status = DEVICE_STATUS_OK;

    device_count++;

    return DEVICE_STATUS_OK;
}

Device_Status_t Device_Manager_InitDevice(
    Device_Id_t id
)
{
    Device_Slot_t *slot;
    Device_Status_t status;

    if (!manager_initialized)
    {
        return DEVICE_STATUS_NOT_INITIALIZED;
    }

    slot = FindDevice(id);

    if (slot == NULL)
    {
        return DEVICE_STATUS_NOT_REGISTERED;
    }

    if (slot->state == DEVICE_STATE_READY)
    {
        return DEVICE_STATUS_OK;
    }

    if (slot->state != DEVICE_STATE_REGISTERED)
    {
        return DEVICE_STATUS_INVALID_STATE;
    }

    status = slot->descriptor.ops.init(
        slot->descriptor.context
    );

    return UpdateState(slot, status);
}

Device_Status_t Device_Manager_InitAll(void)
{
    uint32_t index;
    Device_Status_t result = DEVICE_STATUS_OK;
    Device_Status_t status;

    if (!manager_initialized)
    {
        return DEVICE_STATUS_NOT_INITIALIZED;
    }

    for (index = 0U; index < device_count; index++)
    {
        Device_Slot_t *slot = &device_slots[index];

        if (slot->state == DEVICE_STATE_REGISTERED)
        {
            status = Device_Manager_InitDevice(
                slot->descriptor.id
            );
        }
        else if (slot->state == DEVICE_STATE_READY)
        {
            status = DEVICE_STATUS_OK;
        }
        else
        {
            status = slot->last_status;
        }

        if ((status != DEVICE_STATUS_OK) &&
            (result == DEVICE_STATUS_OK))
        {
            result = status;
        }
    }

    return result;
}

void Device_Manager_Process(
    uint32_t now_ms
)
{
    uint32_t index;
    Device_Status_t status;

    if (!manager_initialized)
    {
        return;
    }

    for (index = 0U; index < device_count; index++)
    {
        Device_Slot_t *slot = &device_slots[index];

        if (slot->state != DEVICE_STATE_READY)
        {
            continue;
        }

        if (slot->descriptor.ops.process == NULL)
        {
            continue;
        }

        status = slot->descriptor.ops.process(
            slot->descriptor.context,
            now_ms
        );

        slot->last_status = status;

        /*
         * BUSY is a normal asynchronous processing result.
         * All other non-OK results are treated as faults.
         */
        if ((status != DEVICE_STATUS_OK) &&
            (status != DEVICE_STATUS_BUSY))
        {
            slot->state = DEVICE_STATE_ERROR;
        }
    }
}

Device_Status_t Device_Manager_Recover(
    Device_Id_t id
)
{
    Device_Slot_t *slot;
    Device_Status_t status;

    if (!manager_initialized)
    {
        return DEVICE_STATUS_NOT_INITIALIZED;
    }

    slot = FindDevice(id);

    if (slot == NULL)
    {
        return DEVICE_STATUS_NOT_REGISTERED;
    }

    if (slot->state != DEVICE_STATE_ERROR)
    {
        return DEVICE_STATUS_INVALID_STATE;
    }

    if (slot->descriptor.ops.recover == NULL)
    {
        return DEVICE_STATUS_UNSUPPORTED;
    }

    status = slot->descriptor.ops.recover(
        slot->descriptor.context
    );

    return UpdateState(slot, status);
}

Device_Status_t Device_Manager_GetInfo(
    Device_Id_t id,
    Device_Info_t *info
)
{
    Device_Slot_t *slot;

    if (!manager_initialized)
    {
        return DEVICE_STATUS_NOT_INITIALIZED;
    }

    if (info == NULL)
    {
        return DEVICE_STATUS_INVALID_ARGUMENT;
    }

    slot = FindDevice(id);

    if (slot == NULL)
    {
        return DEVICE_STATUS_NOT_REGISTERED;
    }

    info->id = slot->descriptor.id;
    info->state = slot->state;
    info->last_status = slot->last_status;

    return DEVICE_STATUS_OK;
}

bool Device_Manager_IsRegistered(
    Device_Id_t id
)
{
    if (!manager_initialized)
    {
        return false;
    }

    return (FindDevice(id) != NULL);
}

uint32_t Device_Manager_GetCount(void)
{
    return device_count;
}
