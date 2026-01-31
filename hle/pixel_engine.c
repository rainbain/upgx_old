#include "pixel_engine.h"

#include "hle.h"

#include <stdbool.h>

#include <stdio.h>

#define CONFIG_Z_COMPARE     (1<<0)
#define CONFIG_Z_CMP_EQU     (1<<1)
#define CONFIG_Z_CMP_LESS    (1<<2)
#define CONFIG_Z_CMP_GREATER (1<<3)
#define CONFIG_COLOR_ENABLE  (1<<4)
#define CONFIG_Z_ENABLE      (1<<5) // Enable Reading From Z Buffer (0 during z clear to prevent unneeded read.)
#define CONFIG_DITHER_ENABLE (1<<6)

struct __attribute__((packed)) {
    uint8_t config;
    uint32_t frame_buffer;
    uint32_t z_buffer;
    uint16_t width;
    uint16_t height;
} pixel_engine_memory;

static const uint8_t dither4x4[4][4] = {
    {  0,  8,  2, 10 },
    { 12,  4, 14,  6 },
    {  3, 11,  1,  9 },
    { 15,  7, 13,  5 }
};

#define TILE_WIDTH  32
#define TILE_HEIGHT 32

void pixel_engine_fragment(const fragment_pixel_t* fragment) {
    //printf("%d %d\n", pixel_engine_memory.width, pixel_engine_memory.height);
    if(fragment->x < 0 || fragment->x >= pixel_engine_memory.width)
        return;
    
    if(fragment->y < 0 || fragment->y >= pixel_engine_memory.height)
        return;

    uint32_t tile_x = fragment->x / TILE_WIDTH;
    uint32_t tile_y = fragment->y / TILE_HEIGHT;
    uint32_t tile = (tile_x + tile_y * (pixel_engine_memory.width / TILE_WIDTH)) * (TILE_WIDTH * TILE_HEIGHT);

    uint32_t local_x = fragment->x % TILE_WIDTH;
    uint32_t local_y = fragment->y % TILE_HEIGHT;
    uint32_t local = local_x + local_y * TILE_WIDTH;

    uint32_t index = (tile + local) * 2;

    if(pixel_engine_memory.config & CONFIG_Z_COMPARE) {
        float z = fragment->z;
        if(z < 0.0)
            z = 0.0;
        if(z > 1.0)
            z = 1.0;
        
        uint16_t zi = z * 65535;

        uint32_t z_index = index + pixel_engine_memory.z_buffer;
        uint16_t fbz = 0;
        if(z_index < HLE_RAM_SIZE && pixel_engine_memory.config & CONFIG_Z_ENABLE) {
            fbz = *(uint16_t*)(hle_memory + z_index);
        }

        bool equ = (zi == fbz) && (pixel_engine_memory.config & CONFIG_Z_CMP_EQU);
        bool less = (zi < fbz) && (pixel_engine_memory.config & CONFIG_Z_CMP_LESS);
        bool greater = (zi > fbz) && (pixel_engine_memory.config & CONFIG_Z_CMP_GREATER);

        if(!(equ || less || greater)) {
            return;
        }

        if(z_index < HLE_RAM_SIZE) {
            *(uint16_t*)(hle_memory + z_index) = zi;
        }
    }

    if(pixel_engine_memory.config & CONFIG_COLOR_ENABLE) {
        uint32_t col_index = index + pixel_engine_memory.frame_buffer;
        if(col_index < HLE_RAM_SIZE) {

            // 4×4 ordered dither lookup
            uint8_t d = (pixel_engine_memory.config & CONFIG_DITHER_ENABLE) ?
                dither4x4[fragment->y & 3][fragment->x & 3] : 0;

            // Read existing framebuffer color (RGB565)
            uint16_t fb_col = *(uint16_t*)(hle_memory + col_index);
            uint8_t fb_r = ((fb_col >> 11) & 0x1F) << 3; // 5 -> 8 bits
            uint8_t fb_g = ((fb_col >> 5) & 0x3F) << 2;  // 6 -> 8 bits
            uint8_t fb_b = (fb_col & 0x1F) << 3;         // 5 -> 8 bits

            // Blend with fragment using alpha (0-255)
            uint8_t a = fragment->a;
            uint8_t r = (fragment->r * a + fb_r * (255 - a)) / 255;
            uint8_t g = (fragment->g * a + fb_g * (255 - a)) / 255;
            uint8_t b = (fragment->b * a + fb_b * (255 - a)) / 255;

            // Apply dithering
            uint8_t r5 = r >> 3;
            if ((r & 0x07) * 2 > d) r5++;
            uint8_t g6 = g >> 2;
            if ((g & 0x03) * 4 > d) g6++;
            uint8_t b5 = b >> 3;
            if ((b & 0x07) * 2 > d) b5++;

            // Clamp
            if (r5 > 31) r5 = 31;
            if (g6 > 63) g6 = 63;
            if (b5 > 31) b5 = 31;

            uint16_t col = (r5 << 11) | (g6 << 5) | b5;
            *(uint16_t*)(hle_memory + col_index) = col;
        }
    }
}

