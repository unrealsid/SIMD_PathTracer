#include "ray.h"
#include "sphere.h"
#include <cmath>
#include "camera.h"
#include "utils.h"
#include "world.h"

vec3x4 ray_at(const Rays& rays, const __m128& t)
{
    const auto at_x = _mm_fmadd_ps(rays.ray_directions.x, t, rays.ray_origins.x);
    const auto at_y = _mm_fmadd_ps(rays.ray_directions.y, t, rays.ray_origins.y);
    const auto at_z = _mm_fmadd_ps(rays.ray_directions.z, t, rays.ray_origins.z);

    return vec3x4 {.x = at_x, .y = at_y, .z = at_z};
}

void set_face_normal(const Rays& pixel_rays, HitRecord4& hit_record)
{
    //front_face = dot(r.direction(), outward_normal) < 0;
    auto front_face = dot(pixel_rays.ray_directions, hit_record.outward_normal);
    hit_record.front_face_mask = _mm_cmplt_ps(front_face, _mm_setzero_ps());

    hit_record.front_face_normal.x = _mm_blendv_ps(_mm_mul_ps(CONST_NEG_1_0, hit_record.outward_normal.x), hit_record.outward_normal.x, hit_record.front_face_mask);
    hit_record.front_face_normal.y = _mm_blendv_ps(_mm_mul_ps(CONST_NEG_1_0, hit_record.outward_normal.y), hit_record.outward_normal.y, hit_record.front_face_mask);
    hit_record.front_face_normal.z = _mm_blendv_ps(_mm_mul_ps(CONST_NEG_1_0, hit_record.outward_normal.z), hit_record.outward_normal.z, hit_record.front_face_mask);
}

color4x4 get_sky(const Rays& rays)
{
    //Background color
    //vec3 unit_direction = unit_vector(r.direction());
    vec3x4 unit_direction = normalize(rays.ray_directions);

    //auto a = 0.5*(unit_direction.y() + 1.0);
    auto a = _mm_mul_ps(CONST_0_5, _mm_add_ps(unit_direction.y, CONST_1_0));

    // Lerp = (1.0-a)*color(1.0, 1.0, 1.0) + a*color(0.5, 0.7, 1.0);
    color4x4 background_color =
    {
        .r = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(CONST_1_0, a), CONST_1_0), _mm_mul_ps(a, CONST_0_5)),
        .g = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(CONST_1_0, a), CONST_1_0), _mm_mul_ps(a, _mm_set1_ps(0.7))),
        .b= _mm_add_ps(_mm_mul_ps(_mm_sub_ps(CONST_1_0, a), CONST_1_0), _mm_mul_ps(a, CONST_1_0)),
    };

    return background_color;
}

color4x4 ray_color(const Rays& rays, const Camera4& camera)
{
    int current_depth = 0;
    int hit_bits = 0xF;

    color4x4 throughput = {.r = CONST_1_0, .g = CONST_1_0, .b = CONST_1_0};
    color4x4 accumulator = {.r = CONST_0_0, .g = CONST_0_0, .b = CONST_0_0};

    __m128 active_lane = _mm_castsi128_ps(_mm_set1_epi32(-1));

    auto scattered_rays = rays;

    while (hit_bits != 0 && current_depth < camera.max_depth)
    {
        //Check what this ray has hit
        HitRecord4 active_record{};
        check_hit(scattered_rays, Interval(0.001, INFINITY), active_record);

        hit_bits = _mm_movemask_ps(active_record.hit_mask);

        auto escaped = _mm_andnot_ps(active_record.hit_mask, active_lane);

        //The lane escapes along whatever ray it is carrying now, not the camera
        //ray it started with
        color4x4 sky = get_sky(scattered_rays);

        //If something is hit, store previous value to scatter
        //Else merge with the sky. The lane is done for this run or not active
        accumulator.r = _mm_blendv_ps(accumulator.r, _mm_add_ps(accumulator.r, _mm_mul_ps(throughput.r, sky.r)), escaped);
        accumulator.g = _mm_blendv_ps(accumulator.g, _mm_add_ps(accumulator.g, _mm_mul_ps(throughput.g, sky.g)), escaped);
        accumulator.b = _mm_blendv_ps(accumulator.b, _mm_add_ps(accumulator.b, _mm_mul_ps(throughput.b, sky.b)), escaped);

        active_lane = _mm_and_ps(active_lane, active_record.hit_mask);

        if (_mm_movemask_ps(active_lane) == 0)
        {
            break;
        }

        throughput.r = _mm_mul_ps(throughput.r, active_record.albedo.r);
        throughput.g = _mm_mul_ps(throughput.g, active_record.albedo.g);
        throughput.b = _mm_mul_ps(throughput.b, active_record.albedo.b);

        const Rays incoming = scattered_rays;
        scattered_rays.ray_origins = active_record.point;

        __m128 absorbed = _mm_setzero_ps();

        auto metal_material_mask = material_is(active_record.material_id, MATERIAL_METAL);
        if (_mm_movemask_ps(metal_material_mask) != 0)
        {
            //Metal
            Rays metal_rays = metal_scatter(incoming, active_record, active_record.fuzz);

            scattered_rays.ray_directions.x = _mm_blendv_ps(scattered_rays.ray_directions.x, metal_rays.ray_directions.x, metal_material_mask);
            scattered_rays.ray_directions.y = _mm_blendv_ps(scattered_rays.ray_directions.y, metal_rays.ray_directions.y, metal_material_mask);
            scattered_rays.ray_directions.z = _mm_blendv_ps(scattered_rays.ray_directions.z, metal_rays.ray_directions.z, metal_material_mask);

            __m128 below_surface = _mm_cmple_ps(dot(scattered_rays.ray_directions, active_record.outward_normal), _mm_setzero_ps());
            absorbed = _mm_and_ps(metal_material_mask, below_surface);
        }

        auto dielectric_material_mask = material_is(active_record.material_id, MATERIAL_DIELECTRIC);
        if (_mm_movemask_ps(dielectric_material_mask) != 0)
        {
            Rays dielectric_rays = refraction_scatter(incoming, active_record);

            scattered_rays.ray_directions.x = _mm_blendv_ps(scattered_rays.ray_directions.x, dielectric_rays.ray_directions.x, dielectric_material_mask);
            scattered_rays.ray_directions.y = _mm_blendv_ps(scattered_rays.ray_directions.y, dielectric_rays.ray_directions.y, dielectric_material_mask);
            scattered_rays.ray_directions.z = _mm_blendv_ps(scattered_rays.ray_directions.z, dielectric_rays.ray_directions.z, dielectric_material_mask);
        }

        auto diffuse_material_mask = material_is(active_record.material_id, MATERIAL_DIFFUSE);
        if (_mm_movemask_ps(diffuse_material_mask) != 0)
        {
            //Diffuse
            Rays diffuse_rays = diffuse_lambert_scatter(active_record);

            scattered_rays.ray_directions.x = _mm_blendv_ps(scattered_rays.ray_directions.x, diffuse_rays.ray_directions.x, diffuse_material_mask);
            scattered_rays.ray_directions.y = _mm_blendv_ps(scattered_rays.ray_directions.y, diffuse_rays.ray_directions.y, diffuse_material_mask);
            scattered_rays.ray_directions.z = _mm_blendv_ps(scattered_rays.ray_directions.z, diffuse_rays.ray_directions.z, diffuse_material_mask);
        }

        //Absorbed lanes never reach the sky, so they never deposit and stay black
        active_lane = _mm_andnot_ps(absorbed, active_lane);

        current_depth++;
    }

    return accumulator;
}
