#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

extern void frontend_reset();

extern void frontend_command_buffer(const uint8_t* buffer, size_t size);