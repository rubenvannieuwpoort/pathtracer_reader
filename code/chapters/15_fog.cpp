// Chapter 15: air that scatters light.
#include "cornell.h"

//: begin fog
struct Fog {
    float absorb, scatter;                       // chance per unit length of each event
    float g;                                     // -1 scatters back, 0 evenly, 1 onward
    Vec3 lo = Vec3(-1, 0, -1), hi = Vec3(1, 2, 1);   // the box that holds the fog
    float density() const { return absorb + scatter; }

    // The part of a ray, up to distance d, that lies inside the box.
    void span(const Ray &r, float d, float &t0, float &t1) const {
        t0 = 0; t1 = d;
        for (int k = 0; k < 3; k++) {
            float a = (lo[k] - r.o[k]) / r.d[k], b = (hi[k] - r.o[k]) / r.d[k];
            t0 = std::max(t0, std::min(a, b)); t1 = std::min(t1, std::max(a, b));
        }
        t1 = std::max(t0, t1);
    }
    float transmittance(const Ray &r, float d) const {
        float t0, t1;
        span(r, d, t0, t1);
        return std::exp(-density() * (t1 - t0));
    }
};

// Henyey and Greenstein's phase function: the BRDF of a point in the air.
// c is the cosine between the old direction of travel and the new one.
inline float phase(float c, float g) {
    float k = 1 + g * g - 2 * g * c;
    return (1 - g * g) / (4 * PI * k * std::sqrt(k));
}
inline Vec3 sample_phase(Vec3 d, float g, Vec2 u) {
    float c;
    if (std::fabs(g) < 1e-3f) c = 1 - 2 * u.x;
    else { float q = (1 - g * g) / (1 - g + 2 * g * u.x); c = (1 + g * g - q * q) / (2 * g); }
    float s = std::sqrt(std::max(0.0f, 1 - c * c)), phi = 2 * PI * u.y;
    return Frame(d).to_world({s * std::cos(phi), s * std::sin(phi), c});
}
//: end fog

//: begin trace_fog
Vec3 trace_fog(const Scene &sc, const Fog &fog, Ray ray, Sampler &s) {
    Vec3 L, beta(1), prev = ray.o;
    float pdf_dir = 0; bool specular = true;
    for (int depth = 0; depth < 64; depth++) {
        Hit h;
        bool found = sc.hit(ray, h);

        // How far does light get before meeting a droplet?
        float t0, t1;
        fog.span(ray, h.t, t0, t1);
        float t = t0 - std::log(1 - s.next1()) / fog.density();
        if (t < t1) {
            Vec3 p = ray.o + t * ray.d;
            beta *= fog.scatter / fog.density(); // the rest was absorbed
            LightSample ls;
            if (sample_light(sc, p, s, ls) && light_visible(sc, p, p, ls)) {
                float f = phase(dot(ray.d, ls.wi), fog.g);
                L += beta * f * ls.radiance * (fog.transmittance({p, ls.wi}, ls.dist) * power_heuristic(ls.pdf, f) / ls.pdf);
            }
            Vec3 d = sample_phase(ray.d, fog.g, s.next2());        // weight 1: perfectly sampled
            pdf_dir = phase(dot(ray.d, d), fog.g);
            specular = false; prev = p;
            ray = {p, d};
        } else {
            // Reached a surface. The chance of getting this far was exactly the
            // transmittance, so the two cancel and beta is unchanged.
            if (!found) break;
            if (dot(ray.d, h.n) < 0 && max_component(sc.mats[h.mat].emit) > 0)
                L += beta * sc.mats[h.mat].emit * (specular ? 1 : power_heuristic(pdf_dir, light_pdf(sc, prev, ray.d, &h)));
            Surface sf(sc, ray, h);
            LightSample ls;
            if (!is_specular(sf.m) && sample_light(sc, h.p, s, ls)) {
                Vec3 wi = sf.frame.to_local(ls.wi), f = bsdf_eval(sf.m, sf.wo, wi);
                if (max_component(f) > 0 && light_visible(sc, offset_point(sf.h, ls.wi), h.p, ls))
                    L += beta * f * ls.radiance * (wi.z * fog.transmittance({h.p, ls.wi}, ls.dist) * power_heuristic(ls.pdf, bsdf_pdf(sf.m, sf.wo, wi)) / ls.pdf);
            }
            BsdfSample bs;
            if (!bsdf_sample(sf.m, sf.wo, sf.front, s, bs)) break;
            Vec3 d = normalize(sf.frame.to_world(bs.wi));
            beta *= bs.weight; pdf_dir = bs.pdf; specular = bs.specular; prev = h.p;
            ray = {offset_point(sf.h, d), d};
        }
        if (depth >= 3) {
            float q = std::min(max_component(beta), 0.95f);
            if (s.next1() >= q) break;
            beta *= 1 / q;
        }
    }
    return L;
}
//: end trace_fog

int main() {
    auto shot = [&](const Scene &sc, Fog fog, int size, int spp) {
        Camera cam = cornell_camera();
        return render(size, size, quality(spp), [&](float x, float y, Sampler &s) {
            return trace_fog(sc, fog, cam.ray(x, y, 1, s), s);
        }, SOBOL);
    };
    Scene sc = cornell_room(Vec3(17, 12, 6));
    sc.sphere({-0.4f, 0.4f, -0.3f}, 0.4f, sc.add(plastic({0.7f, 0.7f, 0.72f}, 0.15f)));
    sc.sphere({0.42f, 0.3f, 0.3f}, 0.3f, sc.add(metal({0.95f, 0.64f, 0.54f}, 0.2f)));
    std::vector<Image> row;
    for (float d : {0.01f, 0.4f, 1.2f}) row.push_back(shot(sc, {0.05f * d, 0.95f * d, 0.3f}, 264, 2048));
    save(side_by_side(row), "out/15_density.png", 1, ACES);

    // A sunbeam: a very bright small lamp above a ceiling with slots cut in it.
    Scene b;
    int white = b.add(diffuse(Vec3(0.6f))), red = b.add(diffuse({0.5f, 0.07f, 0.05f})), blue = b.add(diffuse({0.07f, 0.16f, 0.42f}));
    b.quad({-1, 0, 1},  {2, 0, 0}, {0, 0, -2}, white);
    b.quad({-1, 0, -1}, {2, 0, 0}, {0, 2, 0},  white);
    b.quad({-1, 0, 1},  {0, 0, -2}, {0, 2, 0}, red);
    b.quad({1, 0, -1},  {0, 0, 2}, {0, 2, 0},  blue);
    float edges[] = {-1, -0.62f, -0.5f, -0.12f, 0.0f, 0.38f, 0.5f, 1};
    for (int i = 0; i < 8; i += 2) b.quad({edges[i], 2, -1}, {edges[i + 1] - edges[i], 0, 0}, {0, 0, 2}, white);
    b.sphere({-1.5f, 5.5f, 0.2f}, 0.1f, b.add(light(Vec3(1, 0.86f, 0.62f) * 9000.0f)));
    b.sphere({0.15f, 0.35f, 0.1f}, 0.35f, b.add(plastic({0.75f, 0.73f, 0.7f}, 0.2f)));
    save(shot(b, {0.01f, 0.33f, 0.45f}, 720, 4096), "out/15_beams.png", 1.7f, ACES);
}
