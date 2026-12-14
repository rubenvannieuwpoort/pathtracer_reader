// lights.h: choosing directions toward light sources.
#pragma once
#include "scene.h"

//: begin light_interface
struct LightSample {
    Vec3 wi;                                     // direction from the surface to the light
    float dist;                                  // how far away the chosen point is
    Vec3 radiance;                               // what it sends back along wi
    float pdf;                                   // density of wi, per unit solid angle
};
// Pick a light, then a direction toward it.
bool sample_light(const Scene &sc, Vec3 p, Sampler &s, LightSample &ls);
// The density with which sample_light() would have produced direction wi,
// given that a ray that way ended at `h` (or escaped, if h is null).
float light_pdf(const Scene &sc, Vec3 p, Vec3 wi, const Hit *h);
// Is the way clear? `from` is p after stepping off the surface.
bool light_visible(const Scene &sc, Vec3 from, Vec3 p, const LightSample &ls);
//: end light_interface

//: begin light_visible
inline bool light_visible(const Scene &sc, Vec3 from, Vec3 p, const LightSample &ls) {
    if (ls.dist >= INF) return !sc.blocked({from, ls.wi}, INF);
    Vec3 d = p + ls.wi * ls.dist - from;         // measure again: `from` is not quite p
    float len = length(d);
    return !sc.blocked({from, d / len}, len * 0.999f);   // stop just short of the light itself
}
//: end light_visible

//: begin light_quad
inline bool sample_quad(const Quad &q, Vec3 emit, Vec3 p, Vec2 u, LightSample &ls) {
    Vec3 to = q.o + u.x * q.u + u.y * q.v - p;   // toward a uniform point on the quad
    Vec3 c = cross(q.u, q.v);
    float area = length(c), d2 = dot(to, to);
    ls.dist = std::sqrt(d2);
    ls.wi = to / ls.dist;
    float cos_light = -dot(ls.wi, c) / area;
    if (cos_light <= 1e-6f) return false;        // we are behind the light
    ls.radiance = emit;
    ls.pdf = d2 / (cos_light * area);            // 1 / area, converted to solid angle
    return true;
}
//: end light_quad

//: begin light_sphere
// From p, a sphere fills a cone. Sample directions inside it uniformly.
inline float cone_one_minus_cos(const Sphere &s, Vec3 p) {
    float sin2 = s.r * s.r / dot(s.c - p, s.c - p);
    return sin2 >= 1 ? -1 : sin2 / (1 + std::sqrt(1 - sin2));      // 1 - cos, without cancellation
}
inline bool sample_sphere_light(const Sphere &s, Vec3 emit, Vec3 p, Vec2 u, LightSample &ls) {
    float k = cone_one_minus_cos(s, p);
    if (k < 0) return false;                     // we are inside the light
    float one_minus_cos = u.x * k, phi = 2 * PI * u.y;
    float sin_th = std::sqrt(std::max(0.0f, one_minus_cos * (2 - one_minus_cos)));
    Frame f(normalize(s.c - p));
    ls.wi = f.to_world({sin_th * std::cos(phi), sin_th * std::sin(phi), 1 - one_minus_cos});
    Hit h;
    if (!hit_sphere(s, {p, ls.wi}, h)) return false;   // a rounding miss at the very edge
    ls.dist = h.t;
    ls.radiance = emit;
    ls.pdf = 1 / (2 * PI * k);                   // 1 / solid angle of the cone
    return true;
}
//: end light_sphere

//: begin light_pick
inline int light_count(const Scene &sc) { return (int)sc.lights.size() + (sc.env ? 1 : 0); }

inline bool sample_light(const Scene &sc, Vec3 p, Sampler &s, LightSample &ls) {
    int n = light_count(sc);
    if (n == 0) return false;
    int i = n == 1 ? 0 : std::min(n - 1, (int)(s.next1() * n));
    Vec2 u = s.next2();
    if (i == (int)sc.lights.size()) {            // the environment
        ls.wi = sc.env->sample(u);
        ls.dist = INF;
        ls.radiance = sc.env->radiance(ls.wi);
        ls.pdf = sc.env->pdf(ls.wi);
    } else {
        LightRef l = sc.lights[i];
        int mat = l.is_sphere ? sc.spheres[l.index].mat : sc.quads[l.index].mat;
        Vec3 emit = sc.mats[mat].emit;
        if (l.is_sphere ? !sample_sphere_light(sc.spheres[l.index], emit, p, u, ls)
                        : !sample_quad(sc.quads[l.index], emit, p, u, ls)) return false;
    }
    ls.pdf /= n;                                 // we only looked at one light out of n
    return true;
}

inline float light_pdf(const Scene &sc, Vec3 p, Vec3 wi, const Hit *h) {
    int n = light_count(sc);
    if (!h) return sc.env ? sc.env->pdf(wi) / n : 0;
    if (h->light < 0) return 0;
    LightRef l = sc.lights[h->light];
    if (l.is_sphere) {
        float k = cone_one_minus_cos(sc.spheres[l.index], p);
        return k < 0 ? 0 : 1 / (2 * PI * k) / n;
    }
    const Quad &q = sc.quads[l.index];
    float cos_light = -dot(wi, h->n);
    return cos_light <= 1e-6f ? 0 : h->t * h->t / (cos_light * length(cross(q.u, q.v))) / n;
}
//: end light_pick
