#include "fault_handlers.h"

#include <stdio.h>

// 2. implement the fault handlers
void HardFault_Handler(void)
{
    printf("Exception : Hardfault\n");
    while (1);
}

void MemManage_Handler(void)
{
    printf("Exception : MemManage\n");
    while (1);
}

void BusFault_Handler(void)
{
    printf("Exception : BusFault\n");
    while (1);
}
