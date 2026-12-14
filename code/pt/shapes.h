// shapes.h: rays, and the things they can hit.
#pragma once
#include "vec.h"

//: begin ray
struct Ray { Vec3 o, d; };                       // origin, and direction of length 1

struct Hit {
    float t = INF;                               // distance along the ray
    Vec3 p;                                      // where
    Vec3 n;                                      // geometric normal, always pointing outward
    Vec3 ns;                                     // shading normal, may be smoothed or bumped
    Vec2 uv;                                     // surface coordinates, for textures
    int mat = -1, light = -1;                    // indices into the scene's lists
    float eps = 1e-4f;                           // how far to step off the surface
};
//: end ray

//: begin offset
// A computed hit point is never exactly on the surface. Before tracing onward,
// step off it, to the side the new ray is going to.
inline Vec3 offset_point(const Hit &h, Vec3 dir) {
    float e = h.eps * std::max(1.0f, std::max(std::fabs(h.p.x), std::max(std::fabs(h.p.y), std::fabs(h.p.z))));
    return h.p + h.n * (dot(dir, h.n) > 0 ? e : -e);
}
//: end offset

struct Sphere { Vec3 c; float r; int mat = -1, light = -1; };
struct Quad   { Vec3 o, u, v; int mat = -1, light = -1; };       // corner and two edges; faces cross(u, v)
struct Triangle { Vec3 p0, p1, p2, n0, n1, n2; Vec2 t0, t1, t2; int mat = -1; };
struct Sdf    { float (*dist)(Vec3); Vec3 c; float r; int mat = -1; };   // a distance function and its bounding sphere

//: begin hit_sphere
// Each hit function returns true, and fills in `h`, only if it finds something
// closer than what `h` already holds.
inline bool hit_sphere(const Sphere &s, const Ray &ray, Hit &h) {
    Vec3 oc = s.c - ray.o;
    float b = dot(oc, ray.d);                    // distance to the point closest to the centre
    Vec3 l = oc - b * ray.d;                     // centre, as seen from that point
    float disc = s.r * s.r - dot(l, l);
    if (disc < 0) return false;                  // passes by
    float q = std::sqrt(disc), t = b - q;        // near side
    if (t <= 0) t = b + q;                       // we are inside: far side
    if (t <= 0 || t >= h.t) return false;
    h.t = t;
    h.n = h.ns = normalize(ray.o + t * ray.d - s.c);
    h.p = s.c + s.r * h.n;                       // snapped back onto the sphere
    h.uv = {std::atan2(h.n.z, h.n.x) / (2 * PI) + 0.5f, std::acos(clampf(h.n.y, -1, 1)) / PI};
    h.mat = s.mat; h.light = s.light;
    h.eps = std::max(1e-4f, 1e-6f * s.r);        // rounding error grows with the radius
    return true;
}
//: end hit_sphere

//: begin hit_quad
inline bool hit_quad(const Quad &q, const Ray &ray, Hit &h) {
    Vec3 c = cross(q.u, q.v);
    float det = dot(ray.d, c);
    if (std::fabs(det) < 1e-12f) return false;   // parallel to the plane
    float t = dot(q.o - ray.o, c) / det;
    if (t <= 0 || t >= h.t) return false;
    Vec3 p = ray.o + t * ray.d, r = p - q.o, w = c / dot(c, c);
    float a = dot(w, cross(r, q.v)), b = dot(w, cross(q.u, r));
    if (a < 0 || a > 1 || b < 0 || b > 1) return false;
    h.t = t; h.p = p; h.n = h.ns = normalize(c); h.uv = {a, b};
    h.mat = q.mat; h.light = q.light; h.eps = 1e-4f;
    return true;
}
//: end hit_quad

//: begin hit_triangle
// Moller and Trumbore 1997. Solves o + t d = (1-u-v) p0 + u p1 + v p2.
inline bool hit_triangle(const Triangle &tri, const Ray &ray, float &t, float &u, float &v) {
    Vec3 e1 = tri.p1 - tri.p0, e2 = tri.p2 - tri.p0;
    Vec3 pv = cross(ray.d, e2);
    float det = dot(e1, pv);
    if (std::fabs(det) < 1e-14f) return false;
    float inv = 1 / det;
    Vec3 tv = ray.o - tri.p0;
    float uu = dot(tv, pv) * inv;
    if (uu < 0 || uu > 1) return false;
    Vec3 qv = cross(tv, e1);
    float vv = dot(ray.d, qv) * inv;
    if (vv < 0 || uu + vv > 1) return false;
    float tt = dot(e2, qv) * inv;
    if (tt <= 0 || tt >= t) return false;
    t = tt; u = uu; v = vv;                      // only now: a miss must leave these alone
    return true;
}
//: end hit_triangle

inline void fill_triangle_hit(const Triangle &tri, float t, float u, float v, Hit &h) {
    float w = 1 - u - v;
    h.t = t;
    h.p = tri.p0 * w + tri.p1 * u + tri.p2 * v;  // more precise than o + t d
    h.n = normalize(cross(tri.p1 - tri.p0, tri.p2 - tri.p0));
    h.ns = normalize(tri.n0 * w + tri.n1 * u + tri.n2 * v);
    h.uv = {tri.t0.x * w + tri.t1.x * u + tri.t2.x * v, tri.t0.y * w + tri.t1.y * u + tri.t2.y * v};
    h.mat = tri.mat; h.light = -1; h.eps = 1e-4f;
}

//: begin hit_sdf
// Sphere tracing: the distance function promises that nothing is closer than
// dist(p), so a step of that length can never pass through the surface.
inline bool hit_sdf(const Sdf &s, const Ray &ray, Hit &h) {
    Vec3 oc = s.c - ray.o;
    float b = dot(oc, ray.d);
    Vec3 l = oc - b * ray.d;
    float disc = s.r * s.r - dot(l, l);
    if (disc < 0) return false;
    float q = std::sqrt(disc), t = std::max(b - q, 0.0f), end = std::min(b + q, h.t);
    const float eps = 1e-4f * s.r;
    for (int i = 0; i < 1000 && t < end; i++) {
        Vec3 p = ray.o + t * ray.d;
        float d = std::fabs(s.dist(p));          // fabs: also works from the inside
        if (d < eps) {
            const float e = eps;
            Vec3 g(s.dist(p + Vec3(e, 0, 0)) - s.dist(p - Vec3(e, 0, 0)),
                   s.dist(p + Vec3(0, e, 0)) - s.dist(p - Vec3(0, e, 0)),
                   s.dist(p + Vec3(0, 0, e)) - s.dist(p - Vec3(0, 0, e)));
            float len = length(g);
            if (!(len > 0)) return false;
            h.t = t; h.p = p; h.n = h.ns = g / len; h.uv = {};
            h.mat = s.mat; h.light = -1; h.eps = 3 * eps;
            return true;
        }
        t += d;
    }
    return false;
}
//: end hit_sdf
