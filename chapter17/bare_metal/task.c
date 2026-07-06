#include "task.h"

#include <stdio.h>

#include "led.h"
#include "tcb.h"

uint8_t current_task = 1;  // task1 is running
uint32_t g_tick_count = 0;

TCB_t user_tasks[MAX_TASK];

void idle_task(void) { while (1); }

void task1_handler(void)
{
    while (1) {
        printf("executing task1\n");
        led_on(LED_GREEN);
        task_delay(1000);
        led_off(LED_GREEN);
        task_delay(1000);
    }
}

void task2_handler(void)
{
    while (1) {
        printf("executing task2\n");
        led_on(LED_ORANGE);
        task_delay(500);
        led_off(LED_ORANGE);
        task_delay(500);
    }
}

void task3_handler(void)
{
    while (1) {
        printf("executing task3\n");
        led_on(LED_BLUE);
        task_delay(250);
        led_off(LED_BLUE);
        task_delay(250);
    }
}

void task4_handler(void)
{
    while (1) {
        printf("executing task4\n");
        led_on(LED_RED);
        task_delay(125);
        led_off(LED_RED);
        task_delay(125);
    }
}

void schedule(void)
{
    uint32_t* pICSR = (uint32_t*)0xE000ED04;
    *pICSR |= (1 << 28);
}

void task_delay(uint32_t tick_count)
{
    // disable interrupt, to avoid race condition
    INTERRUPT_DISABLE();

    if (current_task) {
        user_tasks[current_task].block_count = g_tick_count + tick_count;
        user_tasks[current_task].current_state = TASK_BLOCKING_STATE;
        schedule();
    }

    // enable interrupt
    INTERRUPT_ENABLE();
}