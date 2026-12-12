#include "renderer/capture.hpp"
#include "core/window.hpp"
#include "renderer/probe.hpp"
#include "renderer/jobs.hpp"
#include "renderer/film.hpp"
#include "camera/control.hpp"
#include "ui/panel.hpp"
#include <iostream>
#include <stdexcept>
#include <string>
#include <chrono>
#include <filesystem>

int main(int argc, char** argv) try {
    const std::string arg = argc > 1 ? argv[1] : "";
    bool test = arg == "--test", smoke = arg == "--smoke";
    if (argc > 2)
        throw std::runtime_error("Expected one command");
    if (arg == "--film" || arg == "--video")
        std::cout.rdbuf(std::cerr.rdbuf());
    Window window(!arg.empty() && !smoke);
    auto* w = window.get();
    if (arg == "--rays") {
        validateGPU();
        return 0;
    }
    if (test || smoke) {
        Probe probe;
        probe.verify();
    }
    Renderer renderer;
    bool science = arg == "--science";
    if (!arg.empty() && !test && !smoke && !science) {
        job(arg, renderer);
        return 0;
    }
    Panel ui(w);
    Settings target, current;
    if (arg.empty() || smoke) {
        current = target = filmCamera(.51f);
        current.look = target.look = current.pitch = target.pitch = 0;
    }
    double previewStart = -1;
    bool wasDown = false;
    if (science) {
        target.mode = 5;
        target.spin = .58f;
        target.inner = iscoRadius(target.spin);
        current = target;
        ui.openPlot();
    }
    std::filesystem::create_directories("outputs/screenshots");
    double last = glfwGetTime(), time = 0;
    int frames = 0;
    while (!glfwWindowShouldClose(w)) {
        glfwPollEvents();
        if (glfwGetKey(w, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            break;
        glm::ivec2 size;
        glfwGetFramebufferSize(w, &size.x, &size.y);
        if (size.x <= 0 || size.y <= 0) {
            glfwWaitEventsTimeout(.1);
            continue;
        }
        double now = glfwGetTime();
        float dt = std::min(.1, now - last);
        last = now;
        float aspect = float(size.x) / size.y;
        bool down = glfwGetKey(w, GLFW_KEY_F9) == GLFW_PRESS;
        if (down && !wasDown)
            previewStart = previewStart < 0 ? now : -1;
        wasDown = down;
        if (previewStart >= 0 && now - previewStart >= 18)
            previewStart = -1;
        if (previewStart >= 0) {
            float frame = std::min(431., (now - previewStart) * 24.);
            auto shot = filmCamera(frame / 431.f);
            auto image = renderer.draw(shot, {1920, 804}, frame * .245f);
            ui.preview(image, size);
            glfwSwapBuffers(w);
            continue;
        }
        ui.begin(target, renderer.stats, current.extent(aspect), time);
        moveCamera(target, current, dt, ui.reset);
        if (!current.paused)
            time += dt * current.speed * 9. / current.mass;
        auto internal = current.extent(aspect);
        auto texture = renderer.draw(current, internal, time);
        if (current.mode)
            ui.inspect(renderer, internal, current.mode);
        ui.draw(texture, size);
        if (ui.screenshot || ui.offline) {
            if (ui.offline) {
                Settings high = current;
                high.step = .01;
                high.budget = 8192;
                renderer.draw(high, {3840, 2160}, time, 4, true);
            }
            auto stamp = std::chrono::system_clock::now().time_since_epoch().count();
            renderer.png("outputs/screenshots/view-" + std::to_string(stamp) + ".png");
        }
        if (science && frames == 24)
            captureBackBuffer(size, ".deps/science.ppm");
        if (smoke && frames == 60)
            captureBackBuffer(size, ".deps/probe.ppm");
        glfwSwapBuffers(w);
        if (glGetError() != GL_NO_ERROR)
            throw std::runtime_error("GL frame error");
        ++frames;
        if (test && frames == 2)
            glfwSetWindowSize(w, 853, 477);
        if ((science && frames == 25) || (test && frames == 5) || (smoke && frames == 120))
            break;
    }
    if ((test && frames != 5) || (smoke && frames != 120))
        throw std::runtime_error("Test interrupted");
    std::cout << "Presented " << frames << " frames\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
