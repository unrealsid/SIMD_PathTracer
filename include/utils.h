//
// Created by Sid on 30/07/2026.
//

#ifndef PATHTRACING_UTILS_H
#define PATHTRACING_UTILS_H

#include <immintrin.h>

#include "color.h"
#include "intrinsics_vec3.h"

__m128 random_float();
__m128 random_float_range(float min, float max);
color4x4 linear_to_gamma(const color4x4& color);
vec3x4 random_unit_vector();
vec3x4 random_in_unit_disk();
vec3x4 random_on_hemisphere(const vec3x4& surface_normal);


#endif //PATHTRACING_UTILS_H
