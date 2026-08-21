#ifndef PATHTRACING_SPHERE_H
#define PATHTRACING_SPHERE_H

#include <immintrin.h>
#include "intrinsics_vec3.h"
#include "consts.h"
#include "interval.h"
#include "ray.h"
#include "material.h"
#include "glm/vec3.hpp"

//A struct to track a single hittable sphere
//Since the core uses a 4x3 coordinate setup, it's necessary to repeat the center and radius and store them as __m128
struct Sphere
{
    Sphere() = default;
    ~Sphere() = default;

    Sphere(const glm::vec3& center, const float radius, const Material& material) :
        center{_mm_set1_ps(center.x), _mm_set1_ps(center.y), _mm_set1_ps(center.z)},
        radius{_mm_set1_ps(radius)},
        inv_radius{_mm_set1_ps(1.0f / radius)},
        material{material} {}

    vec3x4 center = {};
    __m128 radius = {};

    __m128 inv_radius = {};

    Material material = {};
};

__m128 hit_sphere(const Rays& pixel_rays, const Interval& interval, const Sphere& hittable_sphere, HitRecord4& hit_record);

#endif //PATHTRACING_SPHERE_H
