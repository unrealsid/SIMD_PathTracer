#include "camera.h"

#include <chrono>
#include <cmath>

#include "color.h"
#include "ray.h"
#include "utils.h"

void initialize(Camera4& camera)
{
    // Calculate the image height, and ensure that it's at least 1.
    camera.image_height = static_cast<int>(camera.image_width / camera.aspect_ratio);
    camera.image_height = (camera.image_height < 1) ? 1 : camera.image_height;

    //Align the buffer to multiples of 64
    camera.strided_image_width = (camera.image_width + ALIGNMENT - 1) & ~(ALIGNMENT - 1);

    // Camera
    auto camera_center = camera.lookfrom;

    auto theta = glm::radians(camera.vfov);
    auto h = std::tan(theta / 2.0f);
    auto viewport_height = 2.0f * h * camera.focus_dist;
    auto viewport_width = viewport_height * (static_cast<float>(camera.image_width) / camera.image_height);

    //Orthonormal basis for the camera frame. w points back along the
    //view direction, u to the right, v up.
    auto w = glm::normalize(camera.lookfrom - camera.lookat);
    auto u = glm::normalize(glm::cross(camera.vup, w));
    auto v = glm::cross(w, u);

    // Calculate the vectors across the horizontal and down the vertical viewport edges.
    auto viewport_u = viewport_width * u;
    auto viewport_v = viewport_height * -v;

    // Calculate the horizontal and vertical delta vectors from pixel to pixel.
    auto pixel_delta_u = viewport_u / static_cast<float>(camera.image_width);
    auto pixel_delta_v = viewport_v / static_cast<float>(camera.image_height);

    // Calculate the location of the upper left pixel.
    auto viewport_upper_left = camera_center - (camera.focus_dist * w) - viewport_u / 2.0f - viewport_v / 2.0f;
    auto pixel00_loc = viewport_upper_left + 0.5f * (pixel_delta_u + pixel_delta_v);

    auto defocus_radius = camera.focus_dist * std::tan(glm::radians(camera.defocus_angle / 2.0f));
    auto defocus_disk_u = u * defocus_radius;
    auto defocus_disk_v = v * defocus_radius;

    camera.camera_center_x = _mm_set_ps1(camera_center.x);
    camera.camera_center_y = _mm_set_ps1(camera_center.y);
    camera.camera_center_z = _mm_set_ps1(camera_center.z);

    camera.pixel00_loc_x = _mm_set1_ps(pixel00_loc.x);
    camera.pixel00_loc_y = _mm_set1_ps(pixel00_loc.y);
    camera.pixel00_loc_z = _mm_set1_ps(pixel00_loc.z);

    camera.pixel_delta_u_x = _mm_set1_ps(pixel_delta_u.x);
    camera.pixel_delta_v_x = _mm_set1_ps(pixel_delta_v.x);
    camera.pixel_delta_u_y = _mm_set1_ps(pixel_delta_u.y);
    camera.pixel_delta_v_y = _mm_set1_ps(pixel_delta_v.y);
    camera.pixel_delta_u_z = _mm_set1_ps(pixel_delta_u.z);
    camera.pixel_delta_v_z = _mm_set1_ps(pixel_delta_v.z);

    camera.defocus_disk_u_x = _mm_set1_ps(defocus_disk_u.x);
    camera.defocus_disk_u_y = _mm_set1_ps(defocus_disk_u.y);
    camera.defocus_disk_u_z = _mm_set1_ps(defocus_disk_u.z);

    camera.defocus_disk_v_x = _mm_set1_ps(defocus_disk_v.x);
    camera.defocus_disk_v_y = _mm_set1_ps(defocus_disk_v.y);
    camera.defocus_disk_v_z = _mm_set1_ps(defocus_disk_v.z);

    camera.pixel_sample_scale = _mm_set1_ps(1.0f / camera.samples_per_pixel);
}

