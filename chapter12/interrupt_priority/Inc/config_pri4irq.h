#pragma once

#include <stdint.h>

extern uint32_t* pNVIC_IPRBase;
extern uint32_t* pNVIC_ISERBase;
extern uint32_t* pNVIC_ISPRBase;

void configure_priority_for_irqs(uint8_t irq_no, uint8_t priority_value);