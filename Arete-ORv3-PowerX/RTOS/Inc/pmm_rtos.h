#ifndef PMM_RTOS_H
#define PMM_RTOS_H

#include <stdint.h>

/* Watch these variables in SWD; no UART output or hardware activation. */
typedef enum
{
    PMM_RTOS_NOT_STARTED = 0,
    PMM_RTOS_STARTING,
    PMM_RTOS_RUNNING,
    PMM_RTOS_CREATE_FAILED,
    PMM_RTOS_SCHEDULER_RETURNED,
    PMM_RTOS_ASSERT_FAILED,
    PMM_RTOS_STACK_OVERFLOW
} PMM_RTOS_State_t;

extern volatile PMM_RTOS_State_t pmm_rtos_state;
extern volatile uint32_t pmm_rtos_loop_count;
extern volatile uint32_t pmm_rtos_stack_free_words;
extern volatile uint32_t pmm_rtos_fault_line;
extern const char * volatile pmm_rtos_fault_file;

void PMM_RTOS_Start(void);
void PMM_RTOS_Assert(const char *file, uint32_t line);

#endif
