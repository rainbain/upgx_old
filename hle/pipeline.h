#pragma once

#include <stdint.h>

#define GEOMETRY_CONFIG_ENABLE_UV0  (1<<0)
#define GEOMETRY_CONFIG_ENABLE_UV1  (1<<1)
#define GEOMETRY_CONFIG_ENABLE_COL0 (1<<2)
#define GEOMETRY_CONFIG_ENABLE_COL1 (1<<3)
#define GEOMETRY_CONFIG_PERSPECTIVE (1<<4) // 0: Ortho, 1: Perspective

typedef struct {
    uint8_t r, g, b, a;
} pipeline_rgba_t;

typedef struct {
    float pos[4];
    float inv_w;
    float uv0[2];
    float uv1[2];
    pipeline_rgba_t col0;
    pipeline_rgba_t col1;
} primitive_vertex_t;

typedef struct {
    uint32_t geometry_config;
    primitive_vertex_t a, b, c;
} primitive_t;

extern primitive_t pipeline_primitive;

typedef struct {
    float ax, ay;
    float bx, by;
    float cx, cy;
} rasterizer_triangle_t;

typedef struct {
    int x, y;
    float w0, w1, w2;
} rasterizer_fragment_t;

typedef struct {
    int x, y;
    uint8_t r, g, b, a;
    float z;
} fragment_pixel_t;