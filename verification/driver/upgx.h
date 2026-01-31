#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#include "utils/matrix4.h"
#include "utils/matrix34.h"
#include "utils/matrix23.h"

#include "emulator.h"

#define VERTEX_FORMAT_UV0  (1<<0)
#define VERTEX_FORMAT_UV1  (1<<1)
#define VERTEX_FORMAT_COL0 (1<<2)
#define VERTEX_FORMAT_COL1 (1<<3)
#define VERTEX_FORMAT_MASK (0xF)

#define PE_CONFIG_Z_COMPARE     (1<<0)
#define PE_CONFIG_Z_CMP_EQU     (1<<1)
#define PE_CONFIG_Z_CMP_LESS    (1<<2)
#define PE_CONFIG_Z_CMP_GREATER (1<<3)
#define PE_CONFIG_COLOR_ENABLE  (1<<4)
#define PE_CONFIG_Z_ENABLE      (1<<5)
#define PE_CONFIG_DITHER_ENABLE (1<<6)

typedef enum {
    TEV_REG_COL0,
    TEV_REG_COL1,
    TEV_REG_TEX0,
    TEV_REG_TEX1,
    TEV_REG_USR0,
    TEV_REG_USR1,
    TEV_REG_USR2,
    TEV_REG_RASA,
    TEV_REG_COL0_ALPHA,
    TEV_REG_COL1_ALPHA,
    TEV_REG_TEX0_ALPHA,
    TEV_REG_TEX1_ALPHA,
    TEV_REG_USR0_ALPHA,
    TEV_REG_USR1_ALPHA,
    TEV_REG_USR2_ALPHA,
    TEV_REG_RASA_ALPHA
} tev_reg_t;

typedef enum {
    TEV_MODE_MIX,
    TEV_MODE_LESS,
    TEV_MODE_GREATER,
    TEV_MODE_NOT_EQUAL,
    TEV_MODE_EQUAL,
    TEV_MODE_LESS_EQUAL,
    TEV_MODE_GREATER_EQUAL,
    TEV_MODE_ALWAYS
} tev_mode_t;

typedef struct __attribute__((packed)) {
    uint16_t format;
    uint16_t width;
    uint16_t height;
    uint16_t tiles_x;
    uint32_t address;
} upgx_texobj_t;

#define TEX_SLOT_0 0
#define TEX_SLOT_1 12

#define TEX_MTX_0 92
#define TEX_MTX_1 116

typedef enum {
    UPGX_TEX_FMT_IA4,
    UPGX_TEX_FMT_IA8,
    UPGX_TEX_FMT_I4,
    UPGX_TEX_FMT_I8,
    UPGX_TEX_FMT_RGB565,
    UPGX_TEX_FMT_RGBA4444
} upgx_tex_fmt_t;

#define UPGX_TEX_FMT_BILINEAR (1<<4)
#define UPGX_TEX_FMT_CLAMP    (1<<5)


extern int upgx_initialize(size_t fifo_size, const emulator_t* emulator);
extern void upgx_cleanup();

extern void upgx_begin(uint16_t primitive_count);

extern void upgx_end();

extern void upgx_position3f(float x, float y, float z);
extern void upgx_color4b(uint8_t r, uint8_t g, uint8_t b, uint8_t a);
extern void upgx_texcoord2f(float u, float v);

extern void upgx_flush();

extern void upgx_viewport(uint16_t x, uint16_t y, uint16_t width, uint16_t height);

extern void upgx_set_projection(matrix4 m, bool perspective);
extern void upgx_set_transform(matrix34 m);
extern void upgx_set_texmtx(uint8_t id, matrix23 m);

extern void upgx_set_vertex_format(uint32_t format);

extern void upgx_create_texture(upgx_texobj_t* tex, uint32_t data, uint16_t width, uint16_t height, uint32_t format);
extern void upgx_flash_texture(const upgx_texobj_t* tex, uint8_t slot);

extern void upgx_write_pe_config(uint8_t config);
extern void upgx_set_framebuffer_size(uint16_t width, uint16_t height);
extern void upgx_set_framebuffer(uint32_t address);
extern void upgx_set_z_buffer(uint32_t address);

extern void upgx_copy_fb(uint32_t src, uint8_t* dst, uint16_t width, uint16_t height);

extern void upgx_tev_config(int cycles);
extern void upgx_tev_operation(int cycle, tev_reg_t a, tev_reg_t b, tev_reg_t c, tev_reg_t d, tev_reg_t o, bool clamp, tev_mode_t mode);
extern void upgx_tev_load_color(tev_reg_t reg, uint16_t r, uint16_t g, uint16_t b, uint16_t a);


extern void upgx_clear(uint8_t r, uint8_t g, uint8_t b, uint8_t a);