double render(const Camera4& camera, bool print_image, FrameView* out)
{
    int num_pixels = camera.strided_image_width * camera.image_height;

    framebuffer f;
    init_framebuffers(f, num_pixels);
    clear_framebuffer(f.pixel_r, f.pixel_g, f.pixel_b, camera.strided_image_width, camera.image_height);

    //Move along the X axis in strides of 4, so pixel coordinates will be x + current_pixel_vector_x
    __m128 current_pixel_x = _mm_setr_ps(0.0f, 1.0f, 2.0f, 3.0f);
    __m128 current_pixel_x_reset = current_pixel_x;
    __m128 x_stride = _mm_set1_ps(4.0f);

    __m128 current_pixel_y = _mm_setzero_ps();
    __m128 y_stride = _mm_set1_ps(1.0f);

    auto start_time = std::chrono::high_resolution_clock::now();

    //Render
    for (int row_index = 0; row_index < camera.image_height; row_index++)
    {
        for (int col_index = 0; col_index < camera.strided_image_width; col_index += 4)
        {
            if (camera.use_aa)
            {
                // for (int sample = 0; sample < samples_per_pixel; sample++)
                // {
                //     ray r = get_ray(i, j);
                //     pixel_color += ray_color(r, world);
                // }
                color4x4 color = {};
                for (int sample = 0; sample < camera.samples_per_pixel; sample++)
                {
                    Rays pixel_rays = get_ray(camera, current_pixel_x, current_pixel_y);

                    auto temp_color = ray_color(pixel_rays, camera);

                    color.r = _mm_add_ps(color.r, temp_color.r);
                    color.g = _mm_add_ps(color.g, temp_color.g);
                    color.b = _mm_add_ps(color.b, temp_color.b);
                }

                current_pixel_x = _mm_add_ps(current_pixel_x, x_stride);

                //Write color to memory
                int pixel = row_index * camera.strided_image_width + col_index;

                color.r = _mm_mul_ps(color.r, camera.pixel_sample_scale);
                color.g = _mm_mul_ps(color.g, camera.pixel_sample_scale);
                color.b = _mm_mul_ps(color.b, camera.pixel_sample_scale);

                color = linear_to_gamma(color);

                write_color_to_memory(f, pixel, color.r, color.g, color.b);
            }
            else
            {
                //auto pixel_center = pixel00_loc + (i * pixel_delta_u) + (j * pixel_delta_v);
                //------For x component------------
                auto pixel_center_x = _mm_add_ps(camera.pixel00_loc_x, _mm_mul_ps(current_pixel_x, camera.pixel_delta_u_x));
                pixel_center_x = _mm_add_ps(pixel_center_x, _mm_mul_ps(current_pixel_y, camera.pixel_delta_v_x));

                //------For y component------------
                auto pixel_center_y = _mm_add_ps(camera.pixel00_loc_y, _mm_mul_ps(current_pixel_x, camera.pixel_delta_u_y));
                pixel_center_y  = _mm_add_ps(pixel_center_y, _mm_mul_ps(current_pixel_y, camera.pixel_delta_v_y));

                //------For z component------------
                auto pixel_center_z = _mm_add_ps(camera.pixel00_loc_z, _mm_mul_ps(current_pixel_x, camera.pixel_delta_u_z));
                pixel_center_z = _mm_add_ps(pixel_center_z, _mm_mul_ps(current_pixel_y, camera.pixel_delta_v_z));

                //Update the stride for x
                current_pixel_x = _mm_add_ps(current_pixel_x, x_stride);

                //Compute ray direction
                auto ray_direction_x = _mm_sub_ps(pixel_center_x, camera.camera_center_x);
                auto ray_direction_y = _mm_sub_ps(pixel_center_y, camera.camera_center_y);
                auto ray_direction_z = _mm_sub_ps(pixel_center_z, camera.camera_center_z);

                //Package
                vec3x4 ray_direction_vec = {.x = ray_direction_x, .y = ray_direction_y, .z = ray_direction_z};
                vec3x4 ray_origin_vec = {.x = camera.camera_center_x, .y = camera.camera_center_y, .z = camera.camera_center_z};

                Rays pixel_rays = {.ray_origins = ray_origin_vec, .ray_directions = ray_direction_vec};

                //Compute color
                color4x4 color = ray_color(pixel_rays, camera);

                color = linear_to_gamma(color);

                //Write color to memory
                int pixel = row_index * camera.strided_image_width + col_index;
                write_color_to_memory(f, pixel, color.r, color.g, color.b);
            }
        }

        current_pixel_x = current_pixel_x_reset;
        current_pixel_y = _mm_add_ps(current_pixel_y, y_stride);
    }

    auto end_time = std::chrono::high_resolution_clock::now();

    std::chrono::duration<double, std::milli> elapsed = end_time - start_time;

    if (print_image)
    {
        print_framebuffer(f.pixel_r, f.pixel_g, f.pixel_b, camera.image_width, camera.image_height, camera.strided_image_width);
    }

    if (out != nullptr)
    {
        //Hand the framebuffer over instead of releasing it here
        out->f = f;
        out->image_width = camera.image_width;
        out->image_height = camera.image_height;
        out->strided_image_width = camera.strided_image_width;
    }
    else
    {
        _aligned_free(f.pixel_r);
        _aligned_free(f.pixel_g);
        _aligned_free(f.pixel_b);
    }

    return elapsed.count();
}

