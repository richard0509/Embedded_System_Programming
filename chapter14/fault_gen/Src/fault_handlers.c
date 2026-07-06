#include "fault_handlers.h"

#include <stdint.h>
#include <stdio.h>
#include <sys/types.h>

void HardFault_Handler(void)
{
    printf("Exception: HardFault\n");
    while (1);
}

void MemManage_Handler(void)
{
    printf("Exception: MemManage\n");
    while (1);
}

void BusFault_Handler(void)
{
    printf("Exception: BusFault\n");
    while (1);
}

__attribute__((naked)) void UsageFault_Handler(void)
{
    // here we extracted the value of MSP which happens to be
    // the base address of the stack frame(thread mode) which got saved during
    // the exception entry from thread mode to handler mode
    __asm("MRS r0, MSP");  // store the content of MSP to r0
    __asm("B UsageFault_Handler_c");
}

void UsageFault_Handler_c(uint32_t* pBaseStackFrame)
{
    // if we want to get where stack pointer at
    // we have to use inline asm
    // bc sp is not a memory map register, it's a processor internal register
    uint32_t* pUFSR = (uint32_t*)0xE000ED2A;
    printf("Exception: UsageFault\n");
    printf("UFSR = %lx\n", (*pUFSR) & (0xFFFF));
    printf("pBaseStackFrame = %p\n", pBaseStackFrame);
    printf("R0 = %lx\n", pBaseStackFrame[0]);
    printf("R1 = %lx\n", pBaseStackFrame[1]);
    printf("R2 = %lx\n", pBaseStackFrame[2]);
    printf("R3 = %lx\n", pBaseStackFrame[3]);
    printf("R12 = %lx\n", pBaseStackFrame[4]);
    printf("LR = %lx\n", pBaseStackFrame[5]);
    printf("PC = %lx\n", pBaseStackFrame[6]);
    printf("XPSR = %lx\n", pBaseStackFrame[7]);
    while (1);
}