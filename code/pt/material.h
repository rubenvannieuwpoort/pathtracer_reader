// material.h: how surfaces scatter light.
//
// All directions here are in the local frame (z is the normal) and point AWAY
// from the surface: wo toward where the path came from, wi toward where it goes.
#pragma once
#include "sampler.h"
#include "shapes.h"

//: begin material
enum MaterialType { DIFFUSE, METAL, GLASS, PLASTIC };

struct Material {
    MaterialType type = DIFFUSE;
    Vec3 color = Vec3(0.8f);                     // albedo, or a metal's reflectance head-on
    Vec3 emit;                                   // radiance given off, for lights
    float roughness = 0;                         // 0 = mirror smooth, 1 = very rough
    float ior = 1.5f;                            // index of refraction, for glass
    Vec3 absorb;                                 // absorption per unit length inside glass
    void (*texture)(Hit &, Material &) = nullptr;   // varies any of the above over the surface
};
//: end material

inline Material diffuse(Vec3 color)                  { Material m; m.color = color; return m; }
inline Material metal(Vec3 color, float roughness)   { Material m; m.type = METAL; m.color = color; m.roughness = roughness; return m; }
inline Material plastic(Vec3 color, float roughness) { Material m; m.type = PLASTIC; m.color = color; m.roughness = roughness; return m; }
inline Material glass(float ior, Vec3 absorb = Vec3(0)) { Material m; m.type = GLASS; m.color = Vec3(1); m.ior = ior; m.absorb = absorb; return m; }
inline Material light(Vec3 emit)                     { Material m; m.color = Vec3(0); m.emit = emit; return m; }

//: begin fresnel
// Fraction of unpolarised light reflected where two clear media meet.
// eta = ior on the far side / ior on the near side.
inline float fresnel_dielectric(float cos_i, float eta) {
    float sin2_t = (1 - cos_i * cos_i) / (eta * eta);          // Snell's law
    if (sin2_t >= 1) return 1;                                 // total internal reflection
    float cos_t = std::sqrt(1 - sin2_t);
    float r_par  = (eta * cos_i - cos_t) / (eta * cos_i + cos_t);
    float r_perp = (cos_i - eta * cos_t) / (cos_i + eta * cos_t);
    return 0.5f * (r_par * r_par + r_perp * r_perp);
}

// Schlick's approximation, with a coloured head-on reflectance, for metals.
inline Vec3 fresnel_schlick(float cos_i, Vec3 f0) {
    float m = clampf(1 - cos_i, 0, 1), m5 = m * m * m * m * m;
    return f0 + (Vec3(1) - f0) * m5;
}
//: end fresnel

//: begin ggx
// Roughness is squared so that the slider feels even to the eye (Burley 2012).
inline float ggx_alpha(float roughness) { return std::max(roughness * roughness, 1e-3f); }

// D: how densely microfacet normals point toward h.
inline float ggx_d(Vec3 h, float a) {
    float a2 = a * a, k = h.x * h.x + h.y * h.y + a2 * h.z * h.z;
    return a2 / (PI * k * k);
}
// Lambda: the helper from which Smith's masking terms are built.
inline float ggx_lambda(Vec3 w, float a) {
    float c2 = w.z * w.z;
    return 0.5f * (std::sqrt(1 + a * a * (w.x * w.x + w.y * w.y) / c2) - 1);
}
// G1: fraction of facets visible from w.   G2: visible from both directions.
inline float ggx_g1(Vec3 w, float a)           { return 1 / (1 + ggx_lambda(w, a)); }
inline float ggx_g2(Vec3 wo, Vec3 wi, float a) { return 1 / (1 + ggx_lambda(wo, a) + ggx_lambda(wi, a)); }
//: end ggx

