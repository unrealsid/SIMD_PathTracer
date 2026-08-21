#include "utils.h"

#include "consts.h"
#include "intrinsics_vec3.h"

//Four independent xorshift32 streams, one per lane. Any non-zero seed works;
//these are arbitrary well separated odd constants.
static __m128i rng_state = _mm_setr_epi32(0x9E3779B9, 0x85EBCA6B, 0xC2B2AE35, 0x27D4EB2F);

__m128 random_float()
{
    //Marsaglia xorshift32 with the (13, 17, 5) triple, run four lanes wide
    __m128i x = rng_state;
    x = _mm_xor_si128(x, _mm_slli_epi32(x, 13));
    x = _mm_xor_si128(x, _mm_srli_epi32(x, 17));
    x = _mm_xor_si128(x, _mm_slli_epi32(x, 5));
    rng_state = x;

    //Keep the top 24 bits and scale by 2^-24 to land in [0,1). The shift leaves
    //a value that always fits in a positive int32, so the convert is exact.
    __m128i mantissa = _mm_srli_epi32(x, 8);

    return _mm_mul_ps(_mm_cvtepi32_ps(mantissa), _mm_set1_ps(1.0f / 16777216.0f));
}

__m128 random_float_range(float min, float max)
{
    //min + (max-min)*random_float()
    return _mm_fmadd_ps(random_float(), _mm_set1_ps(max - min), _mm_set1_ps(min));
}

color4x4 linear_to_gamma(const color4x4& color)
{
    color4x4 gamma_corrected =
    {
        .r = _mm_sqrt_ps(color.r),
        .g = _mm_sqrt_ps(color.g),
        .b = _mm_sqrt_ps(color.b),
    };

    return gamma_corrected;
}

vec3x4 random_unit_vector()
{
    //Using Archimedes Hat Theorem to generate a random vector on a sphere
    __m128 z = random_float_range(-1.0f, 1.0f);
    __m128 phi = random_float_range(0.0f, 2.0 * 3.1415926535);

    //r = sqrt(1 - z²)
    __m128 r = _mm_sqrt_ps(_mm_sub_ps(CONST_1_0, _mm_mul_ps(z, z)));

    vec3x4 random_unit_normals =
    {
        .x = _mm_mul_ps(r, _mm_cos_ps(phi)),
        .y = _mm_mul_ps(r, _mm_sin_ps(phi)),
        .z = z
    };

    return random_unit_normals;
}

vec3x4 random_in_unit_disk()
{
    __m128 r = _mm_sqrt_ps(random_float());
    __m128 phi = random_float_range(0.0f, 2.0 * 3.1415926535);

    vec3x4 disk_point =
    {
        .x = _mm_mul_ps(r, _mm_cos_ps(phi)),
        .y = _mm_mul_ps(r, _mm_sin_ps(phi)),
        .z = _mm_setzero_ps()
    };

    return disk_point;
}

vec3x4 random_on_hemisphere(const vec3x4& surface_normal)
{
    vec3x4 random_unit_on_sphere = random_unit_vector();

    __m128 dot_product = dot(random_unit_on_sphere, surface_normal);
    __m128 dot_gt_zero = _mm_cmpgt_ps(dot_product, _mm_setzero_ps());

    vec3x4 scattered_ray_normal =
    {
        .x = _mm_blendv_ps(_mm_mul_ps(random_unit_on_sphere.x, CONST_NEG_1_0), random_unit_on_sphere.x, dot_gt_zero),
        .y = _mm_blendv_ps(_mm_mul_ps(random_unit_on_sphere.y, CONST_NEG_1_0), random_unit_on_sphere.y, dot_gt_zero),
        .z = _mm_blendv_ps(_mm_mul_ps(random_unit_on_sphere.z, CONST_NEG_1_0), random_unit_on_sphere.z, dot_gt_zero)
    }; 

    return scattered_ray_normal;
}
