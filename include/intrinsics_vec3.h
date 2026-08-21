#ifndef PATHTRACING_INTRINSICS_VEC3_H
#define PATHTRACING_INTRINSICS_VEC3_H

#include <immintrin.h>

//Stores 4 components for each channel
struct vec3x4
{
    __m128 x, y, z;
};

__m128 length(const vec3x4& v);

vec3x4 subtract(const vec3x4& lhs, const vec3x4& rhs);

vec3x4 add(const vec3x4& lhs, const vec3x4& rhs);

vec3x4 multiply(const vec3x4& lhs, const vec3x4& rhs);

vec3x4 normalize(const vec3x4& v);

__m128 length_squared(const vec3x4& v);

__m128 dot(const vec3x4& lhs, const vec3x4& rhs);

vec3x4 scale(const vec3x4& v, const __m128& s);

//Mirrors v about n. Computes v - 2*dot(v,n)*n
vec3x4 reflect(const vec3x4& v, const vec3x4& n);

vec3x4 refract(const vec3x4& uv, const vec3x4& n, const vec3x4& etai_over_etat);

__m128 negate_and_calculate_cos_theta(const vec3x4& uv, const vec3x4& n);

__m128 near_zero(const vec3x4& v);

#endif //PATHTRACING_INTRINSICS_VEC3_H
