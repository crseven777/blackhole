#include "renderer/probe.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {
constexpr auto path = SHADER_DIR "probe.comp";
void check(GLuint obj, bool shader) {
    GLint ok, length;
    auto query = shader ? glGetShaderiv : glGetProgramiv;
    query(obj, shader ? GL_COMPILE_STATUS : GL_LINK_STATUS, &ok);
    query(obj, GL_INFO_LOG_LENGTH, &length);
    if (length > 1) {
        std::vector<char> log(length);
        (shader ? glGetShaderInfoLog : glGetProgramInfoLog)(obj, length, nullptr, log.data());
        std::cerr << path << (shader ? " compile: " : " link: ") << log.data() << '\n';
    }
    if (!ok)
        throw std::runtime_error(std::string("Shader failure: ") + path);
}
} // namespace

Probe::Probe() {
    std::ifstream input(path);
    if (!input)
        throw std::runtime_error(std::string("Missing shader: ") + path);
    std::string source(std::istreambuf_iterator<char>(input), {});
    const char* ptr = source.c_str();
    GLuint shader = glCreateShader(GL_COMPUTE_SHADER);
    program = glCreateProgram();
    try {
        glShaderSource(shader, 1, &ptr, nullptr);
        glCompileShader(shader);
        check(shader, true);
        glAttachShader(program, shader);
        glLinkProgram(program);
        check(program, false);
    } catch (...) {
        glDeleteShader(shader);
        glDeleteProgram(program);
        throw;
    }
    glDeleteShader(shader);
}

Probe::~Probe() {
    glDeleteTextures(1, &texture);
    glDeleteProgram(program);
}

GLuint Probe::dispatch(glm::ivec2 extent, float phase) {
    if (extent != size) {
        glDeleteTextures(1, &texture);
        glCreateTextures(GL_TEXTURE_2D, 1, &texture);
        size = extent;
        glTextureStorage2D(texture, 1, GL_RGBA32F, size.x, size.y);
        glTextureParameteri(texture, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTextureParameteri(texture, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }
    glUseProgram(program);
    glUniform1f(0, phase);
    glBindImageTexture(0, texture, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
    glDispatchCompute((size.x + 7) / 8, (size.y + 7) / 8, 1);
    glMemoryBarrier(GL_TEXTURE_FETCH_BARRIER_BIT | GL_TEXTURE_UPDATE_BARRIER_BIT);
    glUseProgram(0);
    return texture;
}

void Probe::verify() {
    dispatch({67, 39}, -1);
    std::vector<glm::vec4> pixels(size.x * size.y);
    glGetTextureImage(texture, 0, GL_RGBA, GL_FLOAT, pixels.size() * sizeof(glm::vec4), pixels.data());
    for (int y = 0; y < size.y; ++y)
        for (int x = 0; x < size.x; ++x) {
            const int i = y * size.x + x;
            if (pixels[i] != glm::vec4(x, y, i, 1))
                throw std::runtime_error("Compute mismatch at pixel " + std::to_string(i));
        }
    if (glGetError() != GL_NO_ERROR)
        throw std::runtime_error("Compute GL error");
    std::cout << "PASS: " << pixels.size() << " RGBA32F pixels, 8x8 workgroups\n";
}
