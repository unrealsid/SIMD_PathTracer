#include "intrinsics_vec3.h"
#include "consts.h"

vec3x4 scale(const vec3x4& v, const __m128& s)
{
    return {.x = _mm_mul_ps(v.x, s), .y = _mm_mul_ps(v.y, s), .z = _mm_mul_ps(v.z, s)};
}

vec3x4 reflect(const vec3x4& v, const vec3x4& n)
{
    //v - 2*dot(v,n)*n, with fnmadd folding the subtract into the multiply
    __m128 d = _mm_mul_ps(CONST_2_0, dot(v, n));

    return
    {
        .x = _mm_fnmadd_ps(d, n.x, v.x),
        .y = _mm_fnmadd_ps(d, n.y, v.y),
        .z = _mm_fnmadd_ps(d, n.z, v.z)
    };
}

__m128 negate_and_calculate_cos_theta(const vec3x4& uv, const vec3x4& n)
{
    auto negated_uv = multiply(uv, {.x = CONST_NEG_1_0, .y = CONST_NEG_1_0, .z = CONST_NEG_1_0});
    auto cos_theta = dot(negated_uv, n);

    cos_theta = _mm_blendv_ps(CONST_1_0, cos_theta, _mm_cmplt_ps(cos_theta, CONST_1_0));
    return cos_theta;
}

vec3x4 refract(const vec3x4& uv, const vec3x4& n, const vec3x4& etai_over_etat)
{
    //auto cos_theta = std::fmin(dot(-uv, n), 1.0);
    __m128 cos_theta = negate_and_calculate_cos_theta(uv, n);

    //vec3 r_out_perp =  etai_over_etat * (uv + cos_theta*n);
    auto r_out_perpendicular = multiply(etai_over_etat, add(uv, multiply(n, {.x = cos_theta, .y = cos_theta, .z = cos_theta})));

    //std::fabs(1.0 - r_out_perp.length_squared())
    const __m128 abs_mask = _mm_castsi128_ps(_mm_set1_epi32(0x7FFFFFFF));
    __m128 k = _mm_and_ps(_mm_sub_ps(CONST_1_0, length_squared(r_out_perpendicular)), abs_mask);

    vec3x4 r_out_parallel = scale(n, _mm_mul_ps(CONST_NEG_1_0, _mm_sqrt_ps(k)));

    return add(r_out_perpendicular, r_out_parallel);
}

__m128 near_zero(const vec3x4& v)
{
    const __m128 epsilon = _mm_set1_ps(1e-8f);

    const __m128 abs_mask = _mm_castsi128_ps(_mm_set1_epi32(0x7FFFFFFF));

    const __m128 x = _mm_cmplt_ps(_mm_and_ps(v.x, abs_mask), epsilon);
    const __m128 y = _mm_cmplt_ps(_mm_and_ps(v.y, abs_mask), epsilon);
    const __m128 z = _mm_cmplt_ps(_mm_and_ps(v.z, abs_mask), epsilon);

    return _mm_and_ps(x, _mm_and_ps(y, z));
}

__m128 length(const vec3x4& v)
{
    auto sq_x = _mm_mul_ps(v.x, v.x);
    auto sq_y = _mm_mul_ps(v.y, v.y);
    auto sq_z = _mm_mul_ps(v.z, v.z);

    auto sum = _mm_add_ps(sq_x, _mm_add_ps(sq_y, sq_z));
    auto sqrt_sum = _mm_sqrt_ps(sum);

    return sqrt_sum;
}

vec3x4 subtract(const vec3x4& lhs, const vec3x4& rhs)
{
    auto sub_x = _mm_sub_ps(lhs.x, rhs.x);
    auto sub_y = _mm_sub_ps(lhs.y, rhs.y);
    auto sub_z = _mm_sub_ps(lhs.z, rhs.z);

    return { .x = sub_x, .y = sub_y, .z = sub_z };
}

vec3x4 add(const vec3x4& lhs, const vec3x4& rhs)
{
    auto add_x = _mm_add_ps(lhs.x, rhs.x);
    auto add_y = _mm_add_ps(lhs.y, rhs.y);
    auto add_z = _mm_add_ps(lhs.z, rhs.z);

    return {.x = add_x, .y = add_y, .z = add_z};
}

vec3x4 multiply(const vec3x4& lhs, const vec3x4& rhs)
{
    auto mul_x = _mm_mul_ps(lhs.x, rhs.x);
    auto mul_y = _mm_mul_ps(lhs.y, rhs.y);
    auto mul_z = _mm_mul_ps(lhs.z, rhs.z);

    return { .x = mul_x, .y = mul_y, .z = mul_z };
}

vec3x4 normalize(const vec3x4& v)
{
    auto inv_l = _mm_div_ps(CONST_1_0, length(v));

    auto x = _mm_mul_ps(v.x, inv_l);
    auto y = _mm_mul_ps(v.y, inv_l);
    auto z = _mm_mul_ps(v.z, inv_l);

    return { .x = x, .y = y, .z = z };
}

__m128 length_squared(const vec3x4& v)
{
    auto sq_x = _mm_mul_ps(v.x, v.x);
    auto sq_y = _mm_mul_ps(v.y, v.y);
    auto sq_z = _mm_mul_ps(v.z, v.z);

    auto sum = _mm_add_ps(sq_x, _mm_add_ps(sq_y, sq_z));

    return sum;
}

__m128 dot(const vec3x4& lhs, const vec3x4& rhs)
{
    auto dot_x = _mm_mul_ps(lhs.x, rhs.x);
    auto dot_y = _mm_mul_ps(lhs.y, rhs.y);
    auto dot_z = _mm_mul_ps(lhs.z, rhs.z);

    auto sum = _mm_add_ps(dot_x, _mm_add_ps(dot_y, dot_z));

    return sum;
}
