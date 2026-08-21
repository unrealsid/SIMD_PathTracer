#include "vector_path_tracer.h"

#include <chrono>
#include <glm/glm.hpp>

#include "world.h"
#include "camera.h"
#include "scene.h"

int LANE_WIDTH = 4;

static Camera4 render_camera;

static int built_image_width = 0;
static SceneSelection built_scene = SceneSelection::Development;
static int built_samples_per_pixel = 0;
static int built_max_depth = 0;

int get_framebuffer_width(int original_width)
{
    int end = (original_width % LANE_WIDTH == 0) ? original_width : original_width - (original_width % LANE_WIDTH);
    return end;
}

static Material make_material(const SphereDesc& desc)
{
    if (desc.kind == MaterialKind::Metal)
    {
        return make_metal(desc.albedo, desc.fuzz);
    }

    if (desc.kind == MaterialKind::Dielectric)
    {
        return make_dielectric(desc.refraction_index);
    }

    return make_diffuse(desc.albedo);
}

void init(int image_width)
{
    clear_objects();

    for (const SphereDesc& desc : build_scene_description(render_settings.scene))
    {
        add_object(std::make_shared<Sphere>(desc.center, desc.radius, make_material(desc)));
    }

    const CameraDesc camera_desc = scene_camera(render_settings.scene);

    render_camera.image_width = image_width;
    render_camera.samples_per_pixel = render_settings.samples_per_pixel;
    render_camera.max_depth = render_settings.max_depth;

    render_camera.vfov = camera_desc.vfov;
    render_camera.lookfrom = camera_desc.lookfrom;
    render_camera.lookat = camera_desc.lookat;
    render_camera.vup = camera_desc.vup;

    render_camera.defocus_angle = camera_desc.defocus_angle;
    render_camera.focus_dist = camera_desc.focus_dist;

    initialize(render_camera);

    built_image_width = image_width;
    built_scene = render_settings.scene;
    built_samples_per_pixel = render_settings.samples_per_pixel;
    built_max_depth = render_settings.max_depth;
}

double draw_frame(bool print_image, int image_width, FrameView* out)
{
    if (render_camera.image_height == 0
        || built_image_width != image_width
        || built_scene != render_settings.scene
        || built_samples_per_pixel != render_settings.samples_per_pixel
        || built_max_depth != render_settings.max_depth)
    {
        init(image_width);
    }

    return render(render_camera, print_image, out);
}

double vector_color(int image_width, int image_height, bool print_image)
{
    //Init
    int strided_image_width = (image_width + ALIGNMENT - 1) &~(ALIGNMENT - 1); //Align the buffer to multiples of 64
    int num_pixels = strided_image_width * image_height;

    framebuffer f;
    init_framebuffers(f, num_pixels);
    clear_framebuffer(f.pixel_r, f.pixel_g, f.pixel_b, strided_image_width, image_height);

    __m128 inverse_image_height = _mm_set1_ps(1.0f / static_cast<float>(image_height - 1));
    __m128 inverse_image_width = _mm_set1_ps(1.0f / static_cast<float>(image_width - 1));

    __m128 current_pixel_vector_r = _mm_setr_ps(0.0f, 1.0f, 2.0f, 3.0f);
    __m128 base_r = current_pixel_vector_r;

    __m128 current_pixel_vector_g = _mm_setzero_ps();

    int col_index = 0;

    auto start_time = std::chrono::high_resolution_clock::now();

    //Main loop
    for (int row_index = 0; row_index < image_height; row_index++)
    {
        for (col_index = 0; col_index < strided_image_width; col_index += 4)
        {
            //auto r = double(i) / (image_width-1);
            //auto g = double(j) / (image_height-1);
            __m128 r_div = _mm_mul_ps(current_pixel_vector_r, inverse_image_width);
            __m128 g_div = _mm_mul_ps(current_pixel_vector_g, inverse_image_height);

            int pixel = row_index * strided_image_width + col_index;
            write_color_to_memory(f, pixel, r_div, g_div, _mm_setzero_ps());

            current_pixel_vector_r = _mm_add_ps(current_pixel_vector_r, STEP_VECTOR_R);
        }

        //Reset pixel rgb accumulator
        current_pixel_vector_r = base_r;
        current_pixel_vector_g = _mm_add_ps(current_pixel_vector_g, STEP_VECTOR_G);
    }

    auto end_time = std::chrono::high_resolution_clock::now();

    std::chrono::duration<double, std::milli> elapsed = end_time - start_time;

    if (print_image)
    {
        print_framebuffer(f.pixel_r, f.pixel_g, f.pixel_b, image_width, image_height, strided_image_width);
    }

    _aligned_free(f.pixel_r);
    _aligned_free(f.pixel_g);
    _aligned_free(f.pixel_b);

    return elapsed.count();
}
