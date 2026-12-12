#include "renderer/cuda_backend.hpp"
#include <cuda_runtime.h>
#include <glad/gl.h>
#include <stdexcept>
#include <string>

// The interop ABI takes OpenGL integer names. Avoid a second competing GL
// loader via cuda_gl_interop.h on installations with only GLAD headers.
extern "C" cudaError_t cudaGraphicsGLRegisterImage(cudaGraphicsResource**, GLuint, GLenum, unsigned);
namespace {
void checked(cudaError_t status) {
    if (status != cudaSuccess)
        throw std::runtime_error(std::string("CUDA: ") + cudaGetErrorString(status));
}
using glm::vec2;
using glm::vec3;
using glm::vec4;
#define FN __device__ __forceinline__
#define ATAN2 atan2f
#include "../../shaders/transport.glsl"
#undef ATAN2
#undef FN

struct Parameters {
    float3 eye, forward, right, up;
    float jx, jy, fov, h, inner, outer;
    int budget, width, height;
    bool disk, higher, lens;
    Options options;
};
__device__ float dot3(float3 a, float3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
__device__ float3 add(float3 a, float3 b, float t) {
    return make_float3(a.x + t * b.x, a.y + t * b.y, a.z + t * b.z);
}
__device__ float3 scale(float3 a, float t) { return make_float3(t * a.x, t * a.y, t * a.z); }
__device__ float force(float u, float m) { return u * (3 * m * u - 1); }
__device__ float2 advance(float2 y, float h, float m) {
    float u = y.x, v = y.y;
    float a = force(u, m);
    float k = v + .5f * h * a, b = force(u + .5f * h * v, m);
    float l = v + .5f * h * b, c = force(u + .5f * h * k, m);
    float n = v + h * c, d = force(u + h * l, m);
    return make_float2(u + h / 6 * (v + 2 * (k + l) + n), v + h / 6 * (a + 2 * (b + c) + d));
}
template <bool separated> __global__ void rays(Parameters p, float4* hit, float4* info, unsigned* misses) {
    int x = blockIdx.x * blockDim.x + threadIdx.x, y = blockIdx.y * blockDim.y + threadIdx.y;
    if (x >= p.width || y >= p.height)
        return;
    int index = y * p.width + x;
    float xx = (2 * (x + .5f + p.jx) - p.width) * p.fov / p.height;
    float yy = (2 * (y + .5f + p.jy) - p.height) * p.fov / p.height;
    float3 d = add(add(p.forward, p.right, xx), p.up, yy);
    d = scale(d, rsqrtf(dot3(d, d)));
    if constexpr (separated) {
        Pixel ray = transport(vec3(p.eye.x, p.eye.y, p.eye.z), vec3(d.x, d.y, d.z), p.options);
        if (ray.hit.w == 0)
            atomicAdd(misses, 1u);
        hit[index] = make_float4(ray.hit.x, ray.hit.y, ray.hit.z, ray.hit.w);
        info[index] = make_float4(ray.info.x, ray.info.y, ray.info.z, ray.info.w);
        return;
    }
    float R = sqrtf(dot3(p.eye, p.eye));
    float3 er = scale(p.eye, 1 / R);
    float ca = -dot3(d, er);
    float3 t = add(d, er, ca);
    float sa = sqrtf(dot3(t, t)), m = p.lens ? 1 : 0;
    t = scale(t, 1 / fmaxf(sa, 1e-7f));
    float b = R * sa * rsqrtf(1 - 2 * m / R), h = fminf(p.h, .025f * b);
    float next = 1e10f, phi = 0, err = 0, r = 0;
    constexpr float pi = 3.14159265359f;
    if (p.disk && fabsf(er.z) + fabsf(t.z) > 1e-7f) {
        next = atan2f(-er.z, t.z);
        if (next <= 1e-6f)
            next += pi;
    }
    int order = 0, kind = b < 1e-7f ? (ca > 0 ? 1 : 2) : 0, i = 0;
    float2 state = make_float2(1 / R, ca / fmaxf(b, 1e-7f));
    while (!kind && i < p.budget) {
        float start = i * h;
        phi = (++i) * h;
        float2 end = advance(state, h, m);
        if (phi >= next) {
            float u = advance(state, next - start, m).x;
            if (u <= 1 / p.inner && u >= 1 / p.outer) {
                phi = next;
                r = 1 / u;
                kind = 3 + order;
                break;
            }
            next += p.higher ? pi : 1e10f;
            order++;
        }
        if (end.x <= 0 || end.x >= .5f) {
            kind = end.x <= 0 ? 2 : 1;
            float lo = 0, hi = h;
            for (int j = 0; j < 15; ++j) {
                float mid = .5f * (lo + hi), u = advance(state, mid, m).x;
                if (kind == 1 ? u >= .5f : u <= 0)
                    hi = mid;
                else
                    lo = mid;
            }
            phi = start + .5f * (lo + hi);
            end = advance(state, phi - start, m);
        }
        err = fmaxf(err, fabsf(b * b * (end.y * end.y + end.x * end.x * (1 - 2 * m * end.x)) - 1));
        state = end;
    }
    if (!kind)
        atomicAdd(misses, 1u);
    float3 pos = add(scale(er, cosf(phi)), t, sinf(phi));
    hit[index] = kind >= 3 ? make_float4(pos.x * r, pos.y * r, -b * (er.x * t.y - er.y * t.x), kind)
                           : make_float4(pos.x, pos.y, pos.z, kind);
    info[index] = make_float4(i, err, b, phi);
}
} // namespace
struct CudaBackend::Storage {
    cudaGraphicsResource* resources[2]{};
    bool mapped = false;
    float4* data = nullptr;
    ~Storage() {
        if (mapped)
            cudaGraphicsUnmapResources(2, resources);
        for (auto r : resources)
            if (r)
                cudaGraphicsUnregisterResource(r);
        if (data)
            cudaFree(data);
    }
};
void CudaBackend::reset() {
    delete storage;
    storage = nullptr;
}
CudaBackend::~CudaBackend() { reset(); }
void CudaBackend::trace(const Settings& s, glm::ivec2 n, glm::vec3 jitter, unsigned* tex, unsigned counter,
                        float time) {
    size_t pixels = size_t(n.x) * n.y;
    if (!storage) {
        storage = new Storage();
        try {
            for (int j = 0; j < 2; ++j)
                checked(cudaGraphicsGLRegisterImage(&storage->resources[j], tex[j], GL_TEXTURE_2D,
                                                    cudaGraphicsRegisterFlagsWriteDiscard));
            checked(cudaMalloc(&storage->data, 2 * pixels * sizeof(float4) + sizeof(unsigned)));
        } catch (...) {
            reset();
            throw;
        }
    }
    auto& map = *storage;
    checked(cudaGraphicsMapResources(2, map.resources));
    map.mapped = true;
    auto misses = reinterpret_cast<unsigned*>(map.data + 2 * pixels);
    checked(cudaMemset(misses, 0, sizeof(unsigned)));
    Frame f(s);
    auto v = [](glm::vec3 x) { return make_float3(x.x, x.y, x.z); };
    Parameters p{v(f.eye),
                 v(f.forward),
                 v(f.right),
                 v(f.up),
                 jitter.x,
                 jitter.y,
                 std::tan(glm::radians(s.fov) * .5f),
                 s.step,
                 std::max(6.f, s.inner),
                 s.outer,
                 s.budget,
                 n.x,
                 n.y,
                 s.disk,
                 s.higher,
                 s.lens,
                 {}};
    bool volume = s.disk && s.lens && s.volume && (s.mode == 0 || s.mode == 8);
    float spin = s.lens ? s.spin : 0;
    p.options = Options{spin,
                        s.step,
                        std::max(iscoRadius(spin), s.inner),
                        s.outer,
                        s.thickness,
                        s.opacity,
                        s.temp,
                        s.emission,
                        time,
                        s.rotation,
                        s.scale,
                        s.turbulence,
                        s.budget,
                        s.disk,
                        s.higher,
                        volume,
                        s.lens && s.delay,
                        s.red,
                        s.shift,
                        s.beam};
    dim3 grid((n.x + 15) / 16, (n.y + 7) / 8), block(16, 8);
    if (volume || spin != 0 || p.options.delay)
        rays<true><<<grid, block>>>(p, map.data, map.data + pixels, misses);
    else
        rays<false><<<grid, block>>>(p, map.data, map.data + pixels, misses);
    checked(cudaGetLastError());
    for (int j = 0; j < 2; j++) {
        cudaArray_t dest;
        checked(cudaGraphicsSubResourceGetMappedArray(&dest, map.resources[j], 0, 0));
        size_t pitch = n.x * sizeof(float4);
        checked(cudaMemcpy2DToArray(dest, 0, 0, map.data + j * pixels, pitch, pitch, n.y,
                                    cudaMemcpyDeviceToDevice));
    }
    checked(cudaGraphicsUnmapResources(2, map.resources));
    map.mapped = false;
    unsigned count = 0;
    checked(cudaMemcpy(&count, misses, 4, cudaMemcpyDeviceToHost));
    glNamedBufferSubData(counter, 0, 4, &count);
}
