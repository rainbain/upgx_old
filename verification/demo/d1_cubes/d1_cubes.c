#include "demo/demos.h"

#include "driver/upgx.h"

#include "../demo_util.h"

#include <stdlib.h>
#include <stdio.h>

#define FIFO_SIZE 4096

#define FB_WIDTH 320
#define FB_HEIGHT 240

typedef struct {
    uint8_t image[FB_HEIGHT*FB_WIDTH*4];
    emulator_t* emu;
    upgx_texobj_t awesomeface;
    upgx_texobj_t container;
} d1_cubes_t;

#define FRAME_BUFFER_ADDRESS (0)
#define Z_BUFFER_ADDRESS (FRAME_BUFFER_ADDRESS + 163840)
#define AWESOMEFACE_TEX_ADDRESS (Z_BUFFER_ADDRESS + 163840)
#define CONTAINER_TEX_ADDRESS (AWESOMEFACE_TEX_ADDRESS + 8192)

static void* d1_cubes_load(const char* asset_folder, emulator_t* emulator) {
    d1_cubes_t* this = (d1_cubes_t*)calloc(1, sizeof(d1_cubes_t));
    this->emu = emulator;
    if(this == NULL) {
        printf("Failed to allocate d1_cubes_t object.\n");
        return NULL;
    }
    
    if(upgx_initialize(FIFO_SIZE, emulator) < 0) {
        free(this);
        return NULL;
    }

    upgx_viewport(0, 0, FB_WIDTH, FB_HEIGHT);

    char path[260];
    snprintf(path, sizeof(path), "%s/d1_cubes/awesomeface.png", asset_folder);
    demo_util_load_texture(path, 64, 64, emulator->memory + AWESOMEFACE_TEX_ADDRESS, UPGX_TEX_FMT_RGBA4444);
    upgx_create_texture(&this->awesomeface, AWESOMEFACE_TEX_ADDRESS, 64, 64, UPGX_TEX_FMT_RGBA4444 | UPGX_TEX_FMT_BILINEAR);

    snprintf(path, sizeof(path), "%s/d1_cubes/container.png", asset_folder);
    demo_util_load_texture(path, 64, 64, emulator->memory + CONTAINER_TEX_ADDRESS, UPGX_TEX_FMT_RGB565);
    upgx_create_texture(&this->container, CONTAINER_TEX_ADDRESS, 64, 64, UPGX_TEX_FMT_RGB565 | UPGX_TEX_FMT_BILINEAR);

    return this;
}

static void d1_cubes_draw_cube() {
    #define V(x,y,z,u,v) \
        upgx_position3f(x,y,z); \
        upgx_texcoord2f(u,v); \
        upgx_texcoord2f(u,v);

    // Draw 12 triangles to make a cube
    upgx_begin(12);
    // +Z (front)
    V(-0.5,-0.5, 0.5, 0,0);
    V( 0.5,-0.5, 0.5, 1,0);
    V( 0.5, 0.5, 0.5, 1,1);

    V(-0.5,-0.5, 0.5, 0,0);
    V( 0.5, 0.5, 0.5, 1,1);
    V(-0.5, 0.5, 0.5, 0,1);

    // -Z (back)
    V( 0.5,-0.5,-0.5, 0,0);
    V(-0.5,-0.5,-0.5, 1,0);
    V(-0.5, 0.5,-0.5, 1,1);

    V( 0.5,-0.5,-0.5, 0,0);
    V(-0.5, 0.5,-0.5, 1,1);
    V( 0.5, 0.5,-0.5, 0,1);

    // +X (right)
    V( 0.5,-0.5, 0.5, 0,0);
    V( 0.5,-0.5,-0.5, 1,0);
    V( 0.5, 0.5,-0.5, 1,1);

    V( 0.5,-0.5, 0.5, 0,0);
    V( 0.5, 0.5,-0.5, 1,1);
    V( 0.5, 0.5, 0.5, 0,1);

    // -X (left)
    V(-0.5,-0.5,-0.5, 0,0);
    V(-0.5,-0.5, 0.5, 1,0);
    V(-0.5, 0.5, 0.5, 1,1);

    V(-0.5,-0.5,-0.5, 0,0);
    V(-0.5, 0.5, 0.5, 1,1);
    V(-0.5, 0.5,-0.5, 0,1);

    // +Y (top)
    V(-0.5, 0.5, 0.5, 0,0);
    V( 0.5, 0.5, 0.5, 1,0);
    V( 0.5, 0.5,-0.5, 1,1);

    V(-0.5, 0.5, 0.5, 0,0);
    V( 0.5, 0.5,-0.5, 1,1);
    V(-0.5, 0.5,-0.5, 0,1);

    // -Y (bottom)
    V(-0.5,-0.5,-0.5, 0,0);
    V( 0.5,-0.5,-0.5, 1,0);
    V( 0.5,-0.5, 0.5, 1,1);

    V(-0.5,-0.5,-0.5, 0,0);
    V( 0.5,-0.5, 0.5, 1,1);
    V(-0.5,-0.5, 0.5, 0,1);
    upgx_end();

    #undef V
}




