#pragma once
#include "renderer/render.hpp"
#include <fstream>
#include <chrono>
#include <iostream>
#include <unistd.h>

inline void stress(Renderer& r) {
    std::ofstream out("outputs/validation/stress.csv");
    out << "seconds,frames,resident_KiB\n";
    Settings s;
    auto start = std::chrono::steady_clock::now();
    int next = 0;
    for (int i = 0;; ++i) {
        double t = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        s.azimuth = i * .13f;
        s.elevation = 40 * std::sin(i * .004);
        s.mode = (i / 200) % 8;
        r.draw(s, (i / 400) % 2 ? glm::ivec2(960, 540) : glm::ivec2(1280, 720), t * 9, 1, true);
        if (t >= next) {
            long pages, rss;
            std::ifstream("/proc/self/statm") >> pages >> rss;
            out << t << ',' << i + 1 << ',' << rss * sysconf(_SC_PAGESIZE) / 1024 << std::endl;
            next += 10;
        }
        if (t >= 180)
            break;
    }
}
