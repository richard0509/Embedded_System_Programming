#include "handlers.h"

#include <stdio.h>

void TIM2_IRQHandler(void)
{
    printf("[TIM2_IRQHandler]\n");
    *pNVIC_ISPRBase |= (1 << IRQNO_I2C1);
    while (1);
}

void I2C1_EV_IRQHandler(void) { printf("[I2C1_EV_IRQHandler]\n"); }