//: begin ggx_sample
// Pick a facet with probability proportional to how much of it we can see.
// Dupuy and Benyoub 2023: stretch the surface until its bumps are half
// spheres, sample a spherical cap there, and stretch back.
inline Vec3 ggx_sample_visible(Vec3 wo, float a, Vec2 u) {
    Vec3 w = normalize(Vec3(wo.x * a, wo.y * a, wo.z));
    float phi = 2 * PI * u.x;
    float z = (1 - u.y) * (1 + w.z) - w.z;
    float r = std::sqrt(clampf(1 - z * z, 0, 1));
    Vec3 h = Vec3(r * std::cos(phi), r * std::sin(phi), z) + w;
    return normalize(Vec3(h.x * a, h.y * a, std::max(h.z, 1e-6f)));
}
// The density of the reflected direction that results.
inline float ggx_pdf(Vec3 wo, Vec3 h, float a) { return ggx_g1(wo, a) * ggx_d(h, a) / (4 * wo.z); }
//: end ggx_sample

//: begin energy
// E(cos, alpha): the fraction of light a rough surface returns in one bounce.
// Measured by simulation, once, at first use, for a white metal and for the
// clear coat (ior 1.5) of our plastic.
struct EnergyTable {
    static const int N = 32;
    float e[N][N], avg[N];                       // avg: over a diffuse hemisphere
    explicit EnergyTable(bool coat) {
        for (int j = 0; j < N; j++) {
            avg[j] = 0;
            for (int i = 0; i < N; i++) {
                float c = std::max((float)i / (N - 1), 0.01f), a = std::max((float)j / (N - 1), 1e-3f);
                Vec3 wo(std::sqrt(1 - c * c), 0, c);
                double sum = 0;
                const int S = 4096;
                for (int s = 0; s < S; s++) {
                    Vec2 u = {to_unit_float(sobol_x(s)), to_unit_float(sobol_y(s))};
                    Vec3 h = ggx_sample_visible(wo, a, u), wi = reflect(wo, h);
                    if (wi.z > 0) sum += ggx_g2(wo, wi, a) / ggx_g1(wo, a) * (coat ? fresnel_dielectric(dot(wo, h), 1.5f) : 1);
                }
                e[i][j] = float(sum / S);
            }
            for (int i = 0; i + 1 < N; i++) {    // integral of 2 c E(c) dc
                float c = (i + 0.5f) / (N - 1);
                avg[j] += 2 * c * 0.5f * (e[i][j] + e[i + 1][j]) / (N - 1);
            }
        }
    }
    float lookup(float c, float a) const {
        float x = clampf(c, 0, 0.9999f) * (N - 1), y = clampf(a, 0, 0.9999f) * (N - 1);
        int i = (int)x, j = (int)y;
        return lerp(lerp(e[i][j], e[i + 1][j], x - i), lerp(e[i][j + 1], e[i + 1][j + 1], x - i), y - j);
    }
    float average(float a) const {
        float y = clampf(a, 0, 0.9999f) * (N - 1);
        return lerp(avg[(int)y], avg[(int)y + 1], y - (int)y);
    }
};
inline const EnergyTable &metal_energy() { static const EnergyTable t(false); return t; }
inline const EnergyTable &coat_energy()  { static const EnergyTable t(true);  return t; }

// The light missing from a rough metal went on to hit a second facet, which
// the model drops. Turquin 2019 scales the lobe back up.
inline bool g_energy_compensation = true;
inline Vec3 energy_boost(float cos_o, float a, Vec3 f0) {
    if (!g_energy_compensation) return Vec3(1);
    float e = metal_energy().lookup(cos_o, a);
    return Vec3(1) + f0 * ((1 - e) / e);
}
//: end energy

//: begin bsdf_eval
inline bool is_specular(const Material &m) {     // scatters into exact directions only
    return m.type == GLASS || (m.type == METAL && m.roughness < 0.03f);
}

// How much diffuse light the coat reflects back down when it tries to leave
// the base. Large, because of total internal reflection. (For ior 1.5.)
const float COAT_INNER = 0.596f;

inline float plastic_specular_chance(const Material &m, Vec3 wo) {
    float f = fresnel_dielectric(wo.z, 1.5f);
    return clampf(f / (f + (1 - f) * max_component(m.color) + 1e-6f), 0.1f, 0.9f);
}

