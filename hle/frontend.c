#include "frontend.h"

#include "pipeline.h"
#include "rasterizer.h"
#include "fragment.h"
#include "pixel_engine.h"

#include <stdio.h>
#include <string.h>

#define COMMAND_PROCESSOR_NOP                0x00
#define COMMAND_PROCESSOR_DRAW_TRIANGLES     0x01
#define COMMAND_PROCESSOR_WRITE_MEMORY       0x02
#define COMMAND_PROCESSOR_WRITE_FRAGMENT     0x03
#define COMMAND_PROCESSOR_WRITE_PIXEL_ENGINE 0x04

typedef struct {
    float pos[3]; // Position
} vertex_format;

struct {
    uint32_t geometry_config; // 0x00 - 0x03
    float projection[6];      // 0x04 - 0x1B Compressed format
    float transform[3][4];    // 0x1C - 0x4B Transform matrix
    float viewport[4];        // 0x4C - 0x5C x_offset, y_offset, width, height
    float tex_mtx[2][2][3];
} frontend_memory;

static const uint8_t* consumer_buffer;
static size_t consumer_buffer_size;

// Used during interpolation, could be implemented as a fifo
static primitive_vertex_t primitive_buffer[2][8];

void frontend_reset() {
    memset(&frontend_memory, 0, sizeof(frontend_memory));
}

static void frontend_transform_position(primitive_vertex_t* vtx) {
    const float (*m)[4] = frontend_memory.transform;
    const float *p = vtx->pos;
    float x = p[0] * m[0][0] + p[1] * m[0][1] + p[2] * m[0][2] + m[0][3];
    float y = p[0] * m[1][0] + p[1] * m[1][1] + p[2] * m[1][2] + m[1][3];
    float z = p[0] * m[2][0] + p[1] * m[2][1] + p[2] * m[2][2] + m[2][3];
    vtx->pos[0] = x;
    vtx->pos[1] = y;
    vtx->pos[2] = z;
}

static void frontend_transform_uv(primitive_vertex_t* vtx) {
    if(frontend_memory.geometry_config & GEOMETRY_CONFIG_ENABLE_UV0) {
        const float (*m)[3] = frontend_memory.tex_mtx[0];
        const float *p = vtx->uv0;
        float x = p[0] * m[0][0] + p[1] * m[0][1] + m[0][2];
        float y = p[0] * m[1][0] + p[1] * m[1][1] + m[1][2];
        vtx->uv0[0] = x;
        vtx->uv0[1] = y;
    }
    if(frontend_memory.geometry_config & GEOMETRY_CONFIG_ENABLE_UV1) {
        const float (*m)[3] = frontend_memory.tex_mtx[1];
        const float *p = vtx->uv1;
        float x = p[0] * m[0][0] + p[1] * m[0][1] + m[0][2];
        float y = p[0] * m[1][0] + p[1] * m[1][1] + m[1][2];
        vtx->uv1[0] = x;
        vtx->uv1[1] = y;
    }
}

static void frontend_project_position(primitive_vertex_t* vtx) {
    const float *m = frontend_memory.projection;
    const float *p = vtx->pos;
    float x, y, z;
    if(frontend_memory.geometry_config & GEOMETRY_CONFIG_PERSPECTIVE) {
        // Perspective
        x = p[0] * m[0] + p[2] * m[1];
        y = p[1] * m[2] + p[2] * m[3];
        z = p[2] * m[4] + m[5];

        // W component, perspective divide
        vtx->pos[3] = -vtx->pos[2];
    } else {
        // Ortho
        x = p[0] * m[0] +  m[1];
        y = p[1] * m[2] +  m[3];
        z = p[2] * m[4] +  m[5];

        vtx->pos[3] = 1.0;
    }

    vtx->pos[0] = x;
    vtx->pos[1] = y;
    vtx->pos[2] = z;
}

static void frontend_viewport(primitive_vertex_t* vtx) {
    vtx->pos[0] = ((vtx->pos[0] + 1.0f) / 2.0f) * frontend_memory.viewport[2] + frontend_memory.viewport[0];
    vtx->pos[1] = (1.0 - (vtx->pos[1] + 1.0f) / 2.0f) * frontend_memory.viewport[3] + frontend_memory.viewport[1];
    vtx->pos[2] = vtx->pos[2] * 0.5f + 0.5f;
}

