#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <string>
class Compute {
  public:
    GLuint id;
    explicit Compute(const std::string& file);
    ~Compute() { glDeleteProgram(id); }
    Compute(const Compute&) = delete;
    Compute& operator=(const Compute&) = delete;
    void use() const { glUseProgram(id); }
    void set(const char* key, int v) const { glProgramUniform1i(id, glGetUniformLocation(id, key), v); }
    void set(const char* key, float v) const { glProgramUniform1f(id, glGetUniformLocation(id, key), v); }
    void set(const char* key, glm::vec3 v) const {
        glProgramUniform3fv(id, glGetUniformLocation(id, key), 1, &v.x);
    }
    void run(glm::ivec2 size) const;
};
void validateGPU();
