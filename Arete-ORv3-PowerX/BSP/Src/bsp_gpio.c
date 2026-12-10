#include "bsp_gpio.h"
#include "bsp_config.h"
#include "main.h"

#include <stddef.h>

#define ARRAY_SIZE(array) \
    (sizeof(array) / sizeof((array)[0]))

typedef struct
{
    GPIO_TypeDef *port;
    uint16_t pin;
} BSP_GPIO_Pin_t;

static bool gpio_initialized = false;

/* CubeMX-generated module present mapping */
static const BSP_GPIO_Pin_t present_pins[] =
{
    {MODULE_PRESENT_1_GPIO_Port, MODULE_PRESENT_1_Pin},
    {MODULE_PRESENT_2_GPIO_Port, MODULE_PRESENT_2_Pin},
    {MODULE_PRESENT_3_GPIO_Port, MODULE_PRESENT_3_Pin},
    {MODULE_PRESENT_4_GPIO_Port, MODULE_PRESENT_4_Pin},
    {MODULE_PRESENT_5_GPIO_Port, MODULE_PRESENT_5_Pin},
    {MODULE_PRESENT_6_GPIO_Port, MODULE_PRESENT_6_Pin}
};

/* CubeMX-generated module alert mapping */
static const BSP_GPIO_Pin_t alert_pins[] =
{
    {MODULE_ALERT_1_GPIO_Port, MODULE_ALERT_1_Pin},
    {MODULE_ALERT_2_GPIO_Port, MODULE_ALERT_2_Pin},
    {MODULE_ALERT_3_GPIO_Port, MODULE_ALERT_3_Pin},
    {MODULE_ALERT_4_GPIO_Port, MODULE_ALERT_4_Pin},
    {MODULE_ALERT_5_GPIO_Port, MODULE_ALERT_5_Pin},
    {MODULE_ALERT_6_GPIO_Port, MODULE_ALERT_6_Pin}
};

/* ADDR_ID bit order: LSB to MSB */
static const BSP_GPIO_Pin_t addr_id_pins[] =
{
    {ADDR_ID_0_GPIO_Port, ADDR_ID_0_Pin},
    {ADDR_ID_1_GPIO_Port, ADDR_ID_1_Pin},
    {ADDR_ID_2_GPIO_Port, ADDR_ID_2_Pin}
};

static const BSP_GPIO_Pin_t ish_missing_pin =
{
    ISH_MISSING_GPIO_Port,
    ISH_MISSING_Pin
};

/* Compile-time configuration checks */
_Static_assert(
    ARRAY_SIZE(present_pins) == BSP_GPIO_MODULE_COUNT,
    "Invalid present pin count");

_Static_assert(
    ARRAY_SIZE(alert_pins) == BSP_GPIO_MODULE_COUNT,
    "Invalid alert pin count");

_Static_assert(
    ARRAY_SIZE(addr_id_pins) == BSP_GPIO_ADDR_ID_BITS,
    "Invalid ADDR_ID pin count");

_Static_assert(
    BSP_GPIO_MODULE_COUNT > 0U &&
    BSP_GPIO_MODULE_COUNT <= 8U,
    "Module count exceeds uint8_t mask capacity");

_Static_assert(
    BSP_GPIO_ADDR_ID_BITS > 0U &&
    BSP_GPIO_ADDR_ID_BITS <= 8U,
    "ADDR_ID exceeds uint8_t capacity");

_Static_assert(
    BSP_GPIO_PRESENT_ACTIVE_LOW <= 1U &&
    BSP_GPIO_ALERT_ACTIVE_LOW <= 1U &&
    BSP_GPIO_ISH_MISSING_ACTIVE_LOW <= 1U,
    "Invalid GPIO polarity configuration");

static bool gpio_pin_is_valid(
    const BSP_GPIO_Pin_t *gpio)
{
    uint32_t pin;

    if ((gpio == NULL) || (gpio->port == NULL))
    {
        return false;
    }

    pin = gpio->pin;

    /* Require exactly one GPIO pin bit. */
    if ((pin == 0U) ||
        ((pin & (pin - 1U)) != 0U))
    {
        return false;
    }

    return true;
}

static bool gpio_pin_is_input(
    const BSP_GPIO_Pin_t *gpio)
{
    uint32_t position = 0U;
    uint32_t pin;

    if (!gpio_pin_is_valid(gpio))
    {
        return false;
    }

    pin = gpio->pin;

    while ((pin & 1U) == 0U)
    {
        pin >>= 1U;
        position++;
    }

    /* MODER = 00: GPIO input mode. */
    return (((gpio->port->MODER >>
              (position * 2U)) & 0x03U) == 0U);
}

