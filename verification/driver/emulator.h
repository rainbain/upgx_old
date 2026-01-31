#pragma once

#include <stddef.h>
#include <stdint.h>

typedef uint8_t* (*emulator_initialize_t)();
typedef void (*emulator_cleanup_t)(uint8_t* memory);
typedef void (*emulator_command_buffer_t)(const uint8_t* buffer, size_t length);
typedef void (*emulator_reset_t)();

typedef struct {
    const char* name;
    emulator_initialize_t init;
    emulator_cleanup_t cleanup;
    emulator_command_buffer_t cmd;
    emulator_reset_t reset;

    uint8_t* memory;
    size_t memory_size;
} emulator_t;

extern emulator_t hle;

extern int emulator_initialize(emulator_t* emulator);
extern void emulator_cleanup(emulator_t* emulator);