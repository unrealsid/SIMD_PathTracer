#ifndef PATHTRACING_CAMERA_H
#define PATHTRACING_CAMERA_H

#include <immintrin.h>
#include <glm/glm.hpp>

#include "frame_view.h"
#include "intrinsics_vec3.h"
#include "ray.h"

//Camera state for the SIMD renderer
struct Camera4
{
    float aspect_ratio = 16.0f / 9.0f;
    int image_width = 400;

    int image_height = 0;
    int strided_image_width = 0;

    bool use_aa = true;

    // Count of random samples for each pixel
    int  samples_per_pixel = 10;
    __m128 pixel_sample_scale = {};

    // Maximum number of ray bounces into scene
    int max_depth = 10;

    //FOV in degrees
    float vfov = 45.0f;

    //camera relative up direction
    glm::vec3 lookfrom = glm::vec3(-2, 2, 1);
    glm::vec3 lookat = glm::vec3(0, 0, -1);
    glm::vec3 vup = glm::vec3(0, 1, 0);

    float defocus_angle = 0.0f;

    float focus_dist = 10.0f;

    __m128 camera_center_x = {};
    __m128 camera_center_y = {};
    __m128 camera_center_z = {};

    __m128 pixel00_loc_x = {};
    __m128 pixel00_loc_y = {};
    __m128 pixel00_loc_z = {};

    __m128 pixel_delta_u_x = {};
    __m128 pixel_delta_v_x = {};
    __m128 pixel_delta_u_y = {};
    __m128 pixel_delta_v_y = {};
    __m128 pixel_delta_u_z = {};
    __m128 pixel_delta_v_z = {};

    __m128 defocus_disk_u_x = {};
    __m128 defocus_disk_u_y = {};
    __m128 defocus_disk_u_z = {};

    __m128 defocus_disk_v_x = {};
    __m128 defocus_disk_v_y = {};
    __m128 defocus_disk_v_z = {};
};

void initialize(Camera4& camera);

double render(const Camera4& camera, bool print_image, FrameView* out);

Rays get_ray(const Camera4& camera, __m128 current_pixel_x, __m128 current_pixel_y);

vec3x4 sample_square();

#endif //PATHTRACING_CAMERA_H
