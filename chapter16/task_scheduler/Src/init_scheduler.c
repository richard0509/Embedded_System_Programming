#include "init_scheduler.h"

__attribute__((naked)) void init_scheduler_stack(uint32_t sched_top_of_stack)
{
    // __asm volatile("MSR MSP, %0" ::"r"(sched_top_of_stack) :);
    __asm volatile("MSR MSP, r0");
    __asm volatile("Bx LR");
}