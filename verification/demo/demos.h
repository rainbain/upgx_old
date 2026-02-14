#pragma once

#include <stdint.h>

#include "driver/emulator.h"

typedef struct {
    int width, height;
    uint8_t* framebuffer;
} demo_output_t;

typedef void* (*demo_load_t)(const char* asset_folder, emulator_t* emulator);
typedef int (*demo_render_t)(void* handle, demo_output_t* output, int demo_count);
typedef void (*demo_cleanup_t)(void* handle);

typedef struct {
    const char* demo_name;
    int total_demo_count;
    demo_load_t load;
    demo_render_t render;
    demo_cleanup_t cleanup;
} demo_t;

extern demo_t* demos[];

extern demo_t* demo_get(const char* name);

