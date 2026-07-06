#include "init_tasks.h"

#include <stdint.h>

#include "stack_header.h"
#include "task.h"

void init_tasks_stack(void)
{
    user_tasks[0].current_state = TASK_READY_STATE;
    user_tasks[1].current_state = TASK_READY_STATE;
    user_tasks[2].current_state = TASK_READY_STATE;
    user_tasks[3].current_state = TASK_READY_STATE;
    user_tasks[4].current_state = TASK_READY_STATE;

    user_tasks[0].psp_value = IDLE_STACK_START;
    user_tasks[1].psp_value = T1_STACK_START;
    user_tasks[2].psp_value = T2_STACK_START;
    user_tasks[3].psp_value = T3_STACK_START;
    user_tasks[4].psp_value = T4_STACK_START;

    user_tasks[0].task_handler = idle_task;
    user_tasks[1].task_handler = task1_handler;
    user_tasks[2].task_handler = task2_handler;
    user_tasks[3].task_handler = task3_handler;
    user_tasks[4].task_handler = task4_handler;

    uint32_t* pPSP;
    for (int i = 0; i < MAX_TASK; ++i) {
        pPSP = (uint32_t*)user_tasks[i].psp_value;

        pPSP--;
        *pPSP = DUMMY_XPSR;  // 0x01000000

        pPSP--;                                        // pc
        *pPSP = (uint32_t)user_tasks[i].task_handler;  // 0x01000000

        pPSP--;
        *pPSP = 0xFFFFFFFD;  // 0x01000000

        for (int j = 0; j < 13; ++j) {
            pPSP--;
            *pPSP = 0;  // 0x01000000
        }

        user_tasks[i].psp_value = (uint32_t)pPSP;
    }
}