static void frontend_transform_vertex(primitive_vertex_t* vtx) {
    frontend_transform_position(vtx);
    frontend_transform_uv(vtx);
    frontend_project_position(vtx);
}

#define CC_LEFT   (1<<0)
#define CC_RIGHT  (1<<1)
#define CC_BOTTOM (1<<2)
#define CC_TOP    (1<<3)
#define CC_BACK   (1<<4)
#define CC_FRONT  (1<<5)

static uint8_t frontend_clip_code(primitive_vertex_t* vtx) {
    uint8_t code = 0;
    float x=vtx->pos[0], y=vtx->pos[1], z=vtx->pos[2], w=vtx->pos[3];

    if(x < -w) code |= CC_LEFT;
    if(x > w) code |= CC_RIGHT;
    if(y < -w) code |= CC_BOTTOM;
    if(y > w) code |= CC_TOP;
    if(z < -w) code |= CC_BACK;
    if(z > w) code |= CC_FRONT;

    return code;
}

static void frontend_prepare_perspective(primitive_vertex_t* vtx) {
    float rw = 1.0 / vtx->pos[3];

    vtx->pos[0] *= rw;
    vtx->pos[1] *= rw;
    vtx->pos[2] *= rw;

    if(frontend_memory.geometry_config & GEOMETRY_CONFIG_ENABLE_UV0) {
        vtx->uv0[0] *= rw; vtx->uv0[1] *= rw;
    }

    if(frontend_memory.geometry_config & GEOMETRY_CONFIG_ENABLE_UV1) {
        vtx->uv1[0] *= rw; vtx->uv1[1] *= rw;
    }

    if(frontend_memory.geometry_config & GEOMETRY_CONFIG_ENABLE_COL0) {
        vtx->col0.r *= rw; vtx->col0.g *= rw;
        vtx->col0.b *= rw; vtx->col0.a *= rw;
    }

    if(frontend_memory.geometry_config & GEOMETRY_CONFIG_ENABLE_COL1) {
        vtx->col1.r *= rw; vtx->col1.g *= rw;
        vtx->col1.b *= rw; vtx->col1.a *= rw;
    }

    vtx->pos[3] = rw;
}

static void frontend_push_triangle() {
    frontend_prepare_perspective(&pipeline_primitive.a);
    frontend_prepare_perspective(&pipeline_primitive.b);
    frontend_prepare_perspective(&pipeline_primitive.c);
    frontend_viewport(&pipeline_primitive.a);
    frontend_viewport(&pipeline_primitive.b);
    frontend_viewport(&pipeline_primitive.c);

    rasterizer_triangle_t raster_triangle;

    raster_triangle.ax = pipeline_primitive.a.pos[0];
    raster_triangle.ay = pipeline_primitive.a.pos[1];
    raster_triangle.bx = pipeline_primitive.b.pos[0];
    raster_triangle.by = pipeline_primitive.b.pos[1];
    raster_triangle.cx = pipeline_primitive.c.pos[0];
    raster_triangle.cy = pipeline_primitive.c.pos[1];

    pipeline_primitive.geometry_config = frontend_memory.geometry_config;

    rasterizer(&raster_triangle);
}

static float signed_distance(const float* v, uint8_t bit) {
    switch(bit) {
        case CC_LEFT: return v[0] + v[3];
        case CC_RIGHT: return v[3] - v[0];
        
        case CC_BOTTOM: return v[1] + v[3];
        case CC_TOP: return v[3] - v[1];

        case CC_BACK: return v[2] + v[3];
        case CC_FRONT: return v[3] - v[2];
    }

    return 0;
}

