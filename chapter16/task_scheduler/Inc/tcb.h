#pragma once

#include <stdint.h>

typedef struct {
    uint32_t psp_value;
    uint32_t block_count;
    uint8_t current_state;
    void (*task_handler)(void);
} TCB_t;