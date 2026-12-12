#pragma once
#include <fstream>
#include <cstdlib>
#include <stdexcept>
#include "renderer/render.hpp"
#include <iostream>

inline Settings filmCamera(float t) {
    Settings s;
    s.film = true;
    s.emission = 7.8f;
    s.outer = 26;
    s.spin = .58f;
    s.inner = iscoRadius(s.spin);
    s.turbulence = .94f;
    s.exposure = 1.f;
    s.bloom = .34f;
    s.step = .018f;
    s.budget = 2400;
    s.fov = 25.f;
    float motion = t * t * (3.f - 2.f * t);
    float travel = .4f * t + .6f * motion;
    s.distance = 70.f - 29.f * travel;
    s.elevation = 5.8f - 3.88f * motion;
    s.roll = 11.f - 14.f * motion;
    s.look = -3.4f + 4.7f * travel;
    s.pitch = 1.25f - 1.65f * travel;
    s.azimuth = -8.f + 18.f * t;
    return s;
}
inline void makeFilm(Renderer& renderer, bool stills) {
    constexpr int frames = 432;
    for (int i = 0; i < frames; i++) {
        if (stills && i % 108 != 0 && i != 431)
            continue;
        auto s = filmCamera(float(i) / (frames - 1));
        renderer.draw(s, stills ? glm::ivec2(1536, 644) : glm::ivec2(3840, 1608), i * .245f, 4);
        if (stills)
            renderer.png(".deps/still" + std::to_string(i) + ".png");
        else
            renderer.streamFrame();
        if (i % 24 == 0)
            std::cerr << "Frame " << i << "/" << frames << std::endl;
    }
}

inline void videoStream(Renderer& renderer) {
    int width, height, count, fps, samples;
    std::string motion;
    float start;
    if (!(std::cin >> width >> height >> count >> fps >> samples >> motion >> start) || width < 64 ||
        height < 64 || width > 7680 || height > 4320 || count < 2 || count > 216000 || fps <= 0 ||
        fps > 120 || (samples != 1 && samples != 4 && samples != 9 && samples != 16))
        throw std::invalid_argument("Use scripts/video.sh to supply the stream configuration");
    Settings base;
    auto preset = std::getenv("EH_PRESET"), progress = std::getenv("EH_PROGRESS");
    if (preset && *preset && !base.load(preset))
        throw std::runtime_error("Invalid video preset");
    for (int i = 0; i < count; ++i) {
        float u = float(i) / (count - 1), seconds = float(i) / fps;
        Settings s = base;
        if (motion == "orbit")
            s.azimuth += seconds * 6.f;
        if (motion == "approach" || motion == "plasma") {
            auto shot = filmCamera(u);
            if (!preset || !*preset)
                s = shot;
            s.distance = shot.distance;
            s.elevation = shot.elevation;
            s.azimuth = shot.azimuth;
            s.roll = shot.roll;
            s.fov = shot.fov;
            s.look = shot.look;
            s.pitch = shot.pitch;
            if (motion == "plasma") {
                s.volume = true;
                s.delay = true;
                s.thickness = .012f;
                s.opacity = .19f;
                s.temp = 7250;
                s.emission = 4.7f;
                s.bloom = .21f;
                s.turbulence = 1;
            }
        }
        float speed = (motion == "approach" || motion == "plasma") ? 5.88f : 9.f;
        renderer.draw(s, {width, height}, start + seconds * speed * s.speed / s.mass, samples);
        renderer.streamFrame();
        if (progress && *progress)
            std::ofstream(progress) << (i + 1) << ' ' << count;
        if (i % fps == 0)
            std::cerr << "Frame " << i << "/" << count << "\n";
    }
}
