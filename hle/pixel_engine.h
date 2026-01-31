#pragma once

#include "pipeline.h"

#define PIXEL_ENGINE_MODE_IA4      0
#define PIXEL_ENGINE_MODE_IA8      1
#define PIXEL_ENGINE_MODE_I4       2
#define PIXEL_ENGINE_MODE_I8       3
#define PIXEL_ENGINE_MODE_RGB565   4
#define PIXEL_ENGINE_MODE_RGBA4444 5

extern void pixel_engine_fragment(const fragment_pixel_t* fragment);

extern void pixel_engine_write_memory(uint8_t value, uint8_t address);

extern pipeline_rgba_t pixel_engine_read_texture(uint32_t address, uint32_t pixel, uint8_t mode);