#pragma once

#include <glm/vec3.hpp>

namespace Cinematic
{
    enum class Preset { SpiralDive, DiskFlyby, HorizonDive, Classic };

    struct Pose
    {
        glm::dvec3 position;
        glm::dvec3 direction;
        float fov;
        float bank;
    };

    float duration(Preset preset);
    Pose sample(Preset preset, float time, float near_radius);
}
