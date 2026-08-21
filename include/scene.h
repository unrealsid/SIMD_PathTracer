#ifndef PATHTRACING_SCENE_H
#define PATHTRACING_SCENE_H

#include <vector>
#include <glm/glm.hpp>

enum class SceneSelection
{
    Development,
    Final
};

struct RenderSettings
{
    SceneSelection scene = SceneSelection::Final;
    int samples_per_pixel = 10;
    int max_depth = 10;
};

extern RenderSettings render_settings;

enum class MaterialKind
{
    Diffuse,
    Metal,
    Dielectric
};

struct SphereDesc
{
    glm::vec3 center = glm::vec3(0.0f);
    float radius = 0.0f;

    MaterialKind kind = MaterialKind::Diffuse;
    glm::vec3 albedo = glm::vec3(0.0f);
    float fuzz = 0.0f;
    float refraction_index = 1.0f;
};

struct CameraDesc
{
    float vfov = 45.0f;

    glm::vec3 lookfrom = glm::vec3(0.0f);
    glm::vec3 lookat = glm::vec3(0.0f, 0.0f, -1.0f);
    glm::vec3 vup = glm::vec3(0.0f, 1.0f, 0.0f);

    float defocus_angle = 0.0f;
    float focus_dist = 1.0f;
};

std::vector<SphereDesc> build_scene_description(SceneSelection scene);

CameraDesc scene_camera(SceneSelection scene);

#endif //PATHTRACING_SCENE_H
