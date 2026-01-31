#include "demo/demos.h"

#include "driver/upgx.h"

#include "../demo_util.h"


#include <stdlib.h>
#include <stdio.h>

#define FIFO_SIZE 4096

#define FB_WIDTH 640
#define FB_HEIGHT 480

typedef struct {
    uint8_t image[FB_HEIGHT*FB_WIDTH*4];
    emulator_t* emu;
    upgx_texobj_t coup;
    upgx_texobj_t dice;
} d2_textures_t;

#define FRAME_BUFFER_ADDRESS (0)
#define Z_BUFFER_ADDRESS (FRAME_BUFFER_ADDRESS + 614400)
#define COUP_TEX_ADDRESS (Z_BUFFER_ADDRESS + 614400)
#define DICE_TEX_ADDRESS (COUP_TEX_ADDRESS + 2230272)

static void* d2_textures_load(const char* asset_folder, emulator_t* emulator) {
    d2_textures_t* this = (d2_textures_t*)calloc(1, sizeof(d2_textures_t));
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

    char path[260];
    snprintf(path, sizeof(path), "%s/d2_textures/coup.png", asset_folder);
    demo_util_load_texture(path, 1052, 1046, emulator->memory + COUP_TEX_ADDRESS, UPGX_TEX_FMT_I8);

    snprintf(path, sizeof(path), "%s/d2_textures/dice.png", asset_folder);
    demo_util_load_texture(path, 800, 600, emulator->memory + DICE_TEX_ADDRESS, UPGX_TEX_FMT_IA8);


    return this;
}

static int d2_textures_render(void* handle, demo_output_t* output, int demo_count) {
    d2_textures_t* this = (d2_textures_t*)handle;

    upgx_create_texture(&this->coup, COUP_TEX_ADDRESS, 1052, 1046, UPGX_TEX_FMT_I8 | UPGX_TEX_FMT_BILINEAR | (demo_count == 1 ? UPGX_TEX_FMT_CLAMP : 0));
    upgx_create_texture(&this->dice, DICE_TEX_ADDRESS, 800, 600, UPGX_TEX_FMT_IA8 | UPGX_TEX_FMT_BILINEAR | (demo_count == 1 ? UPGX_TEX_FMT_CLAMP : 0));

    // Default Transform
    matrix34 model;
    matrix34_identity(model);
    upgx_set_transform(model);

    // Texture Transforms
    matrix23 tex_mtx_scale;
    matrix23 tex_mtx_trans;
    matrix23 tex_mtx;
    matrix23_scale(tex_mtx_scale, &vec2_new(2.0, 2.0));
    matrix23_translation(tex_mtx_trans, &vec2_new(-0.5, -0.5));
    matrix23_multiply(tex_mtx, tex_mtx_trans, tex_mtx_scale);
    upgx_set_texmtx(TEX_MTX_0, tex_mtx);

    // Configure Framebuffer
    upgx_set_framebuffer_size(FB_WIDTH, FB_HEIGHT);
    upgx_set_framebuffer(FRAME_BUFFER_ADDRESS);
    upgx_set_z_buffer(Z_BUFFER_ADDRESS);

    upgx_clear(27, 38, 49, 255);

    //
    // Draw Scene
    //

    upgx_flash_texture(&this->coup, TEX_SLOT_0);

    upgx_tev_config(1);
    upgx_tev_load_color(TEV_REG_USR0, 0, 0, 0, 0);
    upgx_tev_load_color(TEV_REG_USR1, 255, 255, 255, 255);
    upgx_tev_operation(0, TEV_REG_USR0, TEV_REG_USR1, TEV_REG_TEX0, TEV_REG_USR0, 
        TEV_REG_COL0, true, TEV_MODE_MIX);

    upgx_set_vertex_format(VERTEX_FORMAT_UV0);

    // Draw when Z values are less than or equal to stored Z
    // Use dithering here
    upgx_write_pe_config(PE_CONFIG_COLOR_ENABLE |
                         PE_CONFIG_Z_ENABLE | PE_CONFIG_Z_CMP_LESS | PE_CONFIG_Z_COMPARE);
    
    // Standard UI ortho
    matrix4 projection;
    matrix4_orthographic(projection, -0.1, 1.1, 1.1, -0.1, 0.0, 100.0);
    upgx_set_projection(projection, false);

    upgx_begin(2);
    upgx_position3f(0.0, 0.0, -5.0);
    upgx_texcoord2f(0.0, 1.0);

    upgx_position3f(0.0, 1.0, -5.0);
    upgx_texcoord2f(0.0, 0.0);

    upgx_position3f(1.0, 1.0, -5.0);
    upgx_texcoord2f(1.0, 0.0);


    upgx_position3f(1.0, 1.0, -5.0);
    upgx_texcoord2f(1.0, 0.0);

    upgx_position3f(1.0, 0.0, -5.0);
    upgx_texcoord2f(1.0, 1.0);

    upgx_position3f(0.0, 0.0, -5.0);
    upgx_texcoord2f(0.0, 1.0);
    upgx_end();

    upgx_tev_load_color(TEV_REG_USR1, 30, 200, 0, 255);
    matrix23_identity(tex_mtx);
    upgx_set_texmtx(TEX_MTX_0, tex_mtx);

    upgx_flash_texture(&this->dice, TEX_SLOT_0);

    upgx_begin(2);
    upgx_position3f(0.0, 0.0, -4.0);
    upgx_texcoord2f(0.0, 1.0);

    upgx_position3f(0.0, 1.0, -4.0);
    upgx_texcoord2f(0.0, 0.0);

    upgx_position3f(1.0, 1.0, -4.0);
    upgx_texcoord2f(1.0, 0.0);


    upgx_position3f(1.0, 1.0, -4.0);
    upgx_texcoord2f(1.0, 0.0);

    upgx_position3f(1.0, 0.0, -4.0);
    upgx_texcoord2f(1.0, 1.0);

    upgx_position3f(0.0, 0.0, -4.0);
    upgx_texcoord2f(0.0, 1.0);
    upgx_end();

    upgx_flush();


    // Convert Framebuffer to RGBA32
    upgx_copy_fb(FRAME_BUFFER_ADDRESS, this->image, FB_WIDTH, FB_HEIGHT);

    output->framebuffer = this->image;
    output->width = FB_WIDTH;
    output->height = FB_HEIGHT;

    return 0;
}

static void d2_textures_cleanup(void* handle) {
    upgx_cleanup();
    free(handle);
}

demo_t d2_textures = {
    .demo_name = "d2_textures",
    .total_demo_count = 2,

    .load = d2_textures_load,
    .render = d2_textures_render,
    .cleanup = d2_textures_cleanup
};