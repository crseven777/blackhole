#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>

class Probe {
    GLuint program = 0, texture = 0;
    glm::ivec2 size{0};

  public:
    Probe();
    ~Probe();
    Probe(const Probe&) = delete;
    Probe& operator=(const Probe&) = delete;
    GLuint dispatch(glm::ivec2 extent, float phase);
    void verify();
};
