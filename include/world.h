#ifndef PATHTRACING_WORLD_H
#define PATHTRACING_WORLD_H

#include <memory>
#include <vector>

#include "interval.h"
#include "intrinsics_vec3.h"
#include "ray.h"
#include "sphere.h"

extern std::vector<std::shared_ptr<Sphere>> world_objects;

void clear_objects();

void add_object(const std::shared_ptr<Sphere>& sphere);

void check_hit( const Rays& pixel_rays, const Interval& interval, HitRecord4& hit_record);

#endif //PATHTRACING_WORLD_H
