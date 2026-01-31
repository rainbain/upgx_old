#include "demo_util.h"

#include "utils/lodepng.h"

#include <stdio.h>
#include <stdlib.h>

#define TILE_WIDTH 32
#define TILE_HEIGHT 32

static inline uint32_t demo_util_tile_index(
    uint32_t x, uint32_t y, uint32_t width)
{
    int tiles_x = ((width + 32 - 1) / 32);

    uint32_t tile_x = x / TILE_WIDTH;
    uint32_t tile_y = y / TILE_HEIGHT;

    uint32_t tile = (tile_x + tile_y * tiles_x)
                  * (TILE_WIDTH * TILE_HEIGHT);

    uint32_t local_x = x % TILE_WIDTH;
    uint32_t local_y = y % TILE_HEIGHT;

    return tile + local_x + local_y * TILE_WIDTH;
}

static inline uint8_t expand_4_to_8(uint8_t v)
{
    return (v << 4) | v;
}

static inline uint8_t rgb_to_intensity(uint8_t r, uint8_t g, uint8_t b)
{
    /* Luma approximation avoids color bias */
    return (uint8_t)((r * 54 + g * 183 + b * 19) >> 8);
}

static inline void write_I4(uint8_t* out, uint32_t index, uint8_t i8)
{
    uint8_t i4 = i8 >> 4;
    uint8_t* p = out + (index >> 1);

    if(index & 1)
        *p = (*p & 0xF0) | i4;
    else
        *p = (*p & 0x0F) | (i4 << 4);
}

static inline void write_I8(uint8_t* out, uint32_t index, uint8_t i8)
{
    out[index] = i8;
}

static inline void write_IA4(uint8_t* out, uint32_t index, uint8_t i8, uint8_t a8)
{
    uint8_t i3 = i8 >> 5;
    uint8_t a1 = a8 >> 7;
    uint8_t ia4 = (i3 << 1) | a1;
    uint8_t* p = out + (index >> 1);

    if(index & 1)
        *p = (*p & 0xF0) | ia4;
    else
        *p = (*p & 0x0F) | (ia4 << 4);
}

static inline void write_IA8(uint8_t* out, uint32_t index, uint8_t i8, uint8_t a8)
{
    out[index] = (i8 & 0xF0) | (a8 >> 4);
}

static inline void write_RGB565(uint8_t* out, uint32_t index, uint8_t r, uint8_t g, uint8_t b)
{
    uint16_t v =
        ((r & 0xF8) << 8) |
        ((g & 0xFC) << 3) |
        ((b & 0xF8) >> 3);

    out[index * 2 + 0] = v & 0xFF;
    out[index * 2 + 1] = v >> 8;
}

static inline void write_RGBA4444(uint8_t* out, uint32_t index, uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    uint16_t v =
        ((r & 0xF0) << 8) |
        ((g & 0xF0) << 4) |
        (b & 0xF0) |
        (a >> 4);

    out[index * 2 + 0] = v & 0xFF;
    out[index * 2 + 1] = v >> 8;
}

void demo_util_load_texture(
    const char* file,
    uint16_t width,
    uint16_t height,
    uint8_t* out,
    upgx_tex_fmt_t fmt)
{

    unsigned error;
    unsigned char* image = 0;
    unsigned width_in, height_in;

    error = lodepng_decode32_file(&image, &width_in, &height_in, file);
    if(error) {
        printf("error %u: %s on %s\n", error, lodepng_error_text(error), file);
        return;
    }

    if(width_in != width || height_in != height) {
        printf("Image size mismatch on %s, expected (%d, %d), got (%d, %d)\n",
               file, width, height, width_in, height_in);
        free(image);
        return;
    }

    for(uint32_t y = 0; y < height; y++) {
        for(uint32_t x = 0; x < width; x++) {
            uint32_t index = demo_util_tile_index(x, y, width);

            uint8_t r = image[(x + y * width) * 4 + 0];
            uint8_t g = image[(x + y * width) * 4 + 1];
            uint8_t b = image[(x + y * width) * 4 + 2];
            uint8_t a = image[(x + y * width) * 4 + 3];

            uint8_t i = rgb_to_intensity(r, g, b);

            switch(fmt)
            {
            case UPGX_TEX_FMT_I4:
                write_I4(out, index, i);
                break;

            case UPGX_TEX_FMT_I8:
                write_I8(out, index, i);
                break;

            case UPGX_TEX_FMT_IA4:
                write_IA4(out, index, i, a);
                break;

            case UPGX_TEX_FMT_IA8:
                write_IA8(out, index, i, a);
                break;

            case UPGX_TEX_FMT_RGB565:
                write_RGB565(out, index, r, g, b);
                break;

            case UPGX_TEX_FMT_RGBA4444:
                write_RGBA4444(out, index, r, g, b, a);
                break;
            }
        }
    }

    free(image);
}

void demo_util_transform(matrix34 out, const vec3* position, const vec3* rotation) {
    matrix34 rx, ry, rz;
    matrix34 r, t;

    // Build rotation matrices
    matrix34_rotate_x(rx, rotation->x);
    matrix34_rotate_y(ry, rotation->y);
    matrix34_rotate_z(rz, rotation->z);

    // Combine rotations: R = Rz * Ry * Rx
    matrix34_multiply(r, ry, rx);
    matrix34_multiply(r, rz, r);

    // Build translation
    matrix34_translation(t, position);

    // Final transform: T * R
    matrix34_multiply(out, t, r);
}