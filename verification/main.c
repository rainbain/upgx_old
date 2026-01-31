#include <stdio.h>

#include "lodepng.h"

#include "demo/demos.h"
#include "driver/emulator.h"

static void save_framebuffer(const char* path, const demo_output_t* out) {
    unsigned error = lodepng_encode32_file(path, out->framebuffer, out->width, out->height);

    /*if there's an error, display it*/
    if(error) {
        printf("error saving %s, %u: %s\n", path, error, lodepng_error_text(error));
    }
}

int main(int argc, char *argv[]) {
    if(argc < 3) {
        printf("verification [TEST] [ASSETS]\n");
        return -1;
    }
    
    const char* demo_name = argv[1];
    const char* asset_folder = argv[2];

    demo_t* d = demo_get(demo_name);
    if(d == NULL) {
        printf("Failed to find demo %s.\n", demo_name);
        return -1;
    }

    emulator_initialize(&hle);

    void* h = d->load(asset_folder, &hle);
    if(h == NULL)
        return -1;
    
    for(int i = 0; i < d->total_demo_count; i++) {
        demo_output_t out;
        if(d->render(h, &out, i) < 0)
            goto CLEANUP;

        char path[260];
        snprintf(path, sizeof(path), "out-%d.png", i);
        save_framebuffer(path, &out);
    }

CLEANUP:
    d->cleanup(h);
    emulator_cleanup(&hle);
    
    return 0;
}