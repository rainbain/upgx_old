#include "demo/demos.h"

#include "driver/upgx.h"


#include <stdlib.h>
#include <stdio.h>

#define FIFO_SIZE 4096

#define FB_WIDTH 320
#define FB_HEIGHT 240

typedef struct {
    uint8_t image[FB_HEIGHT*FB_WIDTH*4];
    emulator_t* emu;
} d0_triangle_t;

static void* d0_triangle_load(const char* asset_folder, emulator_t* emulator) {
    d0_triangle_t* this = (d0_triangle_t*)calloc(1, sizeof(d0_triangle_t));
    this->emu = emulator;
    if(this == NULL) {
        printf("Failed to allocate d0_triangle object.\n");
        return NULL;
    }
    
    if(upgx_initialize(FIFO_SIZE, emulator) < 0) {
        free(this);
        return NULL;
    }

    upgx_viewport(0, 0, FB_WIDTH, FB_HEIGHT);

    return this;
}

#define FRAME_BUFFER_ADDRESS (0)

// make sure its tile aligned
#define Z_BUFFER_ADDRESS (163840)

static int d0_triangle_render(void* handle, demo_output_t* output, int demo_count) {
    d0_triangle_t* this = (d0_triangle_t*)handle;

    // Default Transform
    matrix34 model;
    matrix34_identity(model);
    upgx_set_transform(model);

    // Configure Framebuffer
    upgx_set_framebuffer_size(FB_WIDTH, FB_HEIGHT);
    upgx_set_framebuffer(FRAME_BUFFER_ADDRESS);
    upgx_set_z_buffer(Z_BUFFER_ADDRESS);

    upgx_clear(27, 38, 49, 255);

    //
    // Draw Scene
    //

    upgx_set_vertex_format(VERTEX_FORMAT_COL0);

    // Draw when Z values are less than or equal to stored Z
    // Use dithering here
    upgx_write_pe_config(PE_CONFIG_COLOR_ENABLE | PE_CONFIG_DITHER_ENABLE |
                         PE_CONFIG_Z_ENABLE | PE_CONFIG_Z_CMP_LESS | PE_CONFIG_Z_COMPARE);
    
    // Standard UI ortho
    matrix4 projection;
    matrix4_orthographic(projection, 0.0, FB_WIDTH, FB_HEIGHT, 0.0, 0.0, 100.0);
    upgx_set_projection(projection, false);

    upgx_begin(1);
    upgx_position3f(FB_WIDTH / 2, 0.0, -5.0);
    upgx_color4b(255, 0, 0, 255);
    upgx_position3f(0, FB_HEIGHT, -1.0);
    upgx_color4b(0, 255, 0, 0);
    upgx_position3f(FB_WIDTH, FB_HEIGHT, -5.0);
    upgx_color4b(0, 0, 255, 0);
    upgx_end();

    upgx_flush();


    // Convert Framebuffer to RGBA32
    upgx_copy_fb(FRAME_BUFFER_ADDRESS, this->image, FB_WIDTH, FB_HEIGHT);

    output->framebuffer = this->image;
    output->width = FB_WIDTH;
    output->height = FB_HEIGHT;

    return 0;
}

static void d0_triangle_cleanup(void* handle) {
    upgx_cleanup();
    free(handle);
}

demo_t d0_triangle = {
    .demo_name = "d0_triangle",
    .total_demo_count = 1,

    .load = d0_triangle_load,
    .render = d0_triangle_render,
    .cleanup = d0_triangle_cleanup
};