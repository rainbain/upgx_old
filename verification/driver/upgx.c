#include "upgx.h"

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "emulator.h"

static const emulator_t* emu;
static uint8_t* command_buffer;
static size_t command_buffer_size;
static size_t command_buffer_current;

#define DIRTY_GEOMETRY_CONFIG (1<<0)

struct {
    uint32_t dirty;
    uint32_t geometry_config;
} state;

static uint32_t gpu_config;

#define COMMAND_PROCESSOR_NOP            0x00
#define COMMAND_PROCESSOR_DRAW_TRIANGLES 0x01
#define COMMAND_PROCESSOR_WRITE_MEMORY   0x02
#define COMMAND_PROCESSOR_WRITE_FRAGMENT 0x03
#define COMMAND_PROCESSOR_WRITE_PIXEL_ENGINE 0x04

#define GEOMETRY_CONFIG_PERSPECTIVE (1<<4)

#define MEMORY_CONFIG     0x0
#define MEMORY_PROJECTION 0x04
#define MEMORY_TRANSFORM  0x1C
#define MEMORY_VIEWPORT   0x4C

int upgx_initialize(size_t fifo_size, const emulator_t* emulator) {
    command_buffer = (uint8_t*)malloc(fifo_size);
    if(command_buffer == NULL) {
        printf("UPGX alloc command buffer err.\n");
        return -1;
    }

    command_buffer_size = fifo_size;
    command_buffer_current = 0;
    gpu_config = 0;
    emu = emulator;

    emu->reset();

    return 0;
}

void upgx_cleanup() {
    free(command_buffer);
}

static void upgx_write(const void* d, size_t s) {
    if(s + command_buffer_current > command_buffer_size) {
        s = command_buffer_size - command_buffer_current;
        printf("UPGX Command Buffer Overflow\n");
    }

    memcpy(command_buffer+command_buffer_current, d, s);
    command_buffer_current += s;
}

static void upgx_write_memory(uint8_t offset, const void* data, size_t size) {
    uint8_t size_byte = (size - 1) / 2;
    offset = offset / 2;
    uint8_t op = COMMAND_PROCESSOR_WRITE_MEMORY;

    upgx_write(&op, sizeof(offset));
    upgx_write(&offset, sizeof(offset));
    upgx_write(&size_byte, sizeof(size_byte));
    upgx_write(data, size);
}

static void upgx_write_fragment(uint8_t offset, const void* data, size_t size) {
    uint8_t size_byte = size - 1;
    uint8_t op = COMMAND_PROCESSOR_WRITE_FRAGMENT;

    upgx_write(&op, sizeof(offset));
    upgx_write(&offset, sizeof(offset));
    upgx_write(&size_byte, sizeof(size_byte));
    upgx_write(data, size);
}

static void upgx_write_pixel_engine(uint8_t offset, const void* data, size_t size) {
    uint8_t size_byte = size - 1;
    uint8_t op = COMMAND_PROCESSOR_WRITE_PIXEL_ENGINE;

    upgx_write(&op, sizeof(offset));
    upgx_write(&offset, sizeof(offset));
    upgx_write(&size_byte, sizeof(size_byte));
    upgx_write(data, size);
}

static void upgx_flush_dirty() {
    if(state.dirty & DIRTY_GEOMETRY_CONFIG) {
        upgx_write_memory(MEMORY_CONFIG, &state.geometry_config, sizeof(state.geometry_config));
    }

    state.dirty = 0;
}

void upgx_begin(uint16_t primitive_count) {
    upgx_flush_dirty();

    primitive_count = primitive_count - 1;

    uint8_t opcode = COMMAND_PROCESSOR_DRAW_TRIANGLES;
    upgx_write(&opcode, sizeof(opcode));
    upgx_write(&primitive_count, sizeof(primitive_count));
}

void upgx_end() {
}

void upgx_position3f(float x, float y, float z) {
    upgx_write(&x, sizeof(x));
    upgx_write(&y, sizeof(y));
    upgx_write(&z, sizeof(z));
}

void upgx_color4b(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    upgx_write(&r, sizeof(r));
    upgx_write(&g, sizeof(g));
    upgx_write(&b, sizeof(b));
    upgx_write(&a, sizeof(a));
}

void upgx_texcoord2f(float u, float v) {
    upgx_write(&u, sizeof(u));
    upgx_write(&v, sizeof(v));
}

void upgx_flush() {
    emu->cmd(command_buffer, command_buffer_current);
    command_buffer_current = 0;
}

void upgx_viewport(uint16_t x, uint16_t y, uint16_t width, uint16_t height) {
    float viewport[] = {
        x, y, width, height
    };
    upgx_write_memory(MEMORY_VIEWPORT, viewport, sizeof(viewport));
}

void upgx_set_projection(matrix4 m, bool perspective) {
    uint32_t new_config = state.geometry_config;

    if(perspective) {
        new_config |= GEOMETRY_CONFIG_PERSPECTIVE;
        float f[] = {
            m[0][0], m[0][2],
            m[1][1], m[1][2],
            m[2][2], m[2][3]
        };
        upgx_write_memory(MEMORY_PROJECTION, f, sizeof(f));
    } else {
        new_config &= ~GEOMETRY_CONFIG_PERSPECTIVE;
        state.dirty |= DIRTY_GEOMETRY_CONFIG;
        float f[] = {
            m[0][0], m[0][3],
            m[1][1], m[1][3],
            m[2][2], m[2][3]
        };
        upgx_write_memory(MEMORY_PROJECTION, f, sizeof(f));
    }

    if(new_config != state.geometry_config) {
        state.geometry_config = new_config;
        state.dirty |= DIRTY_GEOMETRY_CONFIG;
    }
}

