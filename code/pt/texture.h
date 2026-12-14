// texture.h: patterns computed from a position, and bump mapping.
#pragma once
#include "sampler.h"
#include "shapes.h"

//: begin noise
// Value noise: a random number at every integer grid point, blended smoothly.
inline float noise(Vec3 p) {
    int ix = (int)std::floor(p.x), iy = (int)std::floor(p.y), iz = (int)std::floor(p.z);
    float fx = p.x - ix, fy = p.y - iy, fz = p.z - iz;
    auto s = [](float t) { return t * t * t * (t * (t * 6 - 15) + 10); };
    auto g = [&](int a, int b, int c) {
        return to_unit_float(hash32((uint32_t)(ix + a) * 73856093u ^ (uint32_t)(iy + b) * 19349663u ^ (uint32_t)(iz + c) * 83492791u));
    };
    float u = s(fx), v = s(fy), w = s(fz);
    return lerp(lerp(lerp(g(0,0,0), g(1,0,0), u), lerp(g(0,1,0), g(1,1,0), u), v),
                lerp(lerp(g(0,0,1), g(1,0,1), u), lerp(g(0,1,1), g(1,1,1), u), v), w);
}

// Add finer and finer layers, each half as strong. Result in [0, 1].
inline float fbm(Vec3 p, int octaves) {
    float sum = 0, amp = 0.5f, total = 0;
    for (int i = 0; i < octaves; i++) {
        sum += amp * noise(p); total += amp;
        p = p * 2.03f + Vec3(17.1f, 31.7f, 11.3f); amp *= 0.5f;
    }
    return sum / total;
}
//: end noise

//: begin bump
// Tilt the shading normal as if the surface were displaced by height(p).
template <class F> void bump(Hit &h, F height, float e = 1e-3f) {
    float c = height(h.p);
    Vec3 g = Vec3(height(h.p + Vec3(e, 0, 0)) - c, height(h.p + Vec3(0, e, 0)) - c, height(h.p + Vec3(0, 0, e)) - c) / e;
    h.ns = normalize(h.ns - (g - h.ns * dot(g, h.ns)));    // only the slope along the surface counts
}
//: end bump

//: begin marble_wood
inline Vec3 marble(Vec3 p, Vec3 base, Vec3 vein) {
    Vec3 warp(fbm(p * 1.5f, 5), fbm(p * 1.5f + Vec3(5.2f), 5), fbm(p * 1.5f + Vec3(9.7f), 5));
    float v = std::fabs(2 * fbm(p + warp * 2.5f, 6) - 1);          // creases where the noise crosses 1/2
    float cloud = fbm(p * 0.8f + Vec3(3), 4);
    return lerp(vein, base, smoothstep(0, 0.10f, v) * lerp(0.82f, 1, cloud));
}

// Rings around a trunk lying along x, cut lengthwise by the surface.
inline Vec3 wood(Vec3 p, Vec3 light, Vec3 dark) {
    Vec3 q(p.x * 0.12f, p.y, p.z);
    float r = std::hypot(p.y + 2.3f, p.z * 0.9f + 0.35f * fbm(q * 1.1f, 3)) * 7 + 2.5f * fbm(q * 1.6f, 4);
    float ring = r - std::floor(r);
    float late = smoothstep(0.15f, 0.9f, ring) * (1 - smoothstep(0.93f, 1.0f, ring));
    float fibre = fbm(Vec3(p.x * 3, p.y * 70, p.z * 70), 3);
    return lerp(light, dark, clampf(0.75f * late + 0.5f * (fibre - 0.5f), 0, 1));
}
//: end marble_wood