static bool gpio_read_logical(
    const BSP_GPIO_Pin_t *gpio,
    bool active_low)
{
    GPIO_PinState state;

    state = HAL_GPIO_ReadPin(
        gpio->port,
        gpio->pin);

    if (active_low)
    {
        return (state == GPIO_PIN_RESET);
    }

    return (state == GPIO_PIN_SET);
}

static bool gpio_read_mask(
    const BSP_GPIO_Pin_t *pins,
    uint8_t count,
    bool active_low,
    uint8_t *mask)
{
    uint8_t value = 0U;

    if ((!gpio_initialized) ||
        (pins == NULL) ||
        (mask == NULL) ||
        (count == 0U) ||
        (count > 8U))
    {
        return false;
    }

    for (uint8_t i = 0U; i < count; i++)
    {
        if (gpio_read_logical(&pins[i], active_low))
        {
            value |= (uint8_t)(1U << i);
        }
    }

    *mask = value;

    return true;
}

bool BSP_GPIO_Init(void)
{
    const BSP_GPIO_Pin_t *all_pins[
        (BSP_GPIO_MODULE_COUNT * 2U) +
        BSP_GPIO_ADDR_ID_BITS + 1U
    ];

    size_t count = 0U;

    gpio_initialized = false;

    for (size_t i = 0U;
         i < BSP_GPIO_MODULE_COUNT;
         i++)
    {
        all_pins[count++] = &present_pins[i];
        all_pins[count++] = &alert_pins[i];
    }

    for (size_t i = 0U;
         i < BSP_GPIO_ADDR_ID_BITS;
         i++)
    {
        all_pins[count++] = &addr_id_pins[i];
    }

    all_pins[count++] = &ish_missing_pin;

    for (size_t i = 0U; i < count; i++)
    {
        if (!gpio_pin_is_input(all_pins[i]))
        {
            return false;
        }

        /* Reject duplicate GPIO mappings. */
        for (size_t j = i + 1U; j < count; j++)
        {
            if ((all_pins[i]->port ==
                 all_pins[j]->port) &&
                (all_pins[i]->pin ==
                 all_pins[j]->pin))
            {
                return false;
            }
        }
    }

    gpio_initialized = true;

    return true;
}

bool BSP_GPIO_ReadModulePresent(
    uint8_t slot,
    bool *present)
{
    if ((!gpio_initialized) ||
        (slot >= BSP_GPIO_MODULE_COUNT) ||
        (present == NULL))
    {
        return false;
    }

    *present = gpio_read_logical(
        &present_pins[slot],
        BSP_GPIO_PRESENT_ACTIVE_LOW != 0U);

    return true;
}

bool BSP_GPIO_ReadModuleAlert(
    uint8_t slot,
    bool *alert)
{
    if ((!gpio_initialized) ||
        (slot >= BSP_GPIO_MODULE_COUNT) ||
        (alert == NULL))
    {
        return false;
    }

    *alert = gpio_read_logical(
        &alert_pins[slot],
        BSP_GPIO_ALERT_ACTIVE_LOW != 0U);

    return true;
}

bool BSP_GPIO_ReadPresentMask(
    uint8_t *mask)
{
    return gpio_read_mask(
        present_pins,
        BSP_GPIO_MODULE_COUNT,
        BSP_GPIO_PRESENT_ACTIVE_LOW != 0U,
        mask);
}

bool BSP_GPIO_ReadAlertMask(
    uint8_t *mask)
{
    return gpio_read_mask(
        alert_pins,
        BSP_GPIO_MODULE_COUNT,
        BSP_GPIO_ALERT_ACTIVE_LOW != 0U,
        mask);
}

bool BSP_GPIO_ReadAddrId(
    uint8_t *addr_id)
{
    /* Read raw electrical levels without inversion. */
    return gpio_read_mask(
        addr_id_pins,
        BSP_GPIO_ADDR_ID_BITS,
        false,
        addr_id);
}

bool BSP_GPIO_ReadIshMissing(
    bool *missing)
{
    if ((!gpio_initialized) ||
        (missing == NULL))
    {
        return false;
    }

    *missing = gpio_read_logical(
        &ish_missing_pin,
        BSP_GPIO_ISH_MISSING_ACTIVE_LOW != 0U);

    return true;
}