static int d1_cubes_render(void* handle, demo_output_t* output, int demo_count) {
    d1_cubes_t* this = (d1_cubes_t*)handle;

    // Default Transform
    matrix34 model;
    matrix34_identity(model);
    upgx_set_transform(model);

    matrix23 model_tex;
    matrix23_identity(model_tex);
    upgx_set_texmtx(TEX_MTX_0, model_tex);
    upgx_set_texmtx(TEX_MTX_1, model_tex);

    // Configure Framebuffer
    upgx_set_framebuffer_size(FB_WIDTH, FB_HEIGHT);
    upgx_set_framebuffer(FRAME_BUFFER_ADDRESS);
    upgx_set_z_buffer(Z_BUFFER_ADDRESS);

    upgx_clear(27, 38, 49, 255);

    //
    // Draw Scene
    //

    matrix4 projection;
    matrix4_perspective(projection, 60.0 / 180.0 * 3.14159, (float)FB_WIDTH / (float)FB_HEIGHT, 0.1, 100.0);
    upgx_set_projection(projection, true);

    matrix34_identity(model);
    upgx_set_transform(model);

    upgx_write_pe_config(PE_CONFIG_COLOR_ENABLE | PE_CONFIG_DITHER_ENABLE |
                         PE_CONFIG_Z_ENABLE | PE_CONFIG_Z_CMP_LESS | PE_CONFIG_Z_COMPARE);

    upgx_set_vertex_format(VERTEX_FORMAT_COL0);
    upgx_tev_config(0);

    upgx_begin(2);
    upgx_position3f(-15.0, -10.0, -15.0); // 0
    upgx_color4b(76, 199, 182, 255);
    upgx_position3f(-15.0, 10.0, -15.0); // 1
    upgx_color4b(113, 76, 199, 255);
    upgx_position3f(15.0, 10.0, -15.0);  // 2
    upgx_color4b(192, 64, 199, 255);

    upgx_position3f(15.0, 10.0, -15.0);  // 2
    upgx_color4b(192, 64, 199, 255);
    upgx_position3f(15.0, -10.0, -15.0); // 3
    upgx_color4b(64, 189, 133, 255);
    upgx_position3f(-15.0, -10.0, -15.0);  // 0
    upgx_color4b(76, 199, 182, 255);
    upgx_end();

    upgx_set_vertex_format(VERTEX_FORMAT_UV0 | VERTEX_FORMAT_UV1);

    // Draw when Z values are less than or equal to stored Z
    // Use dithering here
    upgx_write_pe_config(PE_CONFIG_COLOR_ENABLE |
                         PE_CONFIG_Z_ENABLE | PE_CONFIG_Z_CMP_LESS | PE_CONFIG_Z_COMPARE);

    upgx_flash_texture(&this->awesomeface, TEX_SLOT_0);
    upgx_flash_texture(&this->container, TEX_SLOT_1);

    upgx_tev_config(1);
    upgx_tev_load_color(TEV_REG_USR0, 0, 0, 0, 0);
    upgx_tev_load_color(TEV_REG_USR1, 0, 0, 0, 255);

    upgx_tev_operation(0, TEV_REG_TEX1, TEV_REG_TEX0, TEV_REG_USR0_ALPHA, TEV_REG_USR0, 
        TEV_REG_COL0, true, TEV_MODE_MIX);
    demo_util_transform(model, &vec3_new(-2.0, 0.0, -4.0), &vec3_new(0.5, -0.4, -0.0));
    upgx_set_transform(model);
    d1_cubes_draw_cube();

    upgx_tev_operation(0, TEV_REG_TEX1, TEV_REG_TEX0, TEV_REG_USR1_ALPHA, TEV_REG_USR0, 
        TEV_REG_COL0, true, TEV_MODE_MIX);
    demo_util_transform(model, &vec3_new(0.0, 0.0, -4.0), &vec3_new(6.3421, -3.851, -69.289));
    upgx_set_transform(model);
    d1_cubes_draw_cube();

    upgx_tev_operation(0, TEV_REG_TEX1, TEV_REG_TEX0, TEV_REG_TEX0_ALPHA, TEV_REG_USR0, 
        TEV_REG_COL0, true, TEV_MODE_MIX);
    demo_util_transform(model, &vec3_new(2.0, 0.0, -4.0), &vec3_new(-23.0, 1.0, -3.0));
    upgx_set_transform(model);
    d1_cubes_draw_cube();

    upgx_flush();


    // Convert Framebuffer to RGBA32
    upgx_copy_fb(FRAME_BUFFER_ADDRESS, this->image, FB_WIDTH, FB_HEIGHT);

    output->framebuffer = this->image;
    output->width = FB_WIDTH;
    output->height = FB_HEIGHT;

    return 0;
}

static void d1_cubes_cleanup(void* handle) {
    upgx_cleanup();
    free(handle);
}

demo_t d1_cubes = {
    .demo_name = "d1_cubes",
    .total_demo_count = 1,

    .load = d1_cubes_load,
    .render = d1_cubes_render,
    .cleanup = d1_cubes_cleanup
};