static void frontend_vertex_interpolate(primitive_vertex_t* v, const primitive_vertex_t* a, const primitive_vertex_t* b, float dA, float dB) {
    // t in [0,1]
    float t = dA / (dA - dB);
    
    v->pos[0] = a->pos[0] + t * (b->pos[0] - a->pos[0]);
    v->pos[1] = a->pos[1] + t * (b->pos[1] - a->pos[1]);
    v->pos[2] = a->pos[2] + t * (b->pos[2] - a->pos[2]);
    v->pos[3] = a->pos[3] + t * (b->pos[3] - a->pos[3]);

    // Interpolate attributes
    if(frontend_memory.geometry_config & GEOMETRY_CONFIG_ENABLE_UV0) {
        v->uv0[0] = a->uv0[0] + t * (b->uv0[0] - a->uv0[0]);
        v->uv0[1] = a->uv0[1] + t * (b->uv0[1] - a->uv0[1]);
    }

    if(frontend_memory.geometry_config & GEOMETRY_CONFIG_ENABLE_UV1) {
        v->uv1[0] = a->uv1[0] + t * (b->uv1[0] - a->uv1[0]);
        v->uv1[1] = a->uv1[1] + t * (b->uv1[1] - a->uv1[1]);
    }

    if(frontend_memory.geometry_config & GEOMETRY_CONFIG_ENABLE_COL0) {
        v->col0.r = a->col0.r + t * ((int)b->col0.r - a->col0.r);
        v->col0.g = a->col0.g + t * ((int)b->col0.g - a->col0.g);
        v->col0.b = a->col0.b + t * ((int)b->col0.b - a->col0.b);
        v->col0.a = a->col0.a + t * ((int)b->col0.a - a->col0.a);
    }

    if(frontend_memory.geometry_config & GEOMETRY_CONFIG_ENABLE_COL1) {
        v->col1.r = a->col1.r + t * ((int)b->col1.r - a->col1.r);
        v->col1.g = a->col1.g + t * ((int)b->col1.g - a->col1.g);
        v->col1.b = a->col1.b + t * ((int)b->col1.b - a->col1.b);
        v->col1.a = a->col1.a + t * ((int)b->col1.a - a->col1.a);
    }
}

#define INVERSE_SIGN(a, b) ((a >= 0 && b < 0) || (a < 0 && b >= 0))

// Clips the current primitive, and sends each out to the rasterizer
static void frontend_clipping() {
    uint8_t ac = frontend_clip_code(primitive_buffer[0] + 0);
    uint8_t bc = frontend_clip_code(primitive_buffer[0] + 1);
    uint8_t cc = frontend_clip_code(primitive_buffer[0] + 2);

    uint8_t or = ac | bc | cc;
    uint8_t and = ac & bc & cc;

    // Early Reject
    if(and != 0) {
        return;
    }

    // Early Accept
    if(or == 0) {
        pipeline_primitive.a = primitive_buffer[0][0];
        pipeline_primitive.b = primitive_buffer[0][1];
        pipeline_primitive.c = primitive_buffer[0][2];
        frontend_push_triangle();
        return;
    }
    
    primitive_vertex_t* in_buffer = primitive_buffer[0];
    int in_count = 3;

    primitive_vertex_t* out_buffer = primitive_buffer[1];

    for(int bit = 1; bit < (1<<6); bit <<= 1) {
        // Early skip if no vertex touches this plane
        if(!(or & bit))
            continue;

        int out_count = 0;
        for(int i = 0; i < in_count; i++) {
            // Next vertex
            int j = (i + 1) % in_count;

            float da = signed_distance(in_buffer[i].pos, bit);
            float db = signed_distance(in_buffer[j].pos, bit);

            bool inside_a = da >= 0;
            bool inside_b = db >= 0;

            if(inside_a) {
                out_buffer[out_count++] = in_buffer[i];
            }

            // Crosses
            if(inside_a ^ inside_b) {
                frontend_vertex_interpolate(&out_buffer[out_count++],
                            &in_buffer[i], &in_buffer[j],
                            da, db);
            }
        }

        // Clipped
        if(out_count < 3) {
            return;
        }

        // Swap buffers
        primitive_vertex_t* sw = in_buffer;
        in_buffer = out_buffer;
        out_buffer = sw;

        // Set count
        in_count = out_count;
    }

    if(in_count < 3)
        return;

    pipeline_primitive.a = in_buffer[0];
    pipeline_primitive.b = in_buffer[1];
    pipeline_primitive.c = in_buffer[2];
    frontend_push_triangle();

    if(in_count > 3) {
        // Emit triangles
        for(int i = 1; i + 1 < in_count; i++) {
            pipeline_primitive.a = in_buffer[0];
            pipeline_primitive.b = in_buffer[i];
            pipeline_primitive.c = in_buffer[i+1];
            frontend_push_triangle();
        }
    }
}

