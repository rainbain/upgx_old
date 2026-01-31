#include "fragment.h"

#include "hle.h"
#include "pixel_engine.h"

#include <stdio.h>

#include <math.h>

typedef struct __attribute__((packed)) {
    uint16_t format;
    uint16_t width;
    uint16_t height;
    uint16_t tiles_x;
    uint32_t address;
} fragment_texture_t;

#define TEV_CONFIG_STAGE_COUNT(c) (c & 0b111)

#define TEV_OP_MODE_MIX         0
#define TEV_OP_MODE_CMP_LESS    (1<<0)
#define TEV_OP_MODE_CMP_GREATER (1<<1)
#define TEV_OP_MODE_CMP_EQUAL   (1<<2)

#define TEV_OP_A(op)     ((op >> 0)  & 0b1111)
#define TEV_OP_B(op)     ((op >> 4)  & 0b1111)
#define TEV_OP_C(op)     ((op >> 8)  & 0b1111)
#define TEV_OP_D(op)     ((op >> 12)  & 0b1111)
#define TEV_OP_O(op)     ((op >> 16) & 0b1111)
#define TEV_OP_CLAMP(op) ((op >> 21) & 0b1)
#define TEV_OP_MODE(op)  ((op >> 22) & 0b111)

#define TEX_FMT_BILINEAR (1<<4)
#define TEX_FMT_CLAMP    (1<<5)

struct __attribute__((packed)) {
    fragment_texture_t tex0;
    fragment_texture_t tex1;
    uint8_t config;
    uint32_t tev_ops[8]; // 4 Stages

    int16_t tev_reg[8][4];
} fragment_memory;

static uint8_t get_mem(uint32_t address) {
    if(address >= HLE_RAM_SIZE)
        return 0;
    
    return hle_memory[address];
}

#define TILE_WIDTH 32
#define TILE_HEIGHT 32

static pipeline_rgba_t fetch_texel(const fragment_texture_t* tex, uint32_t x, uint32_t y) {
    uint32_t tile_x = x / TILE_WIDTH;
    uint32_t tile_y = y / TILE_HEIGHT;
    uint32_t tile = (tile_x + tile_y * tex->tiles_x) * (TILE_WIDTH * TILE_HEIGHT);

    uint32_t local_x = x % TILE_WIDTH;
    uint32_t local_y = y % TILE_HEIGHT;
    uint32_t local = local_x + local_y * TILE_WIDTH;

    uint32_t index = (tile + local);

    return pixel_engine_read_texture(tex->address, index, tex->format & 0b111);
}

static inline pipeline_rgba_t lerp_rgba(
    pipeline_rgba_t a,
    pipeline_rgba_t b,
    float t
) {
    pipeline_rgba_t r;
    r.r = a.r + (b.r - a.r) * t;
    r.g = a.g + (b.g - a.g) * t;
    r.b = a.b + (b.b - a.b) * t;
    r.a = a.a + (b.a - a.a) * t;
    return r;
}

#define CLAMP(val, min, max) ((val) < (min) ? (min) : ((val) > (max) ? (max) : (val)))

static pipeline_rgba_t sample_texture(const fragment_texture_t* tex, float u, float v) {
    v = 1.0f - v;

    // --- Handle wrap or clamp ---
    if(tex->format & TEX_FMT_CLAMP) {
        u = fminf(fmaxf(u, 0.0f), 1.0f);
        v = fminf(fmaxf(v, 0.0f), 1.0f);
    } else {
        u = u - floorf(u);  // wrap
        v = v - floorf(v);
    }

    // --- Convert to texel space ---
    float fx = u * (float)tex->width;
    float fy = v * (float)tex->height;

    int x0 = (int)fx;
    int y0 = (int)fy;
    int x1 = x0 + 1;
    int y1 = y0 + 1;

    float tx = fx - x0;
    float ty = fy - y0;

    int w = tex->width;
    int h = tex->height;

    // --- Wrap or clamp in texel indices ---
    if(tex->format & TEX_FMT_CLAMP) {
        x0 = CLAMP(x0, 0, w - 1);
        x1 = CLAMP(x1, 0, w - 1);
        y0 = CLAMP(y0, 0, h - 1);
        y1 = CLAMP(y1, 0, h - 1);
    } else {
        x0 = (x0 % w + w) % w;
        x1 = (x1 % w + w) % w;
        y0 = (y0 % h + h) % h;
        y1 = (y1 % h + h) % h;
    }

    // --- Fetch and interpolate ---
    if(tex->format & TEX_FMT_BILINEAR) {
        pipeline_rgba_t c00 = fetch_texel(tex, x0, y0);
        pipeline_rgba_t c10 = fetch_texel(tex, x1, y0);
        pipeline_rgba_t c01 = fetch_texel(tex, x0, y1);
        pipeline_rgba_t c11 = fetch_texel(tex, x1, y1);

        pipeline_rgba_t cx0 = lerp_rgba(c00, c10, tx);
        pipeline_rgba_t cx1 = lerp_rgba(c01, c11, tx);

        return lerp_rgba(cx0, cx1, ty);
    } else {
        return fetch_texel(tex, x0, y0);
    }
}


