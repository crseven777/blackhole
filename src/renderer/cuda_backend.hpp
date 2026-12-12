#pragma once
#include "core/state.hpp"
#ifdef EVENT_CUDA
class CudaBackend {
    struct Storage;
    Storage* storage = nullptr;

  public:
    CudaBackend() = default;
    CudaBackend(const CudaBackend&) = delete;
    CudaBackend& operator=(const CudaBackend&) = delete;
    ~CudaBackend();
    void reset();
    void trace(const Settings&, glm::ivec2, glm::vec3, unsigned* tex, unsigned counter, float time);
};
#endif
