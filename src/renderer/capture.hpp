#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <fstream>
#include <vector>

// Smoke-test evidence only. The interactive loop never reads the frame back.
inline void captureBackBuffer(glm::ivec2 size, const char* path) {
    std::ofstream file;
    file.exceptions(std::ios::failbit | std::ios::badbit);
    file.open(path, std::ios::binary);
    const int stride = size.x * 3;
    std::vector<unsigned char> data(stride * size.y);
    GLint alignment;
    glGetIntegerv(GL_PACK_ALIGNMENT, &alignment);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, size.x, size.y, GL_RGB, GL_UNSIGNED_BYTE, data.data());
    glPixelStorei(GL_PACK_ALIGNMENT, alignment);
    file << "P6\n" << size.x << ' ' << size.y << "\n255\n";
    for (int y = size.y - 1; y >= 0; --y)
        file.write(reinterpret_cast<const char*>(data.data() + stride * y), stride);
    file.close();
}
