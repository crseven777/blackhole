#pragma once
#include <glm/glm.hpp>
#include <vector>
#include <cmath>
#include <algorithm>

// Equatorial, future-directed ray from infinity. Unlike the image-plane
// reverse trace, a and Lz/E both have their physical signs here.
inline double photonRadius(double a, int sign) { return 2 * (1 + std::cos(2 * std::acos(-sign * a) / 3)); }
inline double criticalL(double a, int sign) { return a + sign * std::pow(photonRadius(a, sign), 1.5); }
struct Trajectory {
    std::vector<glm::dvec2> points;
    const char* status = "Budget";
    double error = 0;
    explicit Trajectory(double b, double h, int limit, double a = 0) {
        const double c = a * (a - b), K = (b - a) * (b - a), rh = 1 + std::sqrt(1 - a * a);
        // State is (1/r, d(1/r)/dMino, phi). Integrate through turning points.
        glm::dvec3 y(0, 1, 0);
        auto f = [&](glm::dvec3 z) {
            double u = z.x;
            double P = 1 + c * u * u, D = 1 - 2 * u + a * a * u * u;
            return glm::dvec3(z.y, 2 * c * u * P - K * u * (1 - 3 * u + 2 * a * a * u * u),
                              b + a * (P / D - 1));
        };
        for (int i = 0; i < limit; i++) {
            auto k = f(y);
            double dt = h / std::max({3., std::abs(b), std::abs(k.z)});
            // Boyer-Lindquist azimuth diverges at the horizon.
            if (y.y > 0)
                dt = std::min(dt, .22 * (1 / rh - y.x) / y.y);
            auto l = f(y + .5 * dt * k), m = f(y + .5 * dt * l), n = f(y + dt * m);
            y += dt / 6. * (k + 2. * l + 2. * m + n);
            double u = y.x, P = 1 + c * u * u;
            error = std::max(error, std::abs(y.y * y.y - P * P + K * u * u * (1 - 2 * u + a * a * u * u)));
            if (u <= 0) {
                status = "Escape";
                break;
            }
            if (u > 1. / 22 && i % 6 == 0)
                points.emplace_back(std::cos(y.z) / u, std::sin(y.z) / u);
            if (1 / u <= rh + 1e-5) {
                status = "Capture";
                break;
            }
        }
    }
};