static void frontend_consume(void* o, size_t s) {
    if(s > consumer_buffer_size) {
        s = consumer_buffer_size;
        printf("UPGX frontend consumer underrun.\n");
    }

    memcpy(o, consumer_buffer, s);
    consumer_buffer += s;
    consumer_buffer_size -= s;
}

static void frontend_consume_vertex(primitive_vertex_t* vtx) {
    frontend_consume(vtx->pos, 3 * sizeof(float));
    if(frontend_memory.geometry_config & GEOMETRY_CONFIG_ENABLE_UV0)
        frontend_consume(vtx->uv0, sizeof(vtx->uv0));
    if(frontend_memory.geometry_config & GEOMETRY_CONFIG_ENABLE_UV1)
        frontend_consume(vtx->uv1, sizeof(vtx->uv1));
    if(frontend_memory.geometry_config & GEOMETRY_CONFIG_ENABLE_COL0)
        frontend_consume(&vtx->col0, sizeof(vtx->col0));
    if(frontend_memory.geometry_config & GEOMETRY_CONFIG_ENABLE_COL1)
        frontend_consume(&vtx->col1, sizeof(vtx->col1));
}

static void frontend_consume_triangles() {
    uint16_t triangles;
    frontend_consume(&triangles, sizeof(triangles));
    triangles++;
    for(int i = 0; i < triangles; i ++) {
        frontend_consume_vertex(primitive_buffer[0] + 0);
        frontend_consume_vertex(primitive_buffer[0] + 1);
        frontend_consume_vertex(primitive_buffer[0] + 2);

        frontend_transform_vertex(primitive_buffer[0] + 0);
        frontend_transform_vertex(primitive_buffer[0] + 1);
        frontend_transform_vertex(primitive_buffer[0] + 2);

        frontend_clipping();
    }
}

static void frontend_consume_write_memory() {
    uint8_t start;
    uint8_t size;
    frontend_consume(&start, 1);
    frontend_consume(&size, 1);
    size++;

    if(start + size > sizeof(frontend_memory)) {
        printf("Frontend memory write out of bounds!\n");
        return;
    }

    uint16_t* data = (uint16_t*)&frontend_memory;
    frontend_consume(data + start, (size_t)size * 2);
}

static void frontend_consume_write_fragment() {
    uint8_t start;
    uint8_t size;
    frontend_consume(&start, 1);
    frontend_consume(&size, 1);
    size++;

    for(int i = 0; i < size; i++) {
        uint8_t b;
        frontend_consume(&b, 1);
        fragment_write_memory(b, start+i);
    }
}

static void frontend_consume_write_pixel_engine() {
    uint8_t start;
    uint8_t size;
    frontend_consume(&start, 1);
    frontend_consume(&size, 1);
    size++;

    for(int i = 0; i < size; i++) {
        uint8_t b;
        frontend_consume(&b, 1);
        pixel_engine_write_memory(b, start+i);
    }
}

static void frontend_consume_command() {
    uint8_t command;
    frontend_consume(&command, 1);

    switch(command) {
        case COMMAND_PROCESSOR_NOP:
        default:
            break;
        
        case COMMAND_PROCESSOR_DRAW_TRIANGLES:
            frontend_consume_triangles();
            break;
        
        case COMMAND_PROCESSOR_WRITE_MEMORY:
            frontend_consume_write_memory();
            break;
        
        case COMMAND_PROCESSOR_WRITE_FRAGMENT:
            frontend_consume_write_fragment();
            break;
        
        case COMMAND_PROCESSOR_WRITE_PIXEL_ENGINE:
            frontend_consume_write_pixel_engine();
            break;
    }
}

void frontend_command_buffer(const uint8_t* buffer, size_t size) {
    consumer_buffer = buffer;
    consumer_buffer_size = size;

    while(consumer_buffer_size > 0) {
        frontend_consume_command();
    }
}