void upgx_set_transform(matrix34 m) {
    upgx_write_memory(MEMORY_TRANSFORM, m, 4 * 3 * sizeof(float));
}

void upgx_set_texmtx(uint8_t id, matrix23 m) {
    upgx_write_memory(id, m, 2 * 3 * sizeof(float));
}

void upgx_set_vertex_format(uint32_t format) {
    state.geometry_config &= ~VERTEX_FORMAT_MASK;
    state.geometry_config |= format;
    state.dirty |= DIRTY_GEOMETRY_CONFIG;
}

void upgx_create_texture(upgx_texobj_t* tex, uint32_t data, uint16_t width, uint16_t height, uint32_t format) {
    tex->format = format;
    tex->width = width;
    tex->height = height;
    tex->tiles_x = ((width + 32 - 1) / 32);
    tex->address = data;
}

void upgx_flash_texture(const upgx_texobj_t* tex, uint8_t slot) {
    upgx_write_fragment(slot, tex, sizeof(upgx_texobj_t));
}

void upgx_set_framebuffer_size(uint16_t width, uint16_t height) {
    upgx_write_pixel_engine(9, &width, sizeof(width));
    upgx_write_pixel_engine(11, &height, sizeof(height));
}

void upgx_write_pe_config(uint8_t config) {
    upgx_write_pixel_engine(0, &config, 1);
}

void upgx_set_framebuffer(uint32_t address) {
    upgx_write_pixel_engine(1, &address, sizeof(address));
}

void upgx_set_z_buffer(uint32_t address) {
    upgx_write_pixel_engine(5, &address, sizeof(address));
}

#define TILE_WIDTH 32
#define TILE_HEIGHT 32

void upgx_copy_fb(uint32_t src, uint8_t* dst, uint16_t width, uint16_t height) {
    for(int y = 0; y < height; y++) {
        for(int x = 0; x < width; x++) {
            uint32_t tile_x = x / TILE_WIDTH;
            uint32_t tile_y = y / TILE_HEIGHT;
            uint32_t tile = (tile_x + tile_y * (width / TILE_WIDTH)) * (TILE_WIDTH * TILE_HEIGHT);

            uint32_t local_x = x % TILE_WIDTH;
            uint32_t local_y = y % TILE_HEIGHT;
            uint32_t local = local_x + local_y * TILE_WIDTH;

            uint32_t index = (tile + local);

            uint16_t px = ((uint16_t*)emu->memory)[index];
            uint8_t r = (px >> 11) & 0x1F; // 5 bits
            uint8_t g = (px >> 5)  & 0x3F; // 6 bits
            uint8_t b =  px        & 0x1F; // 5 bits

            // Expand to 8 bits
            r = (r << 3) | (r >> 2);
            g = (g << 2) | (g >> 4);
            b = (b << 3) | (b >> 2);
            
            dst[(x + y * width) * 4 + 0] = r;
            dst[(x + y * width) * 4 + 1] = g;
            dst[(x + y * width) * 4 + 2] = b;
            dst[(x + y * width) * 4 + 3] = 255;
        }
    }
}

void upgx_tev_config(int cycles) {
    uint8_t cfg = cycles;
    upgx_write_fragment(24, &cfg, sizeof(cfg));
}

void upgx_tev_operation(int cycle, tev_reg_t a, tev_reg_t b, tev_reg_t c, tev_reg_t d, tev_reg_t o, bool clamp, tev_mode_t mode) {
    uint32_t op = 0;
    op |= ((uint32_t)a & 0b1111) << 0;
    op |= ((uint32_t)b & 0b1111) << 4;
    op |= ((uint32_t)c & 0b1111) << 8;
    op |= ((uint32_t)d & 0b1111) << 12;
    op |= ((uint32_t)o & 0b1111) << 16;
    if(clamp) op |= (1<<21);
    op |= ((uint32_t)mode & 0b111) << 22;
    upgx_write_fragment(25, &op, sizeof(op));
}

void upgx_tev_load_color(tev_reg_t reg, uint16_t r, uint16_t g, uint16_t b, uint16_t a) {
    uint16_t buf[4] = {r, g, b, a};
    upgx_write_fragment(57 + (int32_t)reg * 8, buf, sizeof(buf));
}

void upgx_clear(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    // Set pixel engine to not read Z buffer, but always pass new Z values into Z buffer
    // Write color, disable dither, background looks gross with dithering
    upgx_set_vertex_format(VERTEX_FORMAT_COL0);
    upgx_write_pe_config(PE_CONFIG_COLOR_ENABLE | 
                         PE_CONFIG_Z_CMP_LESS | PE_CONFIG_Z_CMP_EQU | PE_CONFIG_Z_CMP_GREATER | PE_CONFIG_Z_COMPARE);

    // Constant color passthrough
    upgx_set_vertex_format(0);
    upgx_tev_config(0);
    upgx_tev_load_color(TEV_REG_COL0, r, g, b, a);

    // Simple unit ortho
    matrix4 projection;
    matrix4_orthographic(projection, 0.0, 1.0, 1.0, 0.0, 0.0, 1.0);
    upgx_set_projection(projection, false);

    // Render Full Screen Quad of Color at back of range.
    upgx_begin(2);
    upgx_position3f(0.0, 0.0, -1.0);

    upgx_position3f(0.0, 1.0, -1.0);

    upgx_position3f(1.0, 1.0, -1.0);

    upgx_position3f(1.0, 0.0, -1.0);

    upgx_position3f(0.0, 0.0, -1.0);

    upgx_position3f(1.0, 1.0, -1.0);
    upgx_end();
}