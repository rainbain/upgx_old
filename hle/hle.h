#pragma once

#include <stdint.h>
#include <stddef.h>

#define HLE_RAM_SIZE (1024*1024*128)

extern uint8_t* hle_initialize();
extern void hle_cleanup(uint8_t* memory);
extern void hle_submit_command_buffer(const uint8_t* buffer, size_t length);
extern void hle_reset();

// Used internally by HLE
extern uint8_t* hle_memory;