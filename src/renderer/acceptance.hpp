#pragma once
#include "renderer/render.hpp"
#include <chrono>
#include <fstream>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <unistd.h>

inline std::string backendName() { return std::getenv("EH_CUDA") ? "cuda" : "glsl"; }
inline void sampleTransport(Renderer& renderer) {
    const auto root = "outputs/validation/" + backendName();
    std::filesystem::create_directories("outputs/validation");
    std::ofstream csv(root + "-rays.csv");
    csv.exceptions(std::ios::failbit | std::ios::badbit);
    csv << std::setprecision(10)
        << "spin,elevation,inner,disk,screenX,screenY,type,x,y,z,steps,error,b,travel\n";
    Settings s;
    s.roll = 0;
    s.step = .012f;
    s.budget = 8192;
    s.delay = true;
    for (float spin : {-.998f, -.58f, 0.f, .58f, .998f}) {
        s.spin = spin;
        s.inner = iscoRadius(spin);
        for (float angle : {-34.f, 5.f, 82.f}) {
            s.elevation = angle;
            for (bool disk : {false, true}) {
                s.disk = disk;
                renderer.draw(s, {161, 101}, 0, 1, true);
                for (glm::ivec2 d : {glm::ivec2(-51, 11),
                                     {-31, -15},
                                     {-21, 5},
                                     {-17, 9},
                                     {-9, 0},
                                     {2, 5},
                                     {9, -7},
                                     {16, 9},
                                     {20, -11},
                                     {24, 4},
                                     {36, 2},
                                     {47, -9},
                                     {6, 28},
                                     {-2, -31}}) {
                    auto p = renderer.read(0, 80 + d.x, 50 + d.y), a = renderer.read(1, 80 + d.x, 50 + d.y);
                    csv << spin << ',' << angle << ',' << s.inner << ',' << disk << ',' << d.x << ',' << d.y
                        << ',' << p.w << ',' << p.x << ',' << p.y << ',' << p.z << ',' << a.x << ',' << a.y
                        << ',' << a.z << ',' << a.w << '\n';
                }
            }
        }
    }
    std::ofstream vol(root + "-transfer.csv");
    vol.exceptions(std::ios::failbit | std::ios::badbit);
    vol << "spin,h,opacity,pixel,r,g,b,transmission\n";
    s = Settings{};
    s.delay = s.volume = true;
    s.spin = .58f;
    s.budget = 8192;
    s.elevation = 7;
    for (float spin : {-.9f, 0.f, .58f, .998f}) {
        s.spin = spin;
        s.inner = iscoRadius(spin);
        for (float h : {.028f, .014f, .007f}) {
            s.step = h;
            for (float opacity : {0.f, .25f, .5f}) {
                s.opacity = opacity;
                renderer.draw(s, {161, 101}, 9, 1, true);
                if (renderer.stats.unresolved != 0)
                    throw std::runtime_error("unexpected volume timeout");
                for (int i = 0; i < 128; i++) {
                    int x = (37 * i) % 161, y = 34 + (i * 13) % 33;
                    auto p = renderer.read(1, x, y);
                    vol << std::setprecision(9) << spin << ',' << h << ',' << opacity << ',' << i << ','
                        << p.x << ',' << p.y << ',' << p.z << ',' << p.w << '\n';
                }
            }
        }
    }
    s.spin = .58f;
    s.inner = iscoRadius(s.spin);
    s.step = .018f;
    s.film = true;
    renderer.draw(s, {1280, 720}, 14, 1, true);
    renderer.png(root + "-volume.png");
    s.volume = false;
    renderer.draw(s, {1280, 720}, 14, 1, true);
    renderer.png(root + "-thin.png");
}
inline void stressTransport(Renderer& r) {
    using Clock = std::chrono::steady_clock;
    auto start = Clock::now();
    std::ofstream out("outputs/validation/" + backendName() + "-stress.csv");
    out << "seconds,frame,rss_kib,spin,volume,gpu_ms,unresolved_pct\n";
    Settings s;
    s.delay = true;
    s.budget = 4096;
    double next = 0;
    for (int i = 0;; i++) {
        const double t = std::chrono::duration<double>(Clock::now() - start).count();
        s.azimuth = i * .16f;
        s.elevation = 50 * std::sin(t * .21);
        s.spin = .998f * std::sin(t * .34);
        s.inner = iscoRadius(s.spin);
        s.volume = (i / 40) % 2;
        s.mode = s.volume && i % 3 == 1 ? 8 : 0;
        glm::ivec2 n = (i / 200) % 2 ? glm::ivec2(640, 360) : glm::ivec2(487, 269);
        r.draw(s, n, t * 4, 1, true);
        if (t >= next) {
            long pages, rss;
            std::ifstream("/proc/self/statm") >> pages >> rss;
            auto z = r.read(2, n.x / 2, n.y / 2);
            if (!std::isfinite(z.x + z.y + z.z) || r.stats.unresolved > .01)
                throw std::runtime_error("transport stress failure");
            out << t << ',' << i + 1 << ',' << rss * sysconf(_SC_PAGESIZE) / 1024 << ',' << s.spin << ','
                << s.volume << ',' << r.stats.gpu << ',' << r.stats.unresolved << std::endl;
            next += 2;
        }
        if (t >= 180)
            break;
    }
}