void fragment(const rasterizer_fragment_t* fragment) {
    // Interpolate vertex attributes
    fragment_pixel_t pixel;

    // Interpolate position
    pixel.x = fragment->x;
    pixel.y = fragment->y;

    pixel.z = pipeline_primitive.a.pos[2] * fragment->w0 +
              pipeline_primitive.b.pos[2] * fragment->w1 +
              pipeline_primitive.c.pos[2] * fragment->w2;
    
    float inv_w = (pipeline_primitive.a.pos[3]) * fragment->w0 +
              (pipeline_primitive.b.pos[3]) * fragment->w1 +
              (pipeline_primitive.c.pos[3]) * fragment->w2;


    // Interpolate UV0 and lookup texture
    if(pipeline_primitive.geometry_config & GEOMETRY_CONFIG_ENABLE_UV0) {
        float u = pipeline_primitive.a.uv0[0] * fragment->w0 +
                  pipeline_primitive.b.uv0[0] * fragment->w1 +
                  pipeline_primitive.c.uv0[0] * fragment->w2;
        
        float v = pipeline_primitive.a.uv0[1] * fragment->w0 +
                  pipeline_primitive.b.uv0[1] * fragment->w1 +
                  pipeline_primitive.c.uv0[1] * fragment->w2;
        
        u /= inv_w;
        v /= inv_w;
        
        pipeline_rgba_t texil = sample_texture(&fragment_memory.tex0, u, v);

        fragment_memory.tev_reg[2][0] = texil.r;
        fragment_memory.tev_reg[2][1] = texil.g;
        fragment_memory.tev_reg[2][2] = texil.b;
        fragment_memory.tev_reg[2][3] = texil.a;
    }

    // Interpolate UV1 and lookup texture
    if(pipeline_primitive.geometry_config & GEOMETRY_CONFIG_ENABLE_UV1) {
        float u = pipeline_primitive.a.uv0[0] * fragment->w0 +
                  pipeline_primitive.b.uv0[0] * fragment->w1 +
                  pipeline_primitive.c.uv0[0] * fragment->w2;
        
        float v = pipeline_primitive.a.uv0[1] * fragment->w0 +
                  pipeline_primitive.b.uv0[1] * fragment->w1 +
                  pipeline_primitive.c.uv0[1] * fragment->w2;
        
        u /= inv_w;
        v /= inv_w;
        
        pipeline_rgba_t texil = sample_texture(&fragment_memory.tex1, u, v);

        fragment_memory.tev_reg[3][0] = texil.r;
        fragment_memory.tev_reg[3][1] = texil.g;
        fragment_memory.tev_reg[3][2] = texil.b;
        fragment_memory.tev_reg[3][3] = texil.a;
    }

    // Interpolate Color 0
    if(pipeline_primitive.geometry_config & GEOMETRY_CONFIG_ENABLE_COL0) {
        fragment_memory.tev_reg[0][0] =
            (pipeline_primitive.a.col0.r * fragment->w0 +
            pipeline_primitive.b.col0.r * fragment->w1 +
            pipeline_primitive.c.col0.r * fragment->w2) / inv_w;
        
        
        fragment_memory.tev_reg[0][1] =
            (pipeline_primitive.a.col0.g * fragment->w0 +
            pipeline_primitive.b.col0.g * fragment->w1 +
            pipeline_primitive.c.col0.g * fragment->w2) / inv_w;
        
        fragment_memory.tev_reg[0][2] =
            (pipeline_primitive.a.col0.b * fragment->w0 +
            pipeline_primitive.b.col0.b * fragment->w1 +
            pipeline_primitive.c.col0.b * fragment->w2) / inv_w;
        
        fragment_memory.tev_reg[0][3] =
            (pipeline_primitive.a.col0.a * fragment->w0 +
            pipeline_primitive.b.col0.a * fragment->w1 +
            pipeline_primitive.c.col0.a * fragment->w2) / inv_w;
    }

    // Interpolate Color 1
    if(pipeline_primitive.geometry_config & GEOMETRY_CONFIG_ENABLE_COL1) {
        fragment_memory.tev_reg[1][0] =
            (pipeline_primitive.a.col1.r * fragment->w0 +
            pipeline_primitive.b.col1.r * fragment->w1 +
            pipeline_primitive.c.col1.r * fragment->w2) / inv_w;
        
        
        fragment_memory.tev_reg[1][1] =
            (pipeline_primitive.a.col1.g * fragment->w0 +
            pipeline_primitive.b.col1.g * fragment->w1 +
            pipeline_primitive.c.col1.g * fragment->w2) / inv_w;
        
        fragment_memory.tev_reg[1][2] =
            (pipeline_primitive.a.col1.b * fragment->w0 +
            pipeline_primitive.b.col1.b * fragment->w1 +
            pipeline_primitive.c.col1.b * fragment->w2) / inv_w;
        
        fragment_memory.tev_reg[1][3] =
            (pipeline_primitive.a.col1.a * fragment->w0 +
            pipeline_primitive.b.col1.a * fragment->w1 +
            pipeline_primitive.c.col1.a * fragment->w2) / inv_w;
    }

    uint8_t stages = TEV_CONFIG_STAGE_COUNT(fragment_memory.config);
    for(int i = 0; i < stages; i++) {
        int op = fragment_memory.tev_ops[i];
        int ai = TEV_OP_A(op);
        int bi = TEV_OP_B(op);
        int ci = TEV_OP_C(op);
        int di = TEV_OP_D(op);
        int oi = TEV_OP_O(op);
        int clamp = TEV_OP_CLAMP(op);
        int mode = TEV_OP_MODE(op);

        for(int j = 0; j < 4; j++) {
            int a = fragment_memory.tev_reg[ai & 0b111][(ai & 0b1000) ? 3 : j];
            int b = fragment_memory.tev_reg[bi & 0b111][(bi & 0b1000) ? 3 : j];
            int c = fragment_memory.tev_reg[ci & 0b111][(ci & 0b1000) ? 3 : j];
            int d = fragment_memory.tev_reg[di & 0b111][(di & 0b1000) ? 3 : j];
            int o;

            if(mode == 0) {
                uint8_t mixa = (255 - c);
                uint8_t mixb = c;
                o = ((a * (int)mixa + b * (int)mixb) >> 8) + d;
            } else {
                int less =    (c < d)  ? (1 << 0) : 0;
                int greater = (c > d)  ? (1 << 1) : 0;
                int equal =   (c == d) ? (1 << 2) : 0;

                o = (less | greater | equal) ? b : a;
            }

            if(clamp) {
                if(o < 0) o = 0;
                if(o > 255) o = 255;
            }

            fragment_memory.tev_reg[oi & 0b111][(oi & 0b1000) ? 3 : j] = o;
        }
    }

    pixel.r = fragment_memory.tev_reg[0][0];
    pixel.g = fragment_memory.tev_reg[0][1];
    pixel.b = fragment_memory.tev_reg[0][2];
    pixel.a = fragment_memory.tev_reg[0][3];

    pixel_engine_fragment(&pixel);
}

void fragment_write_memory(uint8_t value, uint8_t address) {
    if(address >= sizeof(fragment_memory)) {
        return;
    }

    ((uint8_t*)(&fragment_memory))[address] = value;
}