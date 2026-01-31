#include "demos.h"

#include <string.h>

extern demo_t d0_triangle;
extern demo_t d1_cubes;
extern demo_t d2_textures;

demo_t* demos[] = {
    &d0_triangle,
    &d1_cubes,
    &d2_textures,
    NULL
};

demo_t* demo_get(const char* name) {
    demo_t** demo = demos;

    while(*demo != NULL) {
        if(strcmp((*demo)->demo_name, name) == 0) {
            return (*demo);
        }
        demo++;
    }

    return NULL;
}