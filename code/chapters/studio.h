// studio.h: a photographer's backdrop and softboxes, for showing off materials.
#pragma once
#include "../pt/integrator.h"

inline const Env &studio_env() {
    static const Env env = make_env(1024, 512, [](Vec3 d) {
        Vec3 c = Vec3(0.18f, 0.19f, 0.21f) * (0.6f + 0.8f * std::max(d.y, 0.0f));
        auto box = [&](Vec3 to, float w, float h, Vec3 e) {        // a glowing rectangle in direction `to`
            Frame f(normalize(to));
            Vec3 x = normalize(cross(Vec3(0, 1, 0), f.n)), y = cross(f.n, x);
            float z = dot(d, f.n);
            if (z <= 0) return;
            float px = std::fabs(dot(d, x) / z) / w, py = std::fabs(dot(d, y) / z) / h;
            c += e * (smoothstep(1.0f, 0.93f, px) * smoothstep(1.0f, 0.93f, py));
        };
        box({-1, 0.9f, 0.7f}, 0.45f, 0.65f, Vec3(9, 8.6f, 8));       // key, left
        box({1, 0.5f, 0.35f}, 0.22f, 0.9f, Vec3(4, 4.6f, 5.5f));     // rim, right
        box({0.2f, 1, -0.5f}, 0.7f, 0.3f, Vec3(3));                  // top, behind
        return c;
    });
    return env;
}
