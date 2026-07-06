#pragma once

#include <stdint.h>

#define IRQNO_TIMER2 28
#define IRQNO_I2C1 31

extern uint32_t* pNVIC_IPRBase;
extern uint32_t* pNVIC_ISERBase;
extern uint32_t* pNVIC_ISPRBase;

void TIM2_IRQHandler(void);
void I2C1_EV_IRQHandler(void);