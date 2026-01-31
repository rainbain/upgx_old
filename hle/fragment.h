#pragma once

#include "rasterizer.h"
#include "pipeline.h"

extern void fragment(const rasterizer_fragment_t* fragment);

extern void fragment_write_memory(uint8_t value, uint8_t address);