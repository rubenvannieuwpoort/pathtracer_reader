// vec.h: vectors, colours and coordinate frames.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

const float PI = 3.14159265358979f;
const float INF = 1e30f;

//: begin vec
struct Vec2 { float x = 0, y = 0; };

// Used for points, directions and RGB colours alike.
struct Vec3 {
    float x = 0, y = 0, z = 0;
    Vec3() {}
    explicit Vec3(float s) : x(s), y(s), z(s) {}
    Vec3(float x, float y, float z) : x(x), y(y), z(z) {}
    float  operator[](int i) const { return (&x)[i]; }
    float &operator[](int i)       { return (&x)[i]; }
};

inline Vec3 operator+(Vec3 a, Vec3 b)  { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3 operator-(Vec3 a, Vec3 b)  { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3 operator*(Vec3 a, Vec3 b)  { return {a.x * b.x, a.y * b.y, a.z * b.z}; } // per component
inline Vec3 operator/(Vec3 a, Vec3 b)  { return {a.x / b.x, a.y / b.y, a.z / b.z}; }
inline Vec3 operator*(Vec3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline Vec3 operator*(float s, Vec3 a) { return a * s; }
inline Vec3 operator/(Vec3 a, float s) { return a * (1 / s); }
inline Vec3 operator-(Vec3 a)          { return {-a.x, -a.y, -a.z}; }
inline Vec3 &operator+=(Vec3 &a, Vec3 b)  { return a = a + b; }
inline Vec3 &operator*=(Vec3 &a, Vec3 b)  { return a = a * b; }
inline Vec3 &operator*=(Vec3 &a, float s) { return a = a * s; }

inline float dot(Vec3 a, Vec3 b)   { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3  cross(Vec3 a, Vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(Vec3 a)        { return std::sqrt(dot(a, a)); }
inline Vec3  normalize(Vec3 a)     { return a / length(a); }
//: end vec

inline float sqr(float x)                        { return x * x; }
inline float clampf(float x, float lo, float hi) { return std::min(std::max(x, lo), hi); }
inline float lerp(float a, float b, float t)     { return a + (b - a) * t; }
inline Vec3  lerp(Vec3 a, Vec3 b, float t)       { return a + (b - a) * t; }
inline float smoothstep(float a, float b, float x) {
    float t = clampf((x - a) / (b - a), 0, 1);
    return t * t * (3 - 2 * t);
}
inline Vec3  vmin(Vec3 a, Vec3 b) { return {std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)}; }
inline Vec3  vmax(Vec3 a, Vec3 b) { return {std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)}; }
inline Vec3  vexp(Vec3 a)         { return {std::exp(a.x), std::exp(a.y), std::exp(a.z)}; }
inline float max_component(Vec3 a) { return std::max(a.x, std::max(a.y, a.z)); }
inline float luminance(Vec3 c)     { return 0.2126f * c.x + 0.7152f * c.y + 0.0722f * c.z; }
inline bool  is_finite(Vec3 a)     { return std::isfinite(a.x) && std::isfinite(a.y) && std::isfinite(a.z); }

inline Vec3 reflect(Vec3 wo, Vec3 n) { return 2 * dot(wo, n) * n - wo; }

//: begin frame
// A coordinate frame whose z axis is the surface normal. Shading is much
// simpler in this "local" space: the cosine with the normal is just w.z.
struct Frame {
    Vec3 t, b, n;
    explicit Frame(Vec3 n) : n(n) {              // Duff et al. 2017, branchless basis
        float sign = std::copysign(1.0f, n.z);
        float a = -1 / (sign + n.z), c = n.x * n.y * a;
        t = {1 + sign * n.x * n.x * a, sign * c, -sign * n.x};
        b = {c, sign + n.y * n.y * a, -n.y};
    }
    Vec3 to_local(Vec3 v) const { return {dot(v, t), dot(v, b), dot(v, n)}; }
    Vec3 to_world(Vec3 v) const { return t * v.x + b * v.y + n * v.z; }
};
//: end frame
