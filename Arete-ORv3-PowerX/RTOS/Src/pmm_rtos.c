#include "pmm_rtos.h"
#include "FreeRTOS.h"
#include "task.h"
#include "app_main.h"
#include "main.h"

#define PMM_APP_STACK_WORDS 1024U
#define PMM_APP_PRIORITY    (tskIDLE_PRIORITY + 2U)

static StaticTask_t app_tcb;
static StackType_t app_stack[PMM_APP_STACK_WORDS] __attribute__((aligned(8)));

volatile PMM_RTOS_State_t pmm_rtos_state = PMM_RTOS_NOT_STARTED;
volatile uint32_t pmm_rtos_loop_count;
volatile uint32_t pmm_rtos_stack_free_words;
volatile uint32_t pmm_rtos_fault_line;
const char * volatile pmm_rtos_fault_file;

_Static_assert(__NVIC_PRIO_BITS == configPRIO_BITS, "Unexpected NVIC priority bits");
_Static_assert(PMM_APP_PRIORITY < configMAX_PRIORITIES, "Invalid App priority");

static void app_task(void *argument)
{
    (void)argument;
    App_Init();
    pmm_rtos_state = PMM_RTOS_RUNNING;

    for (;;)
    {
        /* Preserve single ownership of all existing BSP/Transport state. */
        App_Process();
        ++pmm_rtos_loop_count;

        /* Stack scan is deliberately infrequent. Units: StackType_t words. */
        if ((pmm_rtos_loop_count & 0x3FFU) == 1U)
        {
            pmm_rtos_stack_free_words = (uint32_t)uxTaskGetStackHighWaterMark(NULL);
        }

        /* Yield CPU to idle; one tick, not a guaranteed 1 ms service period. */
        vTaskDelay(1U);
    }
}

void PMM_RTOS_Start(void)
{
    pmm_rtos_state = PMM_RTOS_STARTING;

    if (xTaskCreateStatic(app_task, "PMM_App", PMM_APP_STACK_WORDS,
                          NULL, PMM_APP_PRIORITY, app_stack, &app_tcb) == NULL)
    {
        pmm_rtos_state = PMM_RTOS_CREATE_FAILED;
        Error_Handler();
    }

    vTaskStartScheduler();

    /* Scheduler must never return on this target. */
    pmm_rtos_state = PMM_RTOS_SCHEDULER_RETURNED;
    Error_Handler();
}

void PMM_RTOS_Assert(const char *file, uint32_t line)
{
    __disable_irq();
    pmm_rtos_fault_file = file;
    pmm_rtos_fault_line = line;
    pmm_rtos_state = PMM_RTOS_ASSERT_FAILED;
    Error_Handler();
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *name)
{
    (void)task;
    (void)name;
    __disable_irq();
    pmm_rtos_state = PMM_RTOS_STACK_OVERFLOW;
    Error_Handler();
}

void vApplicationGetIdleTaskMemory(StaticTask_t **tcb,
                                   StackType_t **stack,
                                   configSTACK_DEPTH_TYPE *depth)
{
    static StaticTask_t idle_tcb;
    static StackType_t idle_stack[configMINIMAL_STACK_SIZE] __attribute__((aligned(8)));
    *tcb = &idle_tcb;
    *stack = idle_stack;
    *depth = configMINIMAL_STACK_SIZE;
}
