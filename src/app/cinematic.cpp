#include "cinematic.h"

#include <glm/common.hpp>
#include <glm/trigonometric.hpp>
#include <algorithm>
#include <cmath>
#include <span>

namespace
{
    struct Key
    {
        float time, radius, azimuth, elevation, look, fov, bank;
    };

    constexpr float CLOSEST = 0.0f;
    // Time in seconds, radius in Rs, angles in degrees. Keep turns unwrapped.
    constexpr Key SPIRAL[] = {
        { 0,      22, -20,  55, -11, 56,   0},
        { 7,      18,   1,  35,  -6, 56,  -3},
        {15,      11,  35,   2,  -1, 58,  -9},
        {19,       7,  58,   7,   1, 66, -11},
        {22,       4,  81,  15,  22, 74,  -7},
        {25,    2.3f, 105,  22, 105, 80,   3},
        {29, CLOSEST, 123,  25, 176, 80,   1},
        {36, CLOSEST, 126,  25, 180, 80,   0},
        {40,    2.3f, 145,  -4, 195, 78,   6},
        {45,       8, 176, -15, 318, 65,  10},
        {50,      16, 205, -26, 358, 49,   4},
        {55,      22, 220, -35, 360, 40,   0},
    };

    constexpr Key FLYBY[] = {
        { 0,      20, -75,  30, -12, 42,   0},
        { 8,      12, -44,   2,  -4, 56,  -7},
        {15,       6,  12,   6,   8, 72, -11},
        {20,       7,  62,   5,  16, 69,  -3},
        {25,      12,  99,   2,   6, 56,   5},
        {32,      19, 120, -22,   0, 42,   0},
    };

    constexpr Key HORIZON[] = {
        { 0,      18, -20,  12,   0, 44,   0},
        {10,       8,  -9,  14,   0, 54,  -2},
        {17,       4,   4,  18,  12, 70,  -5},
        {23,    2.2f,  21,  24, 102, 80,  -8},
        {31, CLOSEST,  33,  30, 175, 80,  -1},
        {40, CLOSEST,  35,  30, 180, 75,   0},
    };

    std::span<const Key> track(Cinematic::Preset preset)
    {
        using enum Cinematic::Preset;
        switch (preset)
        {
            case SpiralDive: return SPIRAL;
            case DiskFlyby: return FLYBY;
            case HorizonDive: return HORIZON;
            case Classic: return {};
        }
        return {};
    }

    // Monotone cubic interpolation keeps the radius above the chosen minimum.
    float interpolate(std::span<const Key> keys, float time, float Key::*field, float near_radius)
    {
        auto value = [&](size_t i) {
            const float v = keys[i].*field;
            return field == &Key::radius && v == CLOSEST ? near_radius : v;
        };
        auto slope = [&](size_t i) {
            return (value(i + 1) - value(i)) / (keys[i + 1].time - keys[i].time);
        };
        auto tangent = [&](size_t i) {
            if (i == 0 || i + 1 == keys.size()) return 0.0f;
            const float a = slope(i - 1), b = slope(i);
            return a * b > 0.0f ? 2.0f * a * b / (a + b) : 0.0f;
        };

        size_t i = 0;
        while (i + 2 < keys.size() && time > keys[i + 1].time) ++i;
        const float dt = keys[i + 1].time - keys[i].time;
        const float t = std::clamp((time - keys[i].time) / dt, 0.0f, 1.0f);
        const float u = 1.0f - t;
        return glm::mix(value(i), value(i + 1), t * t * (3.0f - 2.0f * t)) +
               dt * t * u * (u * tangent(i) - t * tangent(i + 1));
    }

    float ease_range(float time, float begin, float end)
    {
        const double t = std::clamp((time - begin) / (end - begin), 0.0f, 1.0f);
        return t * t * t * (t * (t * 6.0 - 15.0) + 10.0);
    }

    Key classic(float time, float near_radius)
    {
        float approach = ease_range(time, 6.0f, 27.0f);
        float depart = ease_range(time, 36.0f, 51.0f);
        float radius = glm::mix(22.0f, near_radius, approach);
        radius = glm::mix(radius, 22.0f, depart);
        float azimuth = glm::mix(-20.0f, 95.0f, ease_range(time, 0.0f, 51.0f));
        float elevation = glm::mix(18.0f, 28.0f, approach * (1.0f - depart));
        float look = ease_range(time, 17.0f, 27.0f) * (1.0f - ease_range(time, 39.0f, 49.0f));
        return {time, radius, azimuth, elevation, 172.0f * look, 65.0f, 0.0f};
    }

    Key sample_key(Cinematic::Preset preset, float time, float near_radius)
    {
        const auto keys = track(preset);
        if (keys.empty()) return classic(time, near_radius);
        auto at = [&](float Key::*field) { return interpolate(keys, time, field, near_radius); };
        const float azimuth = at(&Key::azimuth);
        // Sample the trailing view from shot time so seeking matches playback.
        const float delay = 0.35f * glm::smoothstep(0.0f, 2.0f, keys.back().time - time);
        const float lag = azimuth - interpolate(keys, time - delay, &Key::azimuth, near_radius);
        return {time, at(&Key::radius), azimuth, at(&Key::elevation),
                at(&Key::look) + lag, at(&Key::fov), at(&Key::bank)};
    }
}

float Cinematic::duration(Preset preset)
{
    const auto keys = track(preset);
    return keys.empty() ? 55.0f : keys.back().time;
}

Cinematic::Pose Cinematic::sample(Preset preset, float time, float near_radius)
{
    const Key key = sample_key(preset, time, near_radius);
    const double azimuth = glm::radians(double(key.azimuth));
    const double elevation = glm::radians(double(key.elevation));
    const double angle = glm::radians(double(key.look));
    const glm::dvec3 radial(std::sin(azimuth) * std::cos(elevation), std::sin(elevation),
                            std::cos(azimuth) * std::cos(elevation));
    const glm::dvec3 tangent(std::cos(azimuth), 0.0, -std::sin(azimuth));
    return {radial * double(key.radius), -radial * std::cos(angle) + tangent * std::sin(angle),
            key.fov, key.bank};
}
