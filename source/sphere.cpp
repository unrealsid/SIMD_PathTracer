#include "sphere.h"

__m128 hit_sphere(const Rays& pixel_rays, const Interval& interval, const Sphere& hittable_sphere, HitRecord4& hit_record)
{
    //vec3 oc = center - r.origin();
    vec3x4 oc =
    {
        .x = _mm_sub_ps(hittable_sphere.center.x, pixel_rays.ray_origins.x),
        .y = _mm_sub_ps(hittable_sphere.center.y, pixel_rays.ray_origins.y),
        .z = _mm_sub_ps(hittable_sphere.center.z, pixel_rays.ray_origins.z)
    };

    //auto a = r.direction().length_squared();
    auto a = length_squared(pixel_rays.ray_directions);

    //auto h = dot(r.direction(), oc);
    auto h = dot(pixel_rays.ray_directions, oc);

    //auto c = oc.length_squared() - radius*radius;
    auto c = _mm_sub_ps(length_squared(oc), _mm_mul_ps(hittable_sphere.radius, hittable_sphere.radius));

    //auto discriminant = h*h - a*c;
    auto discriminant = _mm_sub_ps(_mm_mul_ps(h, h), _mm_mul_ps(a, c));

    __m128 disc_valid = _mm_cmpgt_ps(discriminant, _mm_setzero_ps());

    if (_mm_movemask_ps(disc_valid) == 0)
    {
        hit_record.hit_mask = _mm_setzero_ps();

        return _mm_setzero_ps();
    }

    auto sqrt_discriminant = _mm_sqrt_ps(discriminant);

    __m128 inv_a = _mm_div_ps(CONST_1_0, a);
    /*
    *   auto root = (h - sqrtd) / a;
        if (root <= ray_tmin || ray_tmax <= root) {
            root = (h + sqrtd) / a;
            if (root <= ray_tmin || ray_tmax <= root)
                return false;}
     */
    auto root_near = _mm_mul_ps(_mm_sub_ps(h, sqrt_discriminant), inv_a);
    auto root_far = _mm_mul_ps(_mm_add_ps(h, sqrt_discriminant), inv_a);

    __m128 near_valid = surrounds(interval, root_near);
    __m128 far_valid = surrounds(interval, root_far);

    //Prefer the near root, fall back to the far one
    __m128 t = _mm_blendv_ps(root_far, root_near, near_valid);

    __m128 hit_mask = _mm_and_ps(disc_valid, _mm_or_ps(near_valid, far_valid));

    //return (h - std::sqrt(discriminant)) / a;
    hit_record.hit_mask = hit_mask;
    hit_record.t = t;
    hit_record.point = ray_at(pixel_rays, t);

    vec3x4 to_surface = subtract(hit_record.point, hittable_sphere.center);
    hit_record.outward_normal =
    {
        .x = _mm_mul_ps(to_surface.x, hittable_sphere.inv_radius),
        .y = _mm_mul_ps(to_surface.y, hittable_sphere.inv_radius),
        .z = _mm_mul_ps(to_surface.z, hittable_sphere.inv_radius)
    };

    //Every lane that hit this sphere shares its material, so this is a straight
    //copy. check_hit is what turns it into per lane data.
    hit_record.albedo = hittable_sphere.material.albedo;
    hit_record.material_id = hittable_sphere.material.material_id;
    hit_record.fuzz = hittable_sphere.material.fuzz;
    hit_record.refraction_index = hittable_sphere.material.refraction_index;

    set_face_normal(pixel_rays, hit_record);

    return t;
}
