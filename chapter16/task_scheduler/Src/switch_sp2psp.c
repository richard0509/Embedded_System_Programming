#include "switch_sp2psp.h"

#include <stdint.h>

#include "task.h"

uint32_t get_psp_value(void) { return user_tasks[current_task].psp_value; }

__attribute__((naked)) void switch_sp2psp(void)
{
    // 1. enable psp to task1 stack start

    // get psp value
    __asm volatile("PUSH {LR}");  // preserved LR which connect back to main
    __asm volatile("BL get_psp_value");  // return value stored in R0
    __asm volatile("MSR PSP, R0");  // init psp, assign the latter to the former
    __asm volatile("POP {LR}");     // pops back LR value

    // 2. change sp to psp using control register
    __asm volatile("MOV R0, #0x02");    // config control register SPSEL
    __asm volatile("MSR CONTROL, R0");  // config control register SPSEL
    __asm volatile("BX LR");
}