Rays get_ray(const Camera4& camera, __m128 current_pixel_x, __m128 current_pixel_y)
{
    auto offset = sample_square();

    __m128 sample_x = _mm_add_ps(current_pixel_x, offset.x);
    __m128 sample_y = _mm_add_ps(current_pixel_y, offset.y);

    //------For x compoent------------
    auto pixel_sample_x = _mm_add_ps(camera.pixel00_loc_x, _mm_mul_ps(sample_x, camera.pixel_delta_u_x));
    pixel_sample_x = _mm_add_ps(pixel_sample_x, _mm_mul_ps(sample_y, camera.pixel_delta_v_x));

    //------For y component------------
    auto pixel_sample_y = _mm_add_ps(camera.pixel00_loc_y, _mm_mul_ps(sample_x, camera.pixel_delta_u_y));
    pixel_sample_y  = _mm_add_ps(pixel_sample_y, _mm_mul_ps(sample_y, camera.pixel_delta_v_y));

    //------For z component------------
    auto pixel_sample_z = _mm_add_ps(camera.pixel00_loc_z, _mm_mul_ps(sample_x, camera.pixel_delta_u_z));
    pixel_sample_z = _mm_add_ps(pixel_sample_z, _mm_mul_ps(sample_y, camera.pixel_delta_v_z));

    //auto ray_origin = (defocus_angle <= 0) ? center : defocus_disk_sample();
    __m128 ray_origin_x = camera.camera_center_x;
    __m128 ray_origin_y = camera.camera_center_y;
    __m128 ray_origin_z = camera.camera_center_z;

    if (camera.defocus_angle > 0.0f)
    {
        //center + (p.x * defocus_disk_u) + (p.y * defocus_disk_v)
        vec3x4 disk_offset = random_in_unit_disk();

        ray_origin_x = _mm_add_ps(ray_origin_x, _mm_add_ps(_mm_mul_ps(disk_offset.x, camera.defocus_disk_u_x), _mm_mul_ps(disk_offset.y, camera.defocus_disk_v_x)));
        ray_origin_y = _mm_add_ps(ray_origin_y, _mm_add_ps(_mm_mul_ps(disk_offset.x, camera.defocus_disk_u_y), _mm_mul_ps(disk_offset.y, camera.defocus_disk_v_y)));
        ray_origin_z = _mm_add_ps(ray_origin_z, _mm_add_ps(_mm_mul_ps(disk_offset.x, camera.defocus_disk_u_z), _mm_mul_ps(disk_offset.y, camera.defocus_disk_v_z)));
    }

    auto ray_direction_x = _mm_sub_ps(pixel_sample_x, ray_origin_x);
    auto ray_direction_y = _mm_sub_ps(pixel_sample_y, ray_origin_y);
    auto ray_direction_z = _mm_sub_ps(pixel_sample_z, ray_origin_z);

    //Package
    vec3x4 ray_direction_vec = {.x = ray_direction_x, .y = ray_direction_y, .z = ray_direction_z};
    vec3x4 ray_origin_vec = {.x = ray_origin_x, .y = ray_origin_y, .z = ray_origin_z};

    Rays pixel_rays = {.ray_origins = ray_origin_vec, .ray_directions = ray_direction_vec};

    return pixel_rays;
}

vec3x4 sample_square()
{
    vec3x4 offset =
    {
        .x = _mm_sub_ps(random_float(),CONST_0_5),
        .y = _mm_sub_ps(random_float(),CONST_0_5),
        .z = _mm_sub_ps(random_float(),CONST_0_5),
    };

    return offset;
}