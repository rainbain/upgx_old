#pragma once

#include <stdint.h>
#include "utils/matrix34.h"

#include "driver/upgx.h"

extern void demo_util_load_texture(const char* file, uint16_t width, uint16_t height, uint8_t* out, upgx_tex_fmt_t fmt);

extern void demo_util_transform(matrix34 out, const vec3* position, const vec3* rotation);

