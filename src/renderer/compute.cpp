#include "renderer/compute.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
#include <vector>
#include <stdexcept>

namespace {
std::string readSource(const std::string& file, int depth = 0) {
    std::ifstream in(SHADER_DIR + file);
    if (!in || depth > 6)
        throw std::runtime_error("Cannot include " + file);
    std::string line, result;
    while (std::getline(in, line)) {
        if (line.rfind("#include ", 0) == 0)
            result += readSource(line.substr(9), depth + 1);
        else
            result += line + '\n';
    }
    return result;
}
} // namespace
Compute::Compute(const std::string& file) {
    auto src = readSource(file);
    const char* ptr = src.c_str();
    GLuint shader = glCreateShader(GL_COMPUTE_SHADER);
    glShaderSource(shader, 1, &ptr, nullptr);
    glCompileShader(shader);
    GLint ok, len;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &len);
    if (len > 1) {
        std::vector<char> msg(len);
        glGetShaderInfoLog(shader, len, nullptr, msg.data());
        std::cerr << file << ": " << msg.data() << '\n';
    }
    if (!ok) {
        glDeleteShader(shader);
        std::ofstream(".deps/failed.glsl") << src;
        throw std::runtime_error(file + " compile failed, expanded source in .deps/failed.glsl");
    }
    id = glCreateProgram();
    glAttachShader(id, shader);
    glLinkProgram(id);
    glDeleteShader(shader);
    glGetProgramiv(id, GL_LINK_STATUS, &ok);
    glGetProgramiv(id, GL_INFO_LOG_LENGTH, &len);
    if (len > 1) {
        std::vector<char> msg(len);
        glGetProgramInfoLog(id, len, nullptr, msg.data());
        std::cerr << file << ": " << msg.data() << '\n';
    }
    if (!ok) {
        glDeleteProgram(id);
        throw std::runtime_error(file + " link failed");
    }
}
void Compute::run(glm::ivec2 size) const {
    use();
    glDispatchCompute((size.x + 7) / 8, (size.y + 7) / 8, 1);
    glMemoryBarrier(GL_TEXTURE_FETCH_BARRIER_BIT | GL_TEXTURE_UPDATE_BARRIER_BIT |
                    GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_BUFFER_UPDATE_BARRIER_BIT);
}
// Input rows from the independent Python solver. Output is compared there.
void validateGPU() {
    Compute check("check.comp");
    std::vector<glm::vec4> data;
    glm::vec4 z;
    while (std::cin >> z.x >> z.y >> z.z >> z.w)
        data.push_back(z);
    if (data.empty())
        throw std::runtime_error("No ray inputs");
    GLuint buffer;
    glCreateBuffers(1, &buffer);
    const auto bytes = data.size() * sizeof(z);
    glNamedBufferData(buffer, bytes, data.data(), GL_DYNAMIC_READ);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, buffer);
    float h = .005f;
    if (auto p = std::getenv("EH_STEP"))
        h = std::stof(p);
    check.set("testStep", h);
    check.set("count", int(data.size()));
    check.run({int(data.size()), 1});
    glGetNamedBufferSubData(buffer, 0, bytes, data.data());
    glDeleteBuffers(1, &buffer);
    std::cout.precision(10);
    for (auto a : data)
        std::cout << "RAY " << a.x << " " << a.y << " " << a.z << " " << a.w << "\n";
}
