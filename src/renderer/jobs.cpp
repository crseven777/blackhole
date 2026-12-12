#include "renderer/acceptance.hpp"
#include "physics/trajectory.hpp"
#include "ui/export.hpp"
#include "renderer/stress.hpp"
#include "renderer/jobs.hpp"
#include "renderer/film.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <numeric>
#include <filesystem>
namespace {
void gallery(Renderer& r) {
    Settings s;
    auto shot = [&](std::string name) {
        r.draw(s, {1280, 720}, 0, 1, true);
        r.png("outputs/screenshots/" + name + ".png");
    };
    for (int mode : {0, 1, 2}) {
        s.disk = false;
        s.mode = mode;
        shot("sky" + std::to_string(mode));
    }
    for (int mode : {0, 4, 5}) {
        s.disk = true;
        s.mode = mode;
        shot("disk" + std::to_string(mode));
    }
    s.mode = 0;
    s.red = s.beam = s.shift = false;
    shot("no-shift");
    s = Settings{};
    s.lens = false;
    shot("flat");
    s = Settings{};
    s.elevation = 70;
    shot("high");
    s = Settings{};
    s.spin = .94;
    s.inner = iscoRadius(s.spin);
    shot("kerr");
    s = Settings{};
    s.volume = true;
    shot("volume");
}
void regression(Renderer& r) {
    Settings s;
    glm::ivec2 n(641, 361);
    auto require = [](bool ok, const char* msg) {
        if (!ok)
            throw std::runtime_error(msg);
    };
    for (double a : {-.998, -.58, 0., .58, .998}) {
        for (int sign : {-1, 1}) {
            const double b = criticalL(a, sign);
            Trajectory plunge(b - sign * .0001, .005, 65536, a), escape(b + sign * .0001, .005, 65536, a);
            require(std::string(plunge.status) == "Capture" && std::string(escape.status) == "Escape" &&
                        plunge.error < 1e-6 && escape.error < 1e-6,
                    "equatorial Kerr inset");
        }
    }
    s.disk = false;
    s.step = .005;
    s.budget = 8192;
    s.roll = 0;
    for (float e : {-80.f, -30.f, -.1f, 0.f, .1f, 30.f, 80.f}) {
        s.elevation = e;
        r.draw(s, n, 0, 1, true);
        int edge = int(180.5 * std::tan(std::asin(std::sqrt(27. * (1 - 2. / s.distance)) / s.distance)) /
                       std::tan(glm::radians(s.fov) * .5));
        require(r.read(0, 320, 180).w == 1, "central capture");
        require(r.read(0, 320 + edge - 1, 180).w == 1 && r.read(0, 320 + edge + 2, 180).w == 2,
                "shadow radius");
    }
    s.budget = 2;
    r.draw(s, n, 0, 1, true);
    require(r.stats.unresolved > 95, "timeout detection");
    s = Settings{};
    s.roll = 0;
    s.turbulence = 0;
    r.draw(s, n, 0, 1, true);
    int direct = 0, higher = 0, ix = 0, iy = 0;
    for (int y = 0; y < n.y; y++) {
        auto z = r.read(0, 320, y);
        if (z.w >= 3) {
            float radius = glm::length(glm::vec2(z));
            require(radius >= 5.999 && radius <= 25.001, "disk radius");
            if (z.w == 3)
                direct++;
            else {
                higher++;
                iy = y;
            }
        }
    }
    require(direct && higher, "disk orders");
    s.higher = false;
    r.draw(s, n, 0, 1, true);
    require(r.read(0, 320, iy).w < 3, "higher order toggle");
    s.higher = true;
    s.red = s.beam = s.shift = false;
    s.mode = 4;
    r.draw(s, n, 0, 1, true);
    for (int x = 0; x < 320; x += 3)
        if (r.read(0, x, 185).w == 3) {
            ix = x;
            break;
        }
    require(ix >= 0 && r.read(0, ix, 185).w == 3, "disk test ray");
    auto neutral = r.read(2, ix, 185);
    s.red = s.shift = s.beam = true;
    r.draw(s, n, 0, 1, true);
    require(glm::length(r.read(2, ix, 185) - neutral) > .001f, "radiation control");
    require(r.stats.cached, "geometry reuse");
    require(s.save(".deps/test.txt"), "save preset");
    Settings copy;
    require(copy.load(".deps/test.txt") && copy.mode == 4, "load preset");
    s = Settings{};
    s.disk = false;
    s.roll = s.elevation = 0;
    s.budget = 8192;
    // Equatorial circular Kerr photon orbits give both horizontal edges
    // independently from the shader. Transform lambda back into ZAMO angle.
    for (double a : {.1, .5, .94}) {
        s.spin = a;
        r.draw(s, n, 0, 1, true);
        double R = s.distance;
        double g = R * R + a * a + 2 * a * a / R;
        double lapse = std::sqrt((R * R - 2 * R + a * a) / g), omega = 2 * a / (R * g);
        for (int sign : {-1, 1}) {
            double radius = 2 * (1 + std::cos(2 * std::acos(sign * a) / 3));
            double lambda = (radius * radius * (radius - 3) + a * a * (radius + 1)) / (a * (1 - radius));
            double sine = -lambda * lapse / ((1 - omega * lambda) * std::sqrt(g));
            double pixel = 180.5 * std::tan(std::asin(sine)) / std::tan(glm::radians(s.fov) * .5);
            int x = 320 + int(std::round(pixel));
            require(r.read(0, x - sign, 180).w == 1 && r.read(0, x + sign, 180).w == 2,
                    "Kerr equatorial boundary");
            std::cout << "Kerr a=" << a << " predicted edge " << pixel << " px, bracketed within 1.5 px\n";
        }
    }
    s = Settings{};
    s.volume = true;
    r.draw(s, n, 0, 1, true);
    auto color = r.read(2, 320, 180);
    require(std::isfinite(color.x) && r.stats.unresolved < .01, "volume integration");
    s.volume = false;
    s.mode = 3;
    r.draw(s, n, 0, 1, true);
    require(!r.stats.cached, "volume geometry invalidation");
    std::cout << "PASS shadow sweep, timeouts, disk orders, radiation, cache and presets\n";
}
void benchmark(Renderer& r) {
    std::filesystem::create_directories("outputs/benchmarks");
    std::ofstream csv("outputs/benchmarks/timings.csv");
    csv << "width,height,h,cached,frame,ms,gpu_ms,unresolved_pct\n";
    Settings s;
    for (int q = 0; q < 5; q++)
        for (float step : {.035f, .015f})
            for (bool reuse : {false, true}) {
                s.quality = q;
                s.step = step;
                s.cache = reuse;
                auto n = s.extent(16.f / 9);
                for (int j = -5; j < 30; j++) {
                    auto start = std::chrono::steady_clock::now();
                    r.draw(s, n, j * .2f, 1, true);
                    double ms =
                        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start)
                            .count();
                    if (j >= 0)
                        csv << n.x << ',' << n.y << ',' << step << ',' << reuse << ',' << j << ',' << ms
                            << ',' << r.stats.gpu << ',' << r.stats.unresolved << '\n';
                }
                csv.flush();
                std::cout << n.y << "p step " << step << " cached " << reuse << std::endl;
            }
}
} // namespace
void job(const std::string& cmd, Renderer& r) {
    if (cmd == "--film" || cmd == "--stills")
        makeFilm(r, cmd == "--stills");
    else if (cmd == "--export-check") {
        Settings s = filmCamera(.5f);
        s.volume = true;
        s.delay = true;
        ExportTask task;
        task.start(s, 2.f, "384x216", 12, 1, 1, "fixed");
        task.poll(true);
        if (task.fraction != 1 || !std::filesystem::exists(task.output))
            throw std::runtime_error(task.status);
        std::filesystem::rename(task.output, "outputs/validation/export-check.mp4");
        task.start(s, 0.f, "1280x720", 24, 10, 1, "orbit");
        usleep(300000);
        task.cancel();
        task.poll(true);
        if (std::filesystem::exists(task.output) || task.status != "Export cancelled")
            throw std::runtime_error("Cancel failed");
    } else if (cmd == "--sample-transport")
        sampleTransport(r);
    else if (cmd == "--stress-transport")
        stressTransport(r);
    else if (cmd == "--gallery")
        gallery(r);
    else if (cmd == "--check")
        regression(r);
    else if (cmd == "--benchmark")
        benchmark(r);
    else if (cmd == "--stress")
        stress(r);
    else if (cmd == "--video")
        videoStream(r);
    else if (cmd == "--offline") {
        Settings s;
        s.load("outputs/session.txt");
        s.budget = 8192;
        s.step = .01;
        r.draw(s, {3840, 2160}, 0, 4, true);
        r.png("outputs/screenshots/offline.png");
    } else
        throw std::runtime_error("Unknown command " + cmd);
}
