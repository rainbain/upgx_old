#include <stdio.h>

#include "rasterizer.h"
#include "fragment.h"

#include "math.h"

static float edge_function(float ax, float ay, float bx, float by, float cx, float cy) {
    return (cx - ax) * (by - ay) - (cy - ay) * (bx - ax);
}

void rasterizer(const rasterizer_triangle_t* triangle) {
    // Compute bounding box
    int minx = fminf(fminf(triangle->ax, triangle->bx), triangle->cx);
    int miny = fminf(fminf(triangle->ay, triangle->by), triangle->cy);
    int maxx = fmaxf(fmaxf(triangle->ax, triangle->bx), triangle->cx);
    int maxy = fmaxf(fmaxf(triangle->ay, triangle->by), triangle->cy);

    float area = edge_function(triangle->ax, triangle->ay, triangle->bx, triangle->by, triangle->cx, triangle->cy);

    rasterizer_fragment_t fragment_out;

    // Pixels inside of bounding box
    for(fragment_out.y = miny; fragment_out.y <= maxy; fragment_out.y++) {
        for(fragment_out.x = minx; fragment_out.x <= maxx; fragment_out.x++) {
            float px = fragment_out.x + 0.5;
            float py = fragment_out.y + 0.5;

            fragment_out.w0 = edge_function(triangle->bx, triangle->by, triangle->cx, triangle->cy, px, py);
            fragment_out.w1 = edge_function(triangle->cx, triangle->cy, triangle->ax, triangle->ay, px, py);
            fragment_out.w2 = edge_function(triangle->ax, triangle->ay, triangle->bx, triangle->by, px, py);

            // If in triangle
            // CODE AFTER OR IS TEMPORARY
            if((fragment_out.w0 >= 0 && fragment_out.w1 >= 0 && fragment_out.w2 >= 0) ||
                (fragment_out.w0 <= 0 && fragment_out.w1 <= 0 && fragment_out.w2 <= 0)) {
                fragment_out.w0 /= area;
                fragment_out.w1 /= area;
                fragment_out.w2 /= area;

                fragment(&fragment_out);
            }
        }
    }
}