#pragma once

#include <stdint.h>

uint32_t save_psp_value(uint32_t current_psp_value);
void update_next_task(void);
void PendSV_Handler(void);
void SysTick_Handler(void);
void update_global_tick_count(void);
void unblock_tasks(void);