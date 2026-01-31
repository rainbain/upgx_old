/**
 * @file matrix4.h
 * @brief 3x4 Matrices
 *
 * Your standard column major 3x4 matrix.
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license MIT (see LICENSE file)
 */

#include "vec2.h"

#include <string.h>

typedef float matrix23[2][3];

#define MATRIX23_COPY(dst, src) memcpy(dst, src, sizeof(matrix23));

extern void matrix23_identity(matrix23 mtx);

extern void matrix23_rotate(matrix23 mtx, float angle);

extern void matrix23_translation(matrix23 mtx, const vec2* pos);

extern void matrix23_scale(matrix23 mtx, const vec2* pos);

extern void matrix23_multiply(matrix23 dst, const matrix23 a, const matrix23 b);
extern void matrix23_inverse(matrix23 dst, const matrix23 src);
