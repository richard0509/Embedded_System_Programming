#include "access_levels.h"

void change_access_levels_unpriv(void)
{
    /*
     *  we have to change CONTROL register of special register to
     *  achange access levels
     *  we can only use MRS or MSR to modify special register
     */

    // read
    __asm volatile("MRS R0, CONTROL");
    // modify
    __asm volatile("ORR R0, R0, #0x01");
    // write
    __asm volatile("MSR CONTROL, R0");
}