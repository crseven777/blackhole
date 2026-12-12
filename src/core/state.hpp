#pragma once
#include <glm/glm.hpp>
#include <string>
#include <algorithm>
#include <cmath>
struct Settings {
    float mass = 1, distance = 48, elevation = 5, azimuth = 0, fov = 32, roll = 7;
    float look = 0, pitch = 0, inner = 6, outer = 25, temp = 6200, emission = 1.35, scale = 1,
          turbulence = .75, rotation = 1, speed = 1;
    float step = .035, bloom = .095, exposure = 1, resolution = 1, spin = 0, thickness = .026;
    int quality = 1, budget = 1200, mode = 0, tone = 0;
    bool disk = true, lens = true, red = true, shift = true, beam = true, higher = true, stars = true;
    bool film = false, delay = false;
    float opacity = .48f;
    bool aa = true, cache = true, fly = false, automatic = false, paused = false, volume = false;
    glm::ivec2 extent(float aspect) const {
        static constexpr int heights[] = {540, 720, 1080, 1440, 2160};
        int h = std::min(3240, int(heights[quality] * resolution));
        return {std::clamp(int(std::round(h * aspect)), 1, 7680), h};
    }
    bool save(const std::string& path) const;
    bool load(const std::string& path);
};
struct Frame {
    glm::vec3 eye, forward, right, up;
    explicit Frame(const Settings&);
};
struct Stats {
    float gpu = 0, unresolved = 0;
    bool cached = false, cuda = false;
};

inline float iscoRadius(float a) {
    float z = 1 + std::cbrt(1 - a * a) * (std::cbrt(1 + a) + std::cbrt(1 - a));
    float w = std::sqrt(3 * a * a + z * z);
    return 3 + w - std::copysign(1.f, a) * std::sqrt(std::max(0.f, (3 - z) * (3 + z + 2 * w)));
}
