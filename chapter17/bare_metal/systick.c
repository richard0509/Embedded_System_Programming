#include "systick.h"

#include <stdint.h>

#include "stack_header.h"

void init_systick_timer(uint32_t tick_hz)
{
    uint32_t* pSRVR = (uint32_t*)0xE000E014;
    uint32_t* pSCSR = (uint32_t*)0xE000E010;
    uint32_t count_value = (SYS_TIME_CLK / tick_hz) - 1;

    // clear the value of SVR
    *pSRVR &= ~(0x00FFFFFF);  // only 24 bits is valid

    // load the value in to SVR
    *pSRVR = count_value;

    // do some settings
    *pSCSR |= (1 << 1);  // enable systick exception request
    *pSCSR |= (1 << 2);  // indicate the clock source, built-in or external

    // enable the systick
    *pSCSR |= (1 << 0);  // enable the counter
}