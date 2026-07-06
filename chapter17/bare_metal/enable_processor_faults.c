#include "enable_processor_faults.h"

#include <stdint.h>

void enable_processor_faults(void)
{
    uint32_t* pSHCSR = (uint32_t*)0xE000ED24;

    *pSHCSR |= (1 << 16);  // mem manage
    *pSHCSR |= (1 << 17);  // bus fault
    *pSHCSR |= (1 << 18);  // usage fault
}