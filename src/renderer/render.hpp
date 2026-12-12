#pragma once
#include "renderer/compute.hpp"
#include "renderer/cuda_backend.hpp"
#include "core/state.hpp"
#include <vector>

class Renderer {
    Compute schwarzschild{"geodesic.comp"}, kerr{"kerr.comp"}, shade{"shade.comp"}, post{"post.comp"};
    GLuint tex[4]{}, counter = 0, queries[8]{};
#ifdef EVENT_CUDA
    CudaBackend cuda;
#endif
    unsigned frame = 0;
    glm::ivec2 size{0};
    std::vector<float> previous;
    void resize(glm::ivec2);

  public:
    Stats stats;
    Renderer();
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;
    GLuint draw(const Settings&, glm::ivec2, float time, int samples = 1, bool sync = false);
    void streamFrame() const;
    void png(const std::string&) const;
    glm::vec4 read(int index, int x, int y) const;
};