// The BRDF f(wo, wi), without the cosine.
inline Vec3 bsdf_eval(const Material &m, Vec3 wo, Vec3 wi) {
    if (wo.z <= 0 || wi.z <= 0 || is_specular(m)) return Vec3(0);
    if (m.type == DIFFUSE) return m.color / PI;
    Vec3 h = normalize(wo + wi);
    float a = ggx_alpha(m.roughness);
    float spec = ggx_d(h, a) * ggx_g2(wo, wi, a) / (4 * wo.z * wi.z);
    if (m.type == METAL)
        return fresnel_schlick(dot(wi, h), m.color) * spec * energy_boost(wo.z, a, m.color);
    // PLASTIC: a clear coat over a diffuse base. The base gets what the coat
    // lets in, and gives back what the coat lets out. Light trapped between
    // them bounces on, losing some to the pigment each time: c (1-k) / (1-ck).
    const EnergyTable &t = coat_energy();
    float in = 1 - t.lookup(wi.z, a), out = 1 - t.lookup(wo.z, a), k = COAT_INNER;
    Vec3 base = m.color * (1 - k) / (Vec3(1) - m.color * k);
    return Vec3(fresnel_dielectric(dot(wi, h), 1.5f) * spec) + base * (in * out / (PI * (1 - t.average(a))));
}

// The density with which bsdf_sample() picks wi, per unit solid angle.
inline float bsdf_pdf(const Material &m, Vec3 wo, Vec3 wi) {
    if (wo.z <= 0 || wi.z <= 0 || is_specular(m)) return 0;
    float diff = wi.z / PI;
    if (m.type == DIFFUSE) return diff;
    float spec = ggx_pdf(wo, normalize(wo + wi), ggx_alpha(m.roughness));
    if (m.type == METAL) return spec;
    return lerp(diff, spec, plastic_specular_chance(m, wo));
}
//: end bsdf_eval

//: begin bsdf_sample
struct BsdfSample {
    Vec3 wi;                                     // the chosen direction
    Vec3 weight;                                 // f * cos / pdf
    float pdf = 0;                               // meaningless when specular
    bool specular = false;
};

// `entering` says which side of the surface we are on; only glass cares.
inline bool bsdf_sample(const Material &m, Vec3 wo, bool entering, Sampler &s, BsdfSample &out) {
    if (wo.z <= 0) return false;
    if (m.type == GLASS) {
        float eta = entering ? m.ior : 1 / m.ior;
        float f = fresnel_dielectric(wo.z, eta);
        out.specular = true;
        out.weight = m.color;                    // f / f or (1 - f) / (1 - f): the odds cancel
        if (s.next1() < f) {
            out.wi = Vec3(-wo.x, -wo.y, wo.z);
        } else {
            float cos_t = std::sqrt(std::max(0.0f, 1 - (1 - wo.z * wo.z) / (eta * eta)));
            out.wi = Vec3(-wo.x / eta, -wo.y / eta, -cos_t);
        }
        return true;
    }
    if (is_specular(m)) {                        // a perfect mirror
        out.specular = true;
        out.wi = Vec3(-wo.x, -wo.y, wo.z);
        out.weight = fresnel_schlick(wo.z, m.color);
        return true;
    }
    bool spec = m.type == METAL || (m.type == PLASTIC && s.next1() < plastic_specular_chance(m, wo));
    if (spec) out.wi = reflect(wo, ggx_sample_visible(wo, ggx_alpha(m.roughness), s.next2()));
    else      out.wi = sample_cosine_hemisphere(s.next2());
    out.specular = false;
    out.pdf = bsdf_pdf(m, wo, out.wi);
    if (out.wi.z <= 0 || !(out.pdf > 0)) return false;
    out.weight = bsdf_eval(m, wo, out.wi) * (out.wi.z / out.pdf);
    return true;
}
//: end bsdf_sample
