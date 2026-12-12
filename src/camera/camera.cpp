#include "core/state.hpp"
#include <fstream>
#include <iomanip>
#include <glm/gtc/matrix_transform.hpp>

Frame::Frame(const Settings& s) {
    float a = glm::radians(s.azimuth), e = glm::radians(s.elevation);
    glm::vec3 radial(cos(e) * cos(a), cos(e) * sin(a), sin(e));
    eye = radial * s.distance;
    glm::vec3 east(-sin(a), cos(a), 0), north = glm::cross(radial, east);
    float yaw = glm::radians(s.look), tilt = glm::radians(s.pitch), roll = glm::radians(s.roll);
    forward = (-radial * std::cos(yaw) + east * std::sin(yaw)) * std::cos(tilt) + north * std::sin(tilt);
    right = glm::normalize(glm::cross(forward, north));
    up = glm::cross(right, forward);
    right = right * std::cos(roll) - up * std::sin(roll);
    up = glm::cross(right, forward);
}

namespace {
template <class S, class Func> void fields(S& s, Func f) {
#define FIELD(n, lo, hi) f(#n, s.n, lo, hi)
    FIELD(mass, .1, 100);
    FIELD(distance, 4, 300);
    FIELD(elevation, -90, 90);
    FIELD(azimuth, -1e8, 1e8);
    FIELD(fov, 5, 120);
    FIELD(roll, -180, 180);
    FIELD(look, -1e8, 1e8);
    FIELD(pitch, -89, 89);
    FIELD(inner, 1, 45);
    FIELD(outer, 6, 80);
    FIELD(temp, 1000, 20000);
    FIELD(emission, 0, 30);
    FIELD(scale, .1, 6);
    FIELD(turbulence, 0, 1);
    FIELD(rotation, -5, 5);
    FIELD(speed, 0, 10);
    FIELD(step, .002, .12);
    FIELD(bloom, 0, 2);
    FIELD(exposure, .02, 12);
    FIELD(resolution, .25, 1.5);
    FIELD(spin, -.998, .998);
    FIELD(thickness, .01, .3);
    FIELD(quality, 0, 4);
    FIELD(budget, 1, 8192);
    FIELD(mode, 0, 8);
    FIELD(tone, 0, 2);
    FIELD(disk, 0, 1);
    FIELD(lens, 0, 1);
    FIELD(red, 0, 1);
    FIELD(shift, 0, 1);
    FIELD(beam, 0, 1);
    FIELD(higher, 0, 1);
    FIELD(stars, 0, 1);
    FIELD(aa, 0, 1);
    FIELD(cache, 0, 1);
    FIELD(fly, 0, 1);
    FIELD(automatic, 0, 1);
    FIELD(paused, 0, 1);
    FIELD(volume, 0, 1);
#undef FIELD
}
} // namespace
bool Settings::save(const std::string& path) const {
    std::ofstream out(path);
    out << std::setprecision(9);
    fields(*this, [&](auto key, auto v, double, double) { out << key << " " << v << "\n"; });
    out << "film " << film << "\ndelay " << delay << "\nopacity " << opacity << "\n";
    return bool(out.flush());
}
bool Settings::load(const std::string& path) {
    Settings next;
    std::ifstream in(path);
    bool ok = true;
    fields(next, [&](auto key, auto& v, double lo, double hi) {
        std::string name;
        if (!(in >> name >> v) || name != key || !std::isfinite(double(v)) || v < lo - 1e-6 || v > hi + 1e-6)
            ok = false;
    });
    if (!ok || next.inner >= next.outer || next.inner + 1e-4f < iscoRadius(next.spin))
        return false;
    // Presets written before the film pass ended at "volume".
    std::string label;
    if (in >> label) {
        if (label != "film" || !(in >> next.film))
            return false;
    }
    if (in >> label) {
        if (label != "delay" || !(in >> next.delay >> label >> next.opacity) || label != "opacity" ||
            !std::isfinite(next.opacity) || next.opacity < 0 || next.opacity > 5)
            return false;
    }
    *this = next;
    return true;
}

#include <imgui.h>
#include "camera/control.hpp"
void moveCamera(Settings& s, Settings& current, float dt, bool reset) {
    const auto& io = ImGui::GetIO();
    if (reset) {
        Settings d;
        s.distance = d.distance;
        s.azimuth = d.azimuth;
        s.elevation = d.elevation;
        s.roll = d.roll;
        s.look = s.pitch = 0;
        s.fov = d.fov;
        s.automatic = s.fly = false;
    }
    if (!io.WantCaptureMouse) {
        if (ImGui::IsMouseDown(0)) {
            if (s.fly) {
                s.look += io.MouseDelta.x * .2f;
                s.pitch -= io.MouseDelta.y * .2f;
            } else {
                s.azimuth -= io.MouseDelta.x * .2f;
                s.elevation += io.MouseDelta.y * .2f;
            }
        }
        s.fov = glm::clamp(s.fov * std::exp(-io.MouseWheel * .08f), 5.f, 110.f);
    }
    s.pitch = glm::clamp(s.pitch, -89.f, 89.f);
    s.elevation = glm::clamp(s.elevation, -89.9f, 89.9f);
    if (!s.fly)
        s.look = s.pitch = 0;
    if (s.automatic)
        s.azimuth += dt * 6;
    if (!io.WantCaptureKeyboard) {
        auto axis = [](ImGuiKey pos, ImGuiKey neg) {
            return float(ImGui::IsKeyDown(pos)) - float(ImGui::IsKeyDown(neg));
        };
        float x = axis(ImGuiKey_D, ImGuiKey_A), y = axis(ImGuiKey_W, ImGuiKey_S),
              z = axis(ImGuiKey_E, ImGuiKey_Q);
        float step = dt * (io.KeyShift ? 32 : 9);
        if (s.fly && (x || y || z)) {
            Frame f(s);
            glm::vec3 p = f.eye + step * (f.right * x + f.forward * y + f.up * z);
            s.distance = glm::length(p);
            s.elevation = glm::degrees(std::asin(glm::clamp(p.z / s.distance, -1.f, 1.f)));
            s.azimuth += std::remainder(glm::degrees(std::atan2(p.y, p.x)) - s.azimuth, 360.f);
            Settings base = s;
            base.look = base.pitch = base.roll = 0;
            Frame basis(base);
            s.look += std::remainder(glm::degrees(std::atan2(glm::dot(f.forward, basis.right),
                                                             glm::dot(f.forward, basis.forward))) -
                                         s.look,
                                     360.f);
            s.pitch = glm::clamp(
                glm::degrees(std::asin(glm::clamp(glm::dot(f.forward, basis.up), -1.f, 1.f))), -89.f, 89.f);
        } else if (!s.fly) {
            s.distance -= step * y;
            s.azimuth += step * x * 3;
            s.elevation += step * z;
        }
    }
    s.elevation = glm::clamp(s.elevation, -89.9f, 89.9f);
    s.distance = glm::clamp(s.distance, 4.f, 300.f);
    Settings next = s;
    for (auto m : {&Settings::distance, &Settings::azimuth, &Settings::elevation, &Settings::roll,
                   &Settings::look, &Settings::pitch, &Settings::fov}) {
        float diff = s.*m - current.*m;
        if (std::abs(diff) > .001f)
            next.*m = s.*m - diff * std::exp(-16 * dt);
    }
    current = next;
}
