#include "systick_handler.h"

#include <stdint.h>

#include "task.h"

uint32_t save_psp_value(uint32_t current_psp_value)
{
    return user_tasks[current_task].psp_value = current_psp_value;
}

void update_next_task(void)
{
    int state = TASK_BLOCKING_STATE;
    for (int i = 0; i < MAX_TASK; i++) {
        current_task++;
        current_task %= MAX_TASK;
        state = user_tasks[current_task].current_state;
        if ((state == TASK_READY_STATE) && (current_task != 0)) {
            break;
        }
    }

    if (state != TASK_READY_STATE) {
        current_task = 0;
    }
}

void update_global_tick_count(void) { g_tick_count++; }

void unblock_tasks(void)
{
    for (int i = 1; i < MAX_TASK; i++) {
        if (user_tasks[i].current_state != TASK_READY_STATE) {
            if (user_tasks[i].block_count == g_tick_count) {
                user_tasks[i].current_state = TASK_READY_STATE;
            }
        }
    }
}

__attribute__((naked)) void PendSV_Handler(void)
{
    //  save the context of current task

    // 1. get current running task's psp value
    __asm volatile("MRS R0, PSP");
    // 2. use psp value to store R4 ~ R11, others automatically stored by CPU
    __asm volatile("STMDB R0!, {R4-R11}");
    // before we use bl, we have to save lr
    __asm volatile("PUSH {LR}");
    // 3. save the current value of ps
    __asm volatile("BL save_psp_value");

    // retrieve the context of next task

    // 1. decide next task to run
    __asm volatile("BL update_next_task");
    // 2. get its past psp value
    __asm volatile("BL get_psp_value");
    // 3. use psp value to retrieve R4 ~ R11, others automatically pop by CPU
    __asm volatile("LDMIA R0!, {R4-R11}");
    // 4. update psp and exit
    __asm volatile("MSR PSP, R0");

    __asm volatile("POP {LR}");

    __asm volatile("BX LR");
}

void SysTick_Handler(void)
{
    uint32_t* pICSR = (uint32_t*)0xE000ED04;
    update_global_tick_count();
    unblock_tasks();
    // pend the PendSV exception
    *pICSR |= (1 << 28);
}