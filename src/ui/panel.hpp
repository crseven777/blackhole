#pragma once
#include "core/window.hpp"
#include "ui/export.hpp"
#include "renderer/render.hpp"
class Panel {
    bool visible = true, plot = false;
    std::string message, inspection;
    ExportTask exporter;
    int videoSize = 1, videoFps = 24, videoLength = 8, videoAA = 0, videoMotion = 0;
    float animationTime = 0;
    float impact = 5.21f;
    bool horizon = true, sphere = true, isco = true;
    void trajectory(float spin);
    void controls(Settings&, const Stats&, glm::ivec2);

  public:
    bool screenshot = false, offline = false, reset = false;
    explicit Panel(GLFWwindow*);
    Panel(const Panel&) = delete;
    Panel& operator=(const Panel&) = delete;
    ~Panel();
    void begin(Settings&, const Stats&, glm::ivec2, float);
    void openPlot() { plot = true; }
    void inspect(const Renderer&, glm::ivec2, int mode);
    void preview(GLuint texture, glm::ivec2 extent);
    void draw(GLuint texture, glm::ivec2 extent);
};
