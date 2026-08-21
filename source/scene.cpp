#include "scene.h"
#include <cstdint>

RenderSettings render_settings;

static uint32_t scene_rng_state = 0x9E3779B9u;

static float scene_random_float()
{
    scene_rng_state ^= scene_rng_state << 13;
    scene_rng_state ^= scene_rng_state >> 17;
    scene_rng_state ^= scene_rng_state << 5;

    return static_cast<float>(scene_rng_state >> 8) * (1.0f / 16777216.0f);
}

static float scene_random_range(float min, float max)
{
    return min + (max - min) * scene_random_float();
}

static std::vector<SphereDesc> build_development_scene()
{
    std::vector<SphereDesc> spheres;

    spheres.push_back({.center = glm::vec3(0, -100.5f, -1), .radius = 100.0f,
                       .kind = MaterialKind::Diffuse, .albedo = glm::vec3(0.8f, 0.8f, 0.0f)});

    spheres.push_back({.center = glm::vec3(0, 0, -1.2f), .radius = 0.5f,
                       .kind = MaterialKind::Diffuse, .albedo = glm::vec3(0.1f, 0.2f, 0.5f)});

    spheres.push_back({.center = glm::vec3(-1.0f, 0, -1), .radius = 0.5f,
                       .kind = MaterialKind::Dielectric, .refraction_index = 1.5f});

    spheres.push_back({.center = glm::vec3(-1.0f, 0, -1), .radius = 0.4f,
                       .kind = MaterialKind::Dielectric, .refraction_index = 1.0f / 1.5f});

    spheres.push_back({.center = glm::vec3(1.0f, 0, -1), .radius = 0.5f,
                       .kind = MaterialKind::Metal, .albedo = glm::vec3(0.8f, 0.6f, 0.2f), .fuzz = 0.0f});

    return spheres;
}

static std::vector<SphereDesc> build_final_scene()
{
    scene_rng_state = 0x9E3779B9u;

    std::vector<SphereDesc> spheres;

    spheres.push_back({.center = glm::vec3(0, -1000, 0), .radius = 1000.0f,
                       .kind = MaterialKind::Diffuse, .albedo = glm::vec3(0.5f, 0.5f, 0.5f)});

    for (int a = -11; a < 11; a++)
    {
        for (int b = -11; b < 11; b++)
        {
            float choose_material = scene_random_float();

            float center_x_jitter = scene_random_float();
            float center_z_jitter = scene_random_float();

            glm::vec3 center = glm::vec3(a + 0.9f * center_x_jitter, 0.2f, b + 0.9f * center_z_jitter);

            if (glm::length(center - glm::vec3(4, 0.2f, 0)) <= 0.9f)
            {
                continue;
            }

            if (choose_material < 0.8f)
            {
                float r = scene_random_float() * scene_random_float();
                float g = scene_random_float() * scene_random_float();
                float b_channel = scene_random_float() * scene_random_float();

                spheres.push_back({.center = center, .radius = 0.2f,
                                   .kind = MaterialKind::Diffuse, .albedo = glm::vec3(r, g, b_channel)});
            }
            else if (choose_material < 0.95f)
            {
                float r = scene_random_range(0.5f, 1.0f);
                float g = scene_random_range(0.5f, 1.0f);
                float b_channel = scene_random_range(0.5f, 1.0f);

                float fuzz = scene_random_range(0.0f, 0.5f);

                spheres.push_back({.center = center, .radius = 0.2f,
                                   .kind = MaterialKind::Metal, .albedo = glm::vec3(r, g, b_channel), .fuzz = fuzz});
            }
            else
            {
                spheres.push_back({.center = center, .radius = 0.2f,
                                   .kind = MaterialKind::Dielectric, .refraction_index = 1.5f});
            }
        }
    }

    spheres.push_back({.center = glm::vec3(0, 1, 0), .radius = 1.0f,
                       .kind = MaterialKind::Dielectric, .refraction_index = 1.5f});

    spheres.push_back({.center = glm::vec3(-4, 1, 0), .radius = 1.0f,
                       .kind = MaterialKind::Diffuse, .albedo = glm::vec3(0.4f, 0.2f, 0.1f)});

    spheres.push_back({.center = glm::vec3(4, 1, 0), .radius = 1.0f,
                       .kind = MaterialKind::Metal, .albedo = glm::vec3(0.7f, 0.6f, 0.5f), .fuzz = 0.0f});

    return spheres;
}

std::vector<SphereDesc> build_scene_description(SceneSelection scene)
{
    if (scene == SceneSelection::Final)
    {
        return build_final_scene();
    }

    return build_development_scene();
}

CameraDesc scene_camera(SceneSelection scene)
{
    if (scene == SceneSelection::Final)
    {
        return CameraDesc
        {
            .vfov = 20.0f,
            .lookfrom = glm::vec3(13, 2, 3),
            .lookat = glm::vec3(0, 0, 0),
            .vup = glm::vec3(0, 1, 0),
            .defocus_angle = 0.6f,
            .focus_dist = 10.0f
        };
    }

    return CameraDesc
    {
        .vfov = 45.0f,
        .lookfrom = glm::vec3(-2, 2, 1),
        .lookat = glm::vec3(0, 0, -1),
        .vup = glm::vec3(0, 1, 0),
        .defocus_angle = 0.0f,
        .focus_dist = 3.4641016f
    };
}
