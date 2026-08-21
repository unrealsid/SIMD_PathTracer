#ifndef PATHTRACING_RAY_H
#define PATHTRACING_RAY_H

#include <immintrin.h>

#include "intrinsics_vec3.h"
#include "color.h"
#include "consts.h"

struct Camera4;

struct Rays
{
    vec3x4 ray_origins;
    vec3x4 ray_directions;
};

//A struct to keep track what's hit
struct HitRecord4
{
    __m128 hit_mask;
    __m128 t;

    vec3x4 point;
    vec3x4 front_face_normal;
    vec3x4 outward_normal;

    //Material data
    color4x4 albedo;
    __m128 material_id;
    __m128 fuzz;

    __m128 refraction_index;
    __m128 front_face_mask;
};

//Compute the point of all the rays for these x, y and z coordinates
//Computes point3 at(double t) const { return orig + t*dir; }
vec3x4 ray_at(const Rays& rays, const __m128& t);

void set_face_normal(const Rays& pixel_rays, HitRecord4& hit_record);

color4x4 get_sky(const Rays& rays);

color4x4 ray_color(const Rays& rays, const Camera4& camera);

#endif //PATHTRACING_RAY_H
