#include "physics/trajectory.hpp"
#include <filesystem>
#include <cstdio>
#include "ui/panel.hpp"
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <stdexcept>

Panel::Panel(GLFWwindow* window) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    const char* font = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
    if (std::filesystem::exists(font))
        ImGui::GetIO().Fonts->AddFontFromFileTTF(font, 16);
    ImGui::StyleColorsDark();
    auto& style = ImGui::GetStyle();
    style.WindowRounding = 10;
    style.WindowPadding = {20, 20};
    style.ItemSpacing = {8, 8};
    style.FramePadding = {8, 5};
    style.FrameRounding = 6;
    style.Colors[ImGuiCol_WindowBg] = {.052, .061, .082, .94};
    for (auto i : {ImGuiCol_Button, ImGuiCol_Header, ImGuiCol_FrameBg, ImGuiCol_ScrollbarBg})
        style.Colors[i] = {.12, .145, .18, .9};
    for (auto i : {ImGuiCol_CheckMark, ImGuiCol_SliderGrab, ImGuiCol_SliderGrabActive})
        style.Colors[i] = {1, .65, .32, 1};
    style.Colors[ImGuiCol_SliderGrab] = {.54, .31, .14, 1};
    style.Colors[ImGuiCol_SliderGrabActive] = {.73, .39, .18, 1};
    if (!ImGui_ImplGlfw_InitForOpenGL(window, true)) {
        ImGui::DestroyContext();
        throw std::runtime_error("ImGui GLFW init");
    }
    if (!ImGui_ImplOpenGL3_Init("#version 450 core")) {
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        throw std::runtime_error("ImGui GL init");
    }
}
Panel::~Panel() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}
namespace ui = ImGui;
namespace {
const ImVec4 gold{1, .69, .37, 1}, cyan{.42, .83, .95, 1};
bool slider(const char* name, float& x, float low, float high, const char* fmt = "%.2f") {
    return ui::SliderFloat(name, &x, low, high, fmt, ImGuiSliderFlags_AlwaysClamp);
}
} // namespace
void Panel::trajectory(float spin) {
    ui::SetNextWindowPos({18, 18}, ImGuiCond_FirstUseEver);
    ui::SetNextWindowSize({375, 555}, ImGuiCond_FirstUseEver);
    if (ui::Begin("Equatorial orbit   /   M = 1", &plot)) {
        int sign = impact < 0 ? -1 : 1;
        double critical = criticalL(spin, sign);
        ui::TextDisabled("a/M %+.3f    Critical Lz/E %+.5f", spin, critical);
        slider("Lz / E", impact, -12, 12, "%.6f");
        if (ui::Button("Capture"))
            impact = critical - sign * .0001;
        ui::SameLine();
        if (ui::Button("Escape"))
            impact = critical + sign * .0001;
        ui::SameLine();
        if (ui::Button("Reverse"))
            impact = -impact;
        Trajectory path(impact, .005, 65536, spin);
        auto draw = ui::GetWindowDrawList();
        auto origin = ui::GetCursorScreenPos();
        float w = std::max(80.f, ui::GetContentRegionAvail().x);
        float k = w / 24;
        ImVec2 center(origin.x + w / 2, origin.y + w / 2);
        draw->PushClipRect(origin, {origin.x + w, origin.y + w}, true);
        draw->AddRectFilled(origin, {origin.x + w, origin.y + w}, IM_COL32(6, 9, 15, 255));
        if (horizon)
            draw->AddCircle(center, (1 + std::sqrt(1 - spin * spin)) * k, IM_COL32(210, 210, 210, 255), 96);
        if (sphere)
            draw->AddCircle(center, photonRadius(spin, sign) * k, IM_COL32(245, 151, 72, 255), 96);
        if (isco)
            draw->AddCircle(center, iscoRadius(spin) * k, IM_COL32(89, 120, 164, 255), 96);
        for (auto v : path.points)
            draw->PathLineTo({center.x + float(v.x) * k, center.y - float(v.y) * k});
        draw->PathStroke(IM_COL32(115, 225, 250, 255), 0, 1.6);
        draw->PopClipRect();
        ui::Dummy({w, w});
        ui::Text("%s   |   peak residual %.2e", path.status, path.error);
    }
    ui::End();
}
void Panel::controls(Settings& s, const Stats& stats, glm::ivec2 n) {
    float height = ui::GetIO().DisplaySize.y;
    ui::SetNextWindowPos({ui::GetIO().DisplaySize.x - 16, 16}, ImGuiCond_Always, {1, 0});
    ui::SetNextWindowSize({334, std::max(150.f, height - 32)});
    ui::Begin("Controls", nullptr,
              ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove);
    ui::TextColored(gold, "EVENT HORIZON");
    ui::SameLine(206);
    ui::TextDisabled("H   Hide");
    ui::TextDisabled("%s   /   %s", s.spin != 0 && s.lens ? "Kerr" : "Schwarzschild",
                     stats.cuda ? "CUDA" : "GLSL");
    ui::TextDisabled("F9    Preview film camera");
    float fps = ui::GetIO().Framerate;
    ui::TextColored(cyan, "%.1f FPS    %.2f ms    GPU %.2f ms", fps, 1000 / fps, stats.gpu);
    ui::Text("%d x %d    %s", n.x, n.y, stats.cached ? "Cached rays" : "Direct integration");
    if ((s.spin != 0 || s.delay || s.volume) && s.lens)
        ui::TextDisabled("Mino step scale %.3f   limit %d", std::min(s.step, .035f), s.budget);
    else
        ui::TextDisabled("h %.4f rad    limit %d", s.step, s.budget);
    ui::Separator();
    ui::SetNextItemWidth(-1);
    ui::Combo("##Mode", &s.mode,
              "Cinema\0Lensed grid\0Ray classification\0Step count\0Frequency shift\0Disk "
              "intersections\0Invariant residual\0Impact parameter\0Opacity\0");
    if (s.mode == 8) {
        s.volume = true;
        s.disk = true;
        s.lens = true;
    }
    if (s.volume && s.mode != 0 && s.mode != 8)
        ui::TextDisabled("Science view uses thin disk");
    if (s.mode) {
        ui::TextColored(cyan, "Unresolved   %.5f %%", stats.unresolved);
        const char* legend[] = {"",
                                "10 deg spacing",
                                "Blue escape / Orange disk / Black capture",
                                "Blue 0 / Red step limit",
                                "Blue 0.4 / Cyan 1 / Red 1.6",
                                "Gold direct / Cyan second / Pink higher",
                                "Blue 2^-28 / Red 2^-10",
                                "Blue 0 / Red 12 M",
                                "Blue transparent / Red opaque"};
        ui::TextWrapped("%s", legend[s.mode]);
        ui::TextDisabled("Click image to inspect a ray");
        if (!inspection.empty())
            ui::TextWrapped("%s", inspection.c_str());
        ui::Checkbox("Orbit analysis", &plot);
        ui::Checkbox("Horizon", &horizon);
        ui::SameLine();
        ui::Checkbox("Photon", &sphere);
        ui::SameLine();
        ui::Checkbox("ISCO", &isco);
    }
    if (!s.lens || !s.red || !s.shift || !s.beam || !s.higher)
        ui::TextColored(gold, "Nonphysical comparison");
    ui::PushItemWidth(161);
    if (ui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (ui::Button("Side")) {
            s.elevation = 2;
            s.fly = false;
        }
        ui::SameLine();
        if (ui::Button("Oblique")) {
            s.elevation = 35;
            s.fly = false;
        }
        ui::SameLine();
        if (ui::Button("Top")) {
            s.elevation = 89.9;
            s.fly = false;
        }
        ui::SameLine();
        if (ui::Button("Reset"))
            reset = true;
        slider("Distance", s.distance, 4, 180, "%.1f M");
        slider("Elevation", s.elevation, -89.9, 89.9, "%.1f deg");
        slider("FOV", s.fov, 5, 110, "%.1f deg");
        slider("Roll", s.roll, -90, 90, "%.1f deg");
        ui::Checkbox("Free flight", &s.fly);
        ui::SameLine();
        ui::Checkbox("Auto orbit", &s.automatic);
        if (slider("Spin a/M", s.spin, -.998, .998, "%.3f")) {
            s.inner = iscoRadius(s.spin);
            s.outer = std::max(s.outer, s.inner + .5f);
        }
        if (ui::Button("Zero spin")) {
            s.spin = 0;
            s.inner = 6;
        }
        ui::SameLine();
        ui::TextDisabled("ISCO %.3f M", iscoRadius(s.spin));
        slider("Mass", s.mass, .1, 100, "%.1f M0");
        ui::TextDisabled("R = %.1f GM0/c^2", s.mass * s.distance);
    }
    if (ui::CollapsingHeader("Disk and radiation")) {
        ui::Checkbox("Disk", &s.disk);
        ui::SameLine();
        ui::Checkbox("Stars", &s.stars);
        slider("Inner", s.inner, iscoRadius(s.spin), 40, "%.2f M");
        s.outer = std::max(s.outer, s.inner + .1f);
        slider("Outer", s.outer, s.inner + .1f, 80, "%.2f M");
        slider("Temperature", s.temp, 1000, 18000, "%.0f K");
        slider("Emission", s.emission, 0, 10);
        slider("Texture", s.scale, .1, 6);
        slider("Turbulence", s.turbulence, 0, 1);
        slider("Rotation", s.rotation, -3, 3);
        slider("Clock", s.speed, 0, 8);
        ui::Checkbox("Gravitational lensing", &s.lens);
        ui::Checkbox("Gravitational redshift", &s.red);
        ui::Checkbox("Doppler shift", &s.shift);
        ui::Checkbox("Doppler beaming", &s.beam);
        ui::Checkbox("Higher-order images", &s.higher);
        ui::Checkbox("Light travel time", &s.delay);
        if (ui::Checkbox("Volume transfer", &s.volume)) {
            if (s.volume) {
                s.disk = s.lens = true;
                s.mode = 0;
            } else if (s.mode == 8)
                s.mode = 0;
        }
        if (s.volume) {
            slider("H / R", s.thickness, .01, .2, "%.3f");
            slider("Opacity", s.opacity, 0, 5);
        }
    }
    if (ui::CollapsingHeader("Rendering")) {
        ui::Checkbox("Film print", &s.film);
        ui::Combo("Quality", &s.quality, "Performance\0Balanced\0High\0Ultra\0Offline\0");
        slider("Scale", s.resolution, .25, 1.5);
        slider("Step", s.step, .002, .1, "%.4f");
        ui::SliderInt("Budget", &s.budget, 1, 8192, "%d", ImGuiSliderFlags_AlwaysClamp);
        slider("Bloom", s.bloom, 0, .6);
        slider("Exposure", s.exposure, .02, 5);
        ui::Combo("Tone map", &s.tone, "ACES fit\0Reinhard\0Exponential\0");
        ui::Checkbox("Edge AA", &s.aa);
        ui::SameLine();
        ui::Checkbox("Ray cache", &s.cache);
    }
    if (ui::CollapsingHeader("Video export")) {
        const char* sizes[] = {"1280x720", "1920x1080", "2560x1072", "3840x1608", "3840x2160"};
        const char* paths[] = {"fixed", "orbit", "approach"};
        ui::Combo("Frame size", &videoSize, sizes, 5);
        ui::Combo("Motion", &videoMotion, paths, 3);
        ui::SliderInt("FPS", &videoFps, 12, 60, "%d", ImGuiSliderFlags_AlwaysClamp);
        ui::SliderInt("Seconds", &videoLength, 1, 120, "%d", ImGuiSliderFlags_AlwaysClamp);
        ui::Combo("Samples", &videoAA,
                  "1 spp\0"
                  "4 spp\0"
                  "9 spp\0"
                  "16 spp\0");
        if (exporter.busy()) {
            ui::ProgressBar(exporter.fraction);
            if (ui::Button("Cancel export"))
                exporter.cancel();
        } else if (ui::Button("Export MP4")) {
            exporter.start(s, animationTime, sizes[videoSize], videoFps, videoLength,
                           (videoAA + 1) * (videoAA + 1), paths[videoMotion]);
        }
        ui::TextWrapped("%s", exporter.status.c_str());
    }
    ui::PopItemWidth();
    ui::Separator();
    if (ui::Button(s.paused ? "Play" : "Pause"))
        s.paused = !s.paused;
    ui::SameLine();
    if (ui::Button("PNG"))
        screenshot = true;
    ui::SameLine();
    if (ui::Button("4K  4 spp"))
        offline = true;
    if (ui::Button("Save preset"))
        message = s.save("outputs/session.txt") ? "Saved" : "Save failed";
    ui::SameLine();
    if (ui::Button("Load preset"))
        message = s.load("outputs/session.txt") ? "Loaded" : "Invalid preset";
    ui::TextDisabled("%s", message.c_str());
    ui::End();
}
void Panel::begin(Settings& s, const Stats& stats, glm::ivec2 n, float time) {
    animationTime = time;
    exporter.poll();
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ui::NewFrame();
    reset = screenshot = offline = false;
    if (!ui::GetIO().WantTextInput) {
        if (ui::IsKeyPressed(ImGuiKey_H, false))
            visible = !visible;
        if (ui::IsKeyPressed(ImGuiKey_Space, false))
            s.paused = !s.paused;
        if (ui::IsKeyPressed(ImGuiKey_F12, false))
            screenshot = true;
        if (ui::IsKeyPressed(ImGuiKey_R, false))
            reset = true;
        if (ui::IsKeyPressed(ImGuiKey_F, false))
            s.fly = !s.fly;
    }
    if (visible) {
        controls(s, stats, n);
        if (plot && s.mode)
            trajectory(s.spin);
    }
    if (screenshot || offline)
        message = "PNG in outputs/screenshots";
}
void Panel::draw(GLuint texture, glm::ivec2 extent) {
    ui::GetBackgroundDrawList()->AddImage(texture, {0, 0}, ui::GetIO().DisplaySize, {0, 1}, {1, 0});
    ui::Render();
    glViewport(0, 0, extent.x, extent.y);
    ImGui_ImplOpenGL3_RenderDrawData(ui::GetDrawData());
}

