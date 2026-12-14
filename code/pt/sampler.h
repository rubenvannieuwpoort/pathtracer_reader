// sampler.h: where random numbers come from, and how to shape them.
#pragma once
#include "vec.h"

inline uint32_t hash32(uint32_t x) {             // a well-mixed integer hash
    x ^= x >> 16; x *= 0x7feb352du;
    x ^= x >> 15; x *= 0x846ca68bu;
    x ^= x >> 16;
    return x;
}
inline uint32_t hash_combine(uint32_t a, uint32_t b) { return hash32(a ^ (b * 0x9e3779b9u + 0x7f4a7c15u)); }
inline float to_unit_float(uint32_t x) { return (x >> 8) * 0x1p-24f; }   // [0, 1)

//: begin sobol
inline uint32_t reverse_bits(uint32_t x) {
    x = (x << 16) | (x >> 16);
    x = ((x & 0x00ff00ffu) << 8) | ((x & 0xff00ff00u) >> 8);
    x = ((x & 0x0f0f0f0fu) << 4) | ((x & 0xf0f0f0f0u) >> 4);
    x = ((x & 0x33333333u) << 2) | ((x & 0xccccccccu) >> 2);
    x = ((x & 0x55555555u) << 1) | ((x & 0xaaaaaaaau) >> 1);
    return x;
}

// The first two Sobol dimensions, as 32-bit fixed point numbers.
inline uint32_t sobol_x(uint32_t i) { return reverse_bits(i); }
inline uint32_t sobol_y(uint32_t i) {
    uint32_t r = 0;
    for (uint32_t v = 1u << 31; i; i >>= 1, v ^= v >> 1)
        if (i & 1) r ^= v;
    return r;
}

// Owen scrambling with a hash (Laine & Karras 2011, Burley 2020): randomises
// the points without disturbing how evenly they are spread.
inline uint32_t owen_scramble(uint32_t x, uint32_t seed) {
    x = reverse_bits(x);
    x += seed;
    x ^= x * 0x6c50b47cu;
    x ^= x * 0xb82f1e52u;
    x ^= x * 0xc7afe638u;
    x ^= x * 0x8d22f6e6u;
    return reverse_bits(x);
}
//: end sobol

//: begin sampler
enum SamplerKind { RANDOM, SOBOL };

// Hands out numbers in [0, 1). One Sampler is created per pixel sample.
struct Sampler {
    SamplerKind kind;
    uint32_t pixel, index, dim = 0;
    uint64_t state;

    Sampler(uint32_t pixel, uint32_t index, SamplerKind kind = RANDOM)
        : kind(kind), pixel(hash32(pixel)), index(index) {
        state = ((uint64_t)hash_combine(this->pixel, index) << 32) | hash_combine(index, this->pixel);
    }
    uint32_t pcg() {                             // PCG32, O'Neill 2014
        uint64_t s = state;
        state = s * 6364136223846793005ull + 1442695040888963407ull;
        uint32_t x = (uint32_t)(((s >> 18) ^ s) >> 27), r = (uint32_t)(s >> 59);
        return (x >> r) | (x << ((32 - r) & 31));
    }
    float next1() {
        if (kind == RANDOM) return to_unit_float(pcg());
        return next2().x;
    }
    Vec2 next2() {
        if (kind == RANDOM) { float a = to_unit_float(pcg()); return {a, to_unit_float(pcg())}; }
        uint32_t seed = hash_combine(pixel, dim++);        // a fresh 2D pattern per decision
        uint32_t i = owen_scramble(index, seed);           // shuffle the order
        return {to_unit_float(owen_scramble(sobol_x(i), hash_combine(seed, 1))),
                to_unit_float(owen_scramble(sobol_y(i), hash_combine(seed, 2)))};
    }
};
//: end sampler

//: begin warps
// Each function turns a uniform point in the unit square into a point in some
// other domain. The density it produces is in the comment next to it.

inline Vec3 sample_sphere(Vec2 u) {              // pdf = 1 / (4 pi)
    float z = 1 - 2 * u.x, r = std::sqrt(std::max(0.0f, 1 - z * z)), phi = 2 * PI * u.y;
    return {r * std::cos(phi), r * std::sin(phi), z};
}
inline Vec3 sample_hemisphere(Vec2 u) {          // pdf = 1 / (2 pi)
    float z = u.x, r = std::sqrt(std::max(0.0f, 1 - z * z)), phi = 2 * PI * u.y;
    return {r * std::cos(phi), r * std::sin(phi), z};
}
inline Vec2 sample_disk(Vec2 u) {                // pdf = 1 / pi (per unit area)
    float r = std::sqrt(u.x), phi = 2 * PI * u.y;
    return {r * std::cos(phi), r * std::sin(phi)};
}
inline Vec3 sample_cosine_hemisphere(Vec2 u) {   // pdf = cos(theta) / pi
    Vec2 d = sample_disk(u);                     // Malley: lift the disk onto the dome
    return {d.x, d.y, std::sqrt(std::max(0.0f, 1 - d.x * d.x - d.y * d.y))};
}
//: end warps
