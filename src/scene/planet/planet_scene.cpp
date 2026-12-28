#include "core/config.h"
#include "scene/planet/planet_system.h"
#include "scene/vk_scene.h"

#include <algorithm>
#include <cmath>

std::optional<SceneManager::PlanetBounds> SceneManager::planet_bounds(std::string_view name) const
{
    if (_planetSystem)
    {
        if (const auto *body = _planetSystem->find_body_by_name(name))
            return PlanetBounds{body->center_world, body->radius_m, body->terrain};
    }
    return std::nullopt;
}

void SceneManager::clamp_above_terrain(Camera &camera, double surface_clearance_m) const
{
    PlanetSystem *planets = get_planet_system();
    if (!planets || !planets->enabled())
    {
        return;
    }

    const double clearance_m = std::max(0.0, surface_clearance_m);

    const PlanetSystem::PlanetBody *best_body = nullptr;
    WorldVec3 best_dir{0.0, 0.0, 1.0};
    double best_min_dist = 0.0;
    double best_penetration = 0.0;

    for (const PlanetSystem::PlanetBody &body : planets->bodies())
    {
        if (!body.visible || !body.terrain || !(body.radius_m > 0.0))
        {
            continue;
        }

        const WorldVec3 to_cam = camera.position_world - body.center_world;
        const double dist2 = glm::dot(to_cam, to_cam);
        const double dist = (dist2 > 0.0) ? std::sqrt(dist2) : 0.0;
        const WorldVec3 dir = (dist > 1.0e-12) ? (to_cam * (1.0 / dist)) : WorldVec3(0.0, 0.0, 1.0);

        const double displacement_m = planets->sample_terrain_displacement_m(body, dir);
        const double min_dist = body.radius_m + displacement_m + clearance_m;
        const double penetration = min_dist - dist;
        if (penetration > best_penetration)
        {
            best_penetration = penetration;
            best_body = &body;
            best_dir = dir;
            best_min_dist = min_dist;
        }
    }

    if (best_body && best_penetration > 0.0)
    {
        camera.position_world = best_body->center_world + best_dir * best_min_dist;
    }
}
bool SceneManager::planet_in_cascades(const WorldVec3 &origin_world) const
{
    if (!_planetSystem || !_planetSystem->enabled()) return false;

    auto point_in_any_cascade = [&](const glm::vec3 &p_local) -> bool
    {
        for (int ci = 0; ci < kShadowCascadeCount; ++ci)
        {
            const glm::vec4 clip = sceneData.lightViewProjCascades[ci] * glm::vec4(p_local, 1.0f);
            if (std::abs(clip.w) < 1.0e-6f)
            {
                continue;
            }

            const glm::vec3 ndc = glm::vec3(clip) * (1.0f / clip.w);
            if (std::abs(ndc.x) <= 1.0f &&
                std::abs(ndc.y) <= 1.0f &&
                ndc.z >= 0.0f &&
                ndc.z <= 1.0f)
            {
                return true;
            }
        }
        return false;
    };

    for (const PlanetSystem::PlanetBody &body : _planetSystem->bodies())
    {
        if (!body.visible || body.radius_m <= 0.0)
        {
            continue;
        }

        const WorldVec3 to_cam = mainCamera.position_world - body.center_world;
        const double dist2 = glm::dot(to_cam, to_cam);
        if (!(dist2 > 1.0e-16))
        {
            continue;
        }

        const double dist = std::sqrt(dist2);
        const WorldVec3 dir = to_cam * (1.0 / dist);
        const WorldVec3 surface_world = body.center_world + dir * body.radius_m;
        const glm::vec3 surface_local = world_to_local(surface_world, origin_world);

        if (point_in_any_cascade(surface_local))
        {
            return true;
        }
    }
    return false;
}

uint32_t SceneManager::updatePlanetOccluders(const WorldVec3 &origin_world)
{
    for (glm::vec4 &occluder : sceneData.planetOccluders)
    {
        occluder = glm::vec4(0.0f);
    }

    if (!_planetSystem || !_planetSystem->enabled())
    {
        return 0u;
    }

    struct PlanetCandidate
    {
        const PlanetSystem::PlanetBody *body = nullptr;
        double score = 0.0;
    };

    std::vector<PlanetCandidate> candidates;
    candidates.reserve(_planetSystem->bodies().size());

    for (const PlanetSystem::PlanetBody &body : _planetSystem->bodies())
    {
        if (!body.visible || !(body.radius_m > 0.0))
        {
            continue;
        }

        const WorldVec3 to_cam = mainCamera.position_world - body.center_world;
        const double dist2 = glm::dot(to_cam, to_cam);
        const double dist = (dist2 > 1.0e-16) ? std::sqrt(dist2) : 0.0;
        const double score = (dist > 0.0) ? (body.radius_m / dist) : 1.0e30;
        candidates.push_back(PlanetCandidate{&body, score});
    }

    std::sort(candidates.begin(), candidates.end(),
              [](const PlanetCandidate &a, const PlanetCandidate &b)
              {
                  return a.score > b.score;
              });

    const uint32_t occluder_count = static_cast<uint32_t>(std::min<size_t>(4, candidates.size()));
    for (uint32_t i = 0; i < occluder_count; ++i)
    {
        const PlanetSystem::PlanetBody &body = *candidates[i].body;
        const glm::vec3 center_local = world_to_local(body.center_world, origin_world);
        const float radius_m = static_cast<float>(std::max(0.0, body.radius_m));
        sceneData.planetOccluders[i] = glm::vec4(center_local, radius_m);
    }

    return occluder_count;
}