void Panel::inspect(const Renderer& renderer, glm::ivec2 n, int mode) {
    const auto& io = ui::GetIO();
    if (!visible || io.WantCaptureMouse || !ui::IsMouseClicked(0))
        return;
    int x = int(io.MousePos.x * n.x / io.DisplaySize.x);
    int y = n.y - 1 - int(io.MousePos.y * n.y / io.DisplaySize.y);
    if (x < 0 || x >= n.x || y < 0 || y >= n.y)
        return;
    auto z = renderer.read(0, x, y), a = renderer.read(1, x, y);
    char text[256];
    if (mode == 8)
        std::snprintf(text, sizeof(text), "Transmission %.6f  /  opacity %.6f", a.w, 1 - a.w);
    else if (z.w >= 3)
        std::snprintf(text, sizeof(text), "Disk #%d   r = %.4f M   Lz/E = %.4f   %d steps   error %.2e",
                      int(z.w) - 2, glm::length(glm::vec2(z)), z.z, int(a.x), a.y);
    else
        std::snprintf(text, sizeof(text), "%s   b = %.5f M   %d steps   error %.2e",
                      z.w == 1   ? "Capture"
                      : z.w == 2 ? "Escape"
                                 : "Unresolved",
                      a.z, int(a.x), a.y);
    inspection = text;
}

void Panel::preview(GLuint texture, glm::ivec2 extent) {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ui::NewFrame();
    auto size = ui::GetIO().DisplaySize;
    float scale = std::min(size.x / 3840.f, size.y / 1608.f);
    ImVec2 pad((size.x - scale * 3840) * .5f, (size.y - scale * 1608) * .5f);
    ui::GetBackgroundDrawList()->AddImage(texture, pad, {size.x - pad.x, size.y - pad.y}, {0, 1}, {1, 0});
    ui::Render();
    glViewport(0, 0, extent.x, extent.y);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ui::GetDrawData());
}
