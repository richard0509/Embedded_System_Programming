#pragma once

#include <stdint.h>

__attribute__((naked)) void init_scheduler_stack(uint32_t sched_top_of_stack);