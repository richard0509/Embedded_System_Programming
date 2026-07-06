#include "config_pri4irq.h"

#include <stdint.h>

void configure_priority_for_irqs(uint8_t irq_no, uint8_t priority_value)
{
    // find out iprx
    uint8_t iprx = irq_no / 4;
    uint32_t* ipr = pNVIC_IPRBase + iprx;

    // position in iprx
    uint8_t pos = (irq_no % 4) * 8;

    // configure the priority
    *ipr &= ~(0xFF << pos);
    *ipr |= (priority_value << pos);
}