#pragma once

#include <stdint.h>
uint32_t get_psp_value(void);

__attribute__((naked)) void switch_sp2psp(void);