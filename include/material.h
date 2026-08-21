#ifndef PATHTRACING_MATERIAL_H
#define PATHTRACING_MATERIAL_H

#include <immintrin.h>
#include <glm/vec3.hpp>

#include "color.h"
#include "ray.h"

inline constexpr float MATERIAL_DIFFUSE = 0.0f;
inline constexpr float MATERIAL_METAL = 1.0f;
inline constexpr float MATERIAL_DIELECTRIC = 2.0f;

struct Material
{
    color4x4 albedo;
    __m128 material_id;
    __m128 fuzz;
    __m128 refraction_index;
};

Material make_diffuse(const glm::vec3& albedo);

Material make_metal(const glm::vec3& albedo, float fuzz);

Material make_dielectric(float refractive_index);

Rays diffuse_lambert_scatter(const HitRecord4& hit_record);

Rays metal_scatter(const Rays& incoming_ray, const HitRecord4& hit_record, const __m128& fuzz_factor);

Rays refraction_scatter(const Rays& incoming_ray, const HitRecord4& hit_record);

__m128 reflectance(const __m128& cosine, const __m128& refraction_index);

__m128 material_is(const __m128& material_id, float material_type);

#endif //PATHTRACING_MATERIAL_H
