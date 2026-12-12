#include "renderer/cuda_backend.hpp"
#include <cstdlib>
#include "renderer/render.hpp"
#include <stdexcept>
#include <filesystem>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

Renderer::Renderer() {
    glCreateBuffers(1, &counter);
    glNamedBufferData(counter, 4, nullptr, GL_DYNAMIC_READ);
    glCreateQueries(GL_TIME_ELAPSED, 8, queries);
}
Renderer::~Renderer() {
#ifdef EVENT_CUDA
    cuda.reset();
#endif
    glDeleteTextures(4, tex);
    glDeleteBuffers(1, &counter);
    glDeleteQueries(8, queries);
}
void Renderer::resize(glm::ivec2 n) {
    if (size == n)
        return;
    size = n;
    previous.clear();
#ifdef EVENT_CUDA
    cuda.reset();
#endif
    glDeleteTextures(4, tex);
    glCreateTextures(GL_TEXTURE_2D, 4, tex);
    for (int i = 0; i < 4; i++) {
        GLenum format = i == 3 ? GL_RGBA8 : GL_RGBA32F;
        glTextureStorage2D(tex[i], i == 2 ? std::min(9, 1 + int(std::log2(std::min(n.x, n.y)))) : 1, format,
                           n.x, n.y);
        glTextureParameteri(tex[i], GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTextureParameteri(tex[i], GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTextureParameteri(tex[i], GL_TEXTURE_MIN_FILTER, i == 2 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
        glBindImageTexture(i, tex[i], 0, GL_FALSE, 0, GL_READ_WRITE, format);
    }
}
GLuint Renderer::draw(const Settings& s, glm::ivec2 n, float time, int samples, bool sync) {
    resize(n);
    auto query = queries[frame % 8];
    GLuint64 elapsed = 0;
    if (frame >= 8 && !sync) {
        GLint ready;
        glGetQueryObjectiv(query, GL_QUERY_RESULT_AVAILABLE, &ready);
        if (ready) {
            glGetQueryObjectui64v(query, GL_QUERY_RESULT, &elapsed);
            stats.gpu = elapsed * 1e-6;
        }
    }
    glBeginQuery(GL_TIME_ELAPSED, query);
    glBindTextures(0, 3, tex);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, counter);
    Frame camera(s);
    float spin = s.lens ? s.spin : 0;
    bool volume = s.volume && s.lens && s.disk && (s.mode == 0 || s.mode == 8);
    bool delayed = s.delay && s.lens;
    bool separated = volume || spin != 0 || delayed;
    auto& trace = separated ? kerr : schwarzschild;
    const bool film = s.film && s.mode == 0;
    shade.set("film", film);
    post.set("film", film);
    shade.set("volume", volume);
    shade.set("delay", delayed);
    shade.set("mu", camera.eye.z / s.distance);
    trace.set("delay", delayed);
    trace.set("volume", volume);
    if (volume) {
        trace.set("temperature", s.temp);
        trace.set("emission", s.emission);
        trace.set("detail", s.scale);
        trace.set("turbulence", s.turbulence);
        trace.set("rotation", s.rotation);
        trace.set("red", s.red);
        trace.set("shift", s.shift);
        trace.set("beam", s.beam);
        trace.set("time", time);
        trace.set("thickness", s.thickness);
        trace.set("opacity", s.opacity);
    }
    stats.cuda = std::getenv("EH_CUDA") != nullptr;
    float rin = std::max(s.inner, iscoRadius(spin));
    trace.set("spin", spin);
    shade.set("spin", spin);
    std::vector<float> key = {s.distance,      s.azimuth,     s.elevation,    s.look,
                              s.pitch,         s.roll,        s.fov,          s.step,
                              float(s.budget), s.inner,       s.outer,        float(s.disk),
                              float(s.higher), float(s.lens), float(delayed), s.spin};
    stats.cached = s.cache && !volume && key == previous && samples == 1;
    for (int i = 0; i < samples; i++) {
        if (!stats.cached) {
            GLuint zero = 0;
            glClearNamedBufferData(counter, GL_R32UI, GL_RED_INTEGER, GL_UNSIGNED_INT, &zero);
            trace.set("eye", camera.eye);
            trace.set("forward", camera.forward);
            trace.set("right", camera.right);
            trace.set("up", camera.up);
            int grid = int(std::sqrt(samples));
            trace.set("jitter", glm::vec3((i % grid + .5f) / grid - .5f, (i / grid + .5f) / grid - .5f, 0));
            trace.set("fov", std::tan(glm::radians(s.fov) * .5f));
            trace.set("h", s.step);
            trace.set("budget", s.budget);
            trace.set("rin", rin);
            trace.set("rout", s.outer);
            trace.set("lens", s.lens);
            trace.set("disk", s.disk);
            trace.set("higher", s.higher);
            if (stats.cuda) {
#ifdef EVENT_CUDA
                cuda.trace(s, n, {(i % grid + .5f) / grid - .5f, (i / grid + .5f) / grid - .5f, 0}, tex,
                           counter, time);
#else
                throw std::runtime_error("Rebuild with EVENT_CUDA=ON");
#endif
            } else
                trace.run(n);
        }
        shade.set("mode", s.mode);
        shade.set("stars", s.stars);
        shade.set("sampleIndex", i);
        shade.set("budget", s.budget);
        shade.set("time", time);
        shade.set("observer", s.distance);
        shade.set("inner", rin);
        shade.set("outer", s.outer);
        shade.set("temperature", s.temp);
        shade.set("emission", s.emission);
        shade.set("detail", s.scale);
        shade.set("turbulence", s.turbulence);
        shade.set("rotation", s.rotation);
        shade.set("red", s.red);
        shade.set("shift", s.shift);
        shade.set("beam", s.beam);
        shade.run(n);
    }
    previous = samples == 1 && !volume ? key : std::vector<float>{};
    if (s.mode == 0 && (film || s.bloom > 0))
        glGenerateTextureMipmap(tex[2]);
    post.set("exposure", s.exposure);
    post.set("mode", s.mode);
    post.set("tone", s.tone);
    post.set("bloom", s.bloom);
    post.set("aa", s.aa);
    post.run(n);
    glEndQuery(GL_TIME_ELAPSED);
    if (sync) {
        glGetQueryObjectui64v(query, GL_QUERY_RESULT, &elapsed);
        stats.gpu = elapsed * 1e-6;
    }
    if (s.mode || (!stats.cached && sync)) {
        GLuint misses;
        glGetNamedBufferSubData(counter, 0, 4, &misses);
        stats.unresolved = 100.f * misses / (n.x * n.y);
    }
    ++frame;
    if (glGetError() != GL_NO_ERROR)
        throw std::runtime_error("GL rendering error");
    return tex[3];
}
glm::vec4 Renderer::read(int index, int x, int y) const {
    glm::vec4 v;
    glGetTextureSubImage(tex[index], 0, x, y, 0, 1, 1, 1, GL_RGBA, GL_FLOAT, sizeof(v), &v.x);
    return v;
}
void Renderer::png(const std::string& path) const {
    std::vector<unsigned char> pixels(size.x * size.y * 4);
    glGetTextureImage(tex[3], 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.size(), pixels.data());
    std::filesystem::create_directories(std::filesystem::path(path).parent_path());
    stbi_flip_vertically_on_write(1);
    if (!stbi_write_png(path.c_str(), size.x, size.y, 4, pixels.data(), 4 * size.x))
        throw std::runtime_error("Cannot write " + path);
}

// FFmpeg consumes bottom-up RGBA frames, with vflip in the output graph.
void Renderer::streamFrame() const {
    std::vector<unsigned char> rgba(size_t(size.x) * size.y * 4);
    glGetTextureImage(tex[3], 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.size(), rgba.data());
    if (glGetError() != GL_NO_ERROR || std::fwrite(rgba.data(), 1, rgba.size(), stdout) != rgba.size())
        throw std::runtime_error("Film frame transfer failed");
}
