#include "world.h"

std::vector<std::shared_ptr<Sphere>> world_objects;

void clear_objects()
{
    world_objects.clear();
}

void add_object(const std::shared_ptr<Sphere>& sphere)
{
    world_objects.push_back(sphere);
}

void check_hit(const Rays& pixel_rays, const Interval& interval, HitRecord4& hit_record)
{
    __m128 closest_so_far = interval.max;
    auto ray_interval = interval;

    HitRecord4 candidate{};

    for (const auto& object : world_objects)
    {
        hit_sphere(pixel_rays, ray_interval, *object, candidate);

        __m128 take = candidate.hit_mask;

        if (_mm_movemask_ps(take) == 0)
        {
            continue;
        }

        //closest_so_far = temp_rec.t;
        closest_so_far = _mm_blendv_ps(closest_so_far, candidate.t, take);
        ray_interval.max = closest_so_far;

        //rec = temp_rec;
        hit_record.hit_mask = _mm_or_ps(hit_record.hit_mask, take);
        hit_record.t = _mm_blendv_ps(hit_record.t, candidate.t, take);

        hit_record.point.x = _mm_blendv_ps(hit_record.point.x, candidate.point.x, take);
        hit_record.point.y = _mm_blendv_ps(hit_record.point.y, candidate.point.y, take);
        hit_record.point.z = _mm_blendv_ps(hit_record.point.z, candidate.point.z, take);

        hit_record.outward_normal.x = _mm_blendv_ps(hit_record.outward_normal.x, candidate.outward_normal.x, take);
        hit_record.outward_normal.y = _mm_blendv_ps(hit_record.outward_normal.y, candidate.outward_normal.y, take);
        hit_record.outward_normal.z = _mm_blendv_ps(hit_record.outward_normal.z, candidate.outward_normal.z, take);

        hit_record.albedo.r = _mm_blendv_ps(hit_record.albedo.r, candidate.albedo.r, take);
        hit_record.albedo.g = _mm_blendv_ps(hit_record.albedo.g, candidate.albedo.g, take);
        hit_record.albedo.b = _mm_blendv_ps(hit_record.albedo.b, candidate.albedo.b, take);

        hit_record.material_id = _mm_blendv_ps(hit_record.material_id, candidate.material_id, take);
        hit_record.fuzz = _mm_blendv_ps(hit_record.fuzz, candidate.fuzz, take);

        hit_record.refraction_index = _mm_blendv_ps(hit_record.refraction_index, candidate.refraction_index, take);
        hit_record.front_face_mask = _mm_blendv_ps(hit_record.front_face_mask, candidate.front_face_mask, take);

        hit_record.front_face_normal.x = _mm_blendv_ps(hit_record.front_face_normal.x, candidate.front_face_normal.x, take);
        hit_record.front_face_normal.y = _mm_blendv_ps(hit_record.front_face_normal.y, candidate.front_face_normal.y, take);
        hit_record.front_face_normal.z = _mm_blendv_ps(hit_record.front_face_normal.z, candidate.front_face_normal.z, take);
    }
}
