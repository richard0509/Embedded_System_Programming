#pragma once

#include <stdint.h>

#include "stack_header.h"
#include "tcb.h"

#define TASK_READY_STATE 0x00
#define TASK_BLOCKING_STATE 0xFF

#define INTERRUPT_DISABLE()                  \
    do {                                     \
        __asm__ volatile("MOV R0, #0x1");    \
        __asm__ volatile("MSR PRIMASK, R0"); \
    } while (0)

#define INTERRUPT_ENABLE()                   \
    do {                                     \
        __asm__ volatile("MOV R0, #0x0");    \
        __asm__ volatile("MSR PRIMASK, R0"); \
    } while (0)

extern uint32_t psp_of_tasks[];
extern uint32_t task_handlers[];
extern uint8_t current_task;
extern uint32_t g_tick_count;

extern TCB_t user_tasks[];

void idle_task(void);

void task1_handler(void);
void task2_handler(void);
void task3_handler(void);
void task4_handler(void);

void task_delay(uint32_t tick_count);