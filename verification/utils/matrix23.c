
#include "matrix23.h"

#include <math.h>

void matrix23_identity(matrix23 mtx) {
    mtx[0][0] = 1.0f;
    mtx[0][1] = 0.0f;
    mtx[0][2] = 0.0f;

    mtx[1][0] = 0.0f;
    mtx[1][1] = 1.0f;
    mtx[1][2] = 0.0f;
}

void matrix23_rotate(matrix23 mtx, float angle) {
    float c = cosf(angle);
    float s = sinf(angle);

    mtx[0][0] = c; mtx[0][1] = s; mtx[0][2] = 0.0;
    mtx[1][0] = -s; mtx[1][1] = c; mtx[1][2] = 0.0;
}

void matrix23_translation(matrix23 mtx, const vec2* pos) {
    mtx[0][0] = 1.0; mtx[0][1] = 0; mtx[0][2] = pos->x;
    mtx[1][0] = 0; mtx[1][1] = 1.0; mtx[1][2] = pos->y;
}

void matrix23_scale(matrix23 mtx, const vec2* scale) {
    mtx[0][0] = scale->x; mtx[0][1] = 0; mtx[0][2] = 0.0;
    mtx[1][0] = 0; mtx[1][1] = scale->y; mtx[1][2] = 0.0;
}

void matrix23_multiply(matrix23 dst, const matrix23 a, const matrix23 b) {
    matrix23 tmp;

    // Multiply rotation/scale part
    tmp[0][0] = a[0][0]*b[0][0] + a[0][1]*b[1][0];
    tmp[0][1] = a[0][0]*b[0][1] + a[0][1]*b[1][1];
    tmp[1][0] = a[1][0]*b[0][0] + a[1][1]*b[1][0];
    tmp[1][1] = a[1][0]*b[0][1] + a[1][1]*b[1][1];

    // Multiply translation part
    tmp[0][2] = a[0][0]*b[0][2] + a[0][1]*b[1][2] + a[0][2];
    tmp[1][2] = a[1][0]*b[0][2] + a[1][1]*b[1][2] + a[1][2];

    // Copy back
    dst[0][0] = tmp[0][0]; dst[0][1] = tmp[0][1]; dst[0][2] = tmp[0][2];
    dst[1][0] = tmp[1][0]; dst[1][1] = tmp[1][1]; dst[1][2] = tmp[1][2];
}

// Inverse of 2x3 affine matrix
void matrix23_inverse(matrix23 dst, const matrix23 src) {
    // Inverse of 2x2 rotation/scale part
    float det = src[0][0]*src[1][1] - src[0][1]*src[1][0];
    if (det == 0.0f) {
        // Non-invertible, set identity as fallback
        matrix23_identity(dst);
        return;
    }
    float inv_det = 1.0f / det;

    dst[0][0] =  src[1][1] * inv_det;
    dst[0][1] = -src[0][1] * inv_det;
    dst[1][0] = -src[1][0] * inv_det;
    dst[1][1] =  src[0][0] * inv_det;

    // Translation = -(R^-1 * t)
    dst[0][2] = -(dst[0][0]*src[0][2] + dst[0][1]*src[1][2]);
    dst[1][2] = -(dst[1][0]*src[0][2] + dst[1][1]*src[1][2]);
}