void pixel_engine_write_memory(uint8_t value, uint8_t address) {
    if(address >= sizeof(pixel_engine_memory)) {
        return;
    }

    ((uint8_t*)(&pixel_engine_memory))[address] = value;
}

pipeline_rgba_t pixel_engine_read_texture(uint32_t address, uint32_t pixel, uint8_t mode) {
    switch (mode)
    {
    case PIXEL_ENGINE_MODE_IA4: {
        uint8_t ia4ia4 = *(hle_memory + address + (pixel >> 1));
        uint8_t ia4 = (pixel & 1) ? (ia4ia4 & 0x0F) : (ia4ia4 >> 4);

        uint8_t i3 = ia4 >> 1;
        uint8_t a1 = ia4 & 1;

        uint8_t i8 = (i3 << 5) | (i3 << 2) | (i3 >> 1);
        uint8_t a8 = a1 ? 255 : 0;

        return (pipeline_rgba_t){ i8, i8, i8, a8 };
        break;
    }

    case PIXEL_ENGINE_MODE_IA8: {
        uint8_t ia8 = *(hle_memory + address + pixel);

        uint8_t i4 = ia8 >> 4;
        uint8_t a4 = ia8 & 0x0F;

        uint8_t i8 = (i4 << 4) | i4;
        uint8_t a8 = (a4 << 4) | a4;

        return (pipeline_rgba_t){ i8, i8, i8, a8 };
        break;
    }

    case PIXEL_ENGINE_MODE_I8: {
        uint8_t i8 = *(hle_memory + address + pixel);

        return (pipeline_rgba_t){ i8, i8, i8, 255 };
        break;
    }

    case PIXEL_ENGINE_MODE_I4: {
        uint8_t i4i4 = *(hle_memory + address + (pixel >> 1));
        uint8_t i4 = (pixel & 1) ? (i4i4 & 0x0F) : (i4i4 >> 4);

        uint8_t i8 = (i4 << 4) | i4;

        return (pipeline_rgba_t){ i8, i8, i8, 255 };
        break;
    }

    case PIXEL_ENGINE_MODE_RGB565: {
        uint16_t rgb565 =
            (hle_memory[address + (pixel << 1) + 1] << 8) |
            (hle_memory[address + (pixel << 1)]);

        uint8_t r5 = (rgb565 >> 11) & 0x1F;
        uint8_t g6 = (rgb565 >> 5)  & 0x3F;
        uint8_t b5 =  rgb565        & 0x1F;

        uint8_t r8 = (r5 << 3) | (r5 >> 2);
        uint8_t g8 = (g6 << 2) | (g6 >> 4);
        uint8_t b8 = (b5 << 3) | (b5 >> 2);

        return (pipeline_rgba_t){ r8, g8, b8, 255 };
        break;
    }

    case PIXEL_ENGINE_MODE_RGBA4444: {
        uint16_t rgba4444 =
            (hle_memory[address + (pixel << 1) + 1] << 8) |
            (hle_memory[address + (pixel << 1)]);

        uint8_t r4 = (rgba4444 >> 12) & 0x0F;
        uint8_t g4 = (rgba4444 >> 8)  & 0x0F;
        uint8_t b4 = (rgba4444 >> 4)  & 0x0F;
        uint8_t a4 =  rgba4444        & 0x0F;

        uint8_t r8 = (r4 << 4) | r4;
        uint8_t g8 = (g4 << 4) | g4;
        uint8_t b8 = (b4 << 4) | b4;
        uint8_t a8 = (a4 << 4) | a4;

        return (pipeline_rgba_t){ r8, g8, b8, a8 };
        break;
    }

    default:
        return (pipeline_rgba_t){ 0, 0, 0, 0 };
        break;
    }
}