#include "material.h"
#include "utils.h"

Material make_diffuse(const glm::vec3& albedo)
{
    return Material
    {
        .albedo = {.r = _mm_set1_ps(albedo.x), .g = _mm_set1_ps(albedo.y), .b = _mm_set1_ps(albedo.z)},
        .material_id = _mm_set1_ps(MATERIAL_DIFFUSE),
        .fuzz = _mm_setzero_ps()
    };
}

Material make_metal(const glm::vec3& albedo, const float fuzz)
{
    const float clamped_fuzz = (fuzz < 1.0f) ? fuzz : 1.0f;

    return Material
    {
        .albedo = {.r = _mm_set1_ps(albedo.x), .g = _mm_set1_ps(albedo.y), .b = _mm_set1_ps(albedo.z)},
        .material_id = _mm_set1_ps(MATERIAL_METAL),
        .fuzz = _mm_set1_ps(clamped_fuzz)
    };
}

Material make_dielectric(float refractive_index)
{
    return Material
    {
        .albedo = {.r = _mm_set1_ps(1.0f), .g = _mm_set1_ps(1.0f), .b = _mm_set1_ps(1.0f)},
        .material_id = _mm_set1_ps(MATERIAL_DIELECTRIC),
        .refraction_index = _mm_set1_ps(refractive_index)
    };
}

Rays diffuse_lambert_scatter(const HitRecord4& hit_record)
{
    auto scatter_direction = add(hit_record.outward_normal ,random_unit_vector());

    auto scatter_direction_mask = near_zero(scatter_direction);
    scatter_direction.x = _mm_blendv_ps(scatter_direction.x, hit_record.outward_normal.x, scatter_direction_mask);
    scatter_direction.y = _mm_blendv_ps(scatter_direction.y, hit_record.outward_normal.y, scatter_direction_mask);
    scatter_direction.z = _mm_blendv_ps(scatter_direction.z, hit_record.outward_normal.z, scatter_direction_mask);

    Rays scattered_rays=
    {
        .ray_origins = hit_record.point,
        .ray_directions = scatter_direction
    };

    return scattered_rays;
}

Rays metal_scatter(const Rays& incoming_ray, const HitRecord4& hit_record, const __m128& fuzz_factor)
{
    auto reflected_direction = reflect(incoming_ray.ray_directions, hit_record.outward_normal);

    reflected_direction = add(normalize(reflected_direction), scale(random_unit_vector(), fuzz_factor));

    Rays scattered_rays =
    {
        .ray_origins = hit_record.point,
        .ray_directions = reflected_direction
    };

    return scattered_rays;
}

__m128 reflectance(const __m128& cosine, const __m128& refraction_index)
{
    //auto r0 = (1 - refraction_index) / (1 + refraction_index);
    //r0 = r0*r0;
    __m128 r0 = _mm_div_ps(_mm_sub_ps(CONST_1_0, refraction_index), _mm_add_ps(CONST_1_0, refraction_index));
    r0 = _mm_mul_ps(r0, r0);

    //return r0 + (1-r0)*std::pow((1 - cosine),5);
    __m128 m = _mm_sub_ps(CONST_1_0, cosine);
    __m128 m2 = _mm_mul_ps(m, m);
    __m128 m5 = _mm_mul_ps(_mm_mul_ps(m2, m2), m);

    return _mm_fmadd_ps(_mm_sub_ps(CONST_1_0, r0), m5, r0);
}

Rays refraction_scatter(const Rays& incoming_ray, const HitRecord4& hit_record)
{
    auto attenuation = CONST_1_0;

    //double ri = rec.front_face ? (1.0/refraction_index) : refraction_index;
    __m128 r_i = _mm_blendv_ps(hit_record.refraction_index, _mm_div_ps(CONST_1_0, hit_record.refraction_index), hit_record.front_face_mask);
    vec3x4 r_i_3x4 = {.x = r_i, .y = r_i, .z = r_i};

    vec3x4 unit_direction = normalize(incoming_ray.ray_directions);

    /*double cos_theta = std::fmin(dot(-unit_direction, rec.normal), 1.0);
    double sin_theta = std::sqrt(1.0 - cos_theta*cos_theta);

    bool cannot_refract = ri * sin_theta > 1.0;
    vec3 direction;

    if (cannot_refract)
    direction = reflect(unit_direction, rec.normal);
    else
    direction = refract(unit_direction, rec.normal, ri); */

    auto cos_theta = negate_and_calculate_cos_theta(unit_direction, hit_record.front_face_normal);
    auto sin_theta = _mm_sqrt_ps(_mm_sub_ps(CONST_1_0, _mm_mul_ps(cos_theta, cos_theta)));

    auto cannot_refract = _mm_cmpgt_ps(_mm_mul_ps(r_i, sin_theta), CONST_1_0);

    //if (cannot_refract || reflectance(cos_theta, ri) > random_double())
    auto schlick = _mm_cmpgt_ps(reflectance(cos_theta, r_i), random_float());
    auto should_reflect = _mm_or_ps(cannot_refract, schlick);

    vec3x4 reflected = reflect(unit_direction, hit_record.front_face_normal);
    vec3x4 refracted = refract(unit_direction, hit_record.front_face_normal, r_i_3x4);

    vec3x4 direction =
    {
        .x = _mm_blendv_ps(refracted.x, reflected.x, should_reflect),
        .y = _mm_blendv_ps(refracted.y, reflected.y, should_reflect),
        .z = _mm_blendv_ps(refracted.z, reflected.z, should_reflect)
    };

    return { .ray_origins = hit_record.point, .ray_directions = direction };
}

__m128 material_is(const __m128& material_id, const float material_type)
{
    return _mm_cmpeq_ps(material_id, _mm_set1_ps(material_type));
}
