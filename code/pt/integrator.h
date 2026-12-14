// integrator.h: the finished path tracer, as built up in chapters 4 to 9.
#pragma once
#include "camera.h"
#include "lights.h"

enum Strategy { BSDF_ONLY, LIGHT_ONLY, MIS };

struct TraceOptions {
    int max_depth = 64;
    Strategy strategy = MIS;
    float clamp = INF;                           // cap on indirect contributions; biased, see chapter 16
};

//: begin heuristic
inline float power_heuristic(float a, float b) {
    if (a <= 0) return 0;
    float r = b / a;                             // this form cannot overflow
    return 1 / (1 + r * r);
}
//: end heuristic

//: begin surface
// Everything the integrator needs to know about a hit point.
struct Surface {
    Hit h;
    Material m;
    Frame frame;                                 // z points to the side we came from
    Vec3 wo;                                     // local
    bool front;

    Surface(const Scene &sc, const Ray &ray, const Hit &hit) : h(hit), m(sc.mats[hit.mat]), frame(hit.n) {
        if (m.texture) m.texture(h, m);          // may change colour, roughness, normal...
        front = dot(ray.d, h.n) < 0;
        Vec3 n = front ? h.n : -h.n, ns = front ? h.ns : -h.ns;
        if (dot(-ray.d, ns) <= 1e-4f) ns = n;    // a smoothed normal facing away from us: ignore it
        frame = Frame(ns);
        wo = frame.to_local(-ray.d);
    }
    // Shading and geometric normals must agree on which side w is.
    bool consistent(Vec3 w_world, Vec3 w_local) const { return (dot(w_world, h.n) > 0) == ((w_local.z > 0) == front); }
};
//: end surface

//: begin trace
inline Vec3 trace(const Scene &sc, Ray ray, Sampler &s, const TraceOptions &opt = {}) {
    Vec3 L, beta(1);                             // light gathered, and path throughput
    float pdf_bsdf = 0;                          // density of the direction we are travelling in
    bool specular = true;                        // was the last bounce a perfect mirror or glass?
    Vec3 prev = ray.o;                           // where it happened

    for (int depth = 0; depth < opt.max_depth; depth++) {
        auto add = [&](Vec3 c) {
            float m = max_component(c);
            if (depth > 1 && m > opt.clamp) c *= opt.clamp / m;
            L += c;
        };
        Hit h;
        bool found = sc.hit(ray, h);

        // 1. Light we ran into by following the BSDF.
        Vec3 emit = !found ? (sc.env ? sc.env->radiance(ray.d) : Vec3(0))
                           : (dot(ray.d, h.n) < 0 ? sc.mats[h.mat].emit : Vec3(0));
        if (max_component(emit) > 0) {
            float w = 1;
            if (!specular && opt.strategy != BSDF_ONLY) {
                float pdf_light = light_pdf(sc, prev, ray.d, found ? &h : nullptr);
                w = opt.strategy == MIS ? power_heuristic(pdf_bsdf, pdf_light) : (pdf_light > 0 ? 0 : 1);
            }
            add(beta * emit * w);
        }
        if (!found) break;

        Surface sf(sc, ray, h);
        if (sf.m.type == GLASS && !sf.front) beta *= vexp(-sf.m.absorb * h.t);   // Beer's law

        // 2. Light we aim for on purpose.
        if (!is_specular(sf.m) && opt.strategy != BSDF_ONLY) {
            LightSample ls;
            if (sample_light(sc, h.p, s, ls)) {
                Vec3 wi = sf.frame.to_local(ls.wi);
                Vec3 f = bsdf_eval(sf.m, sf.wo, wi);
                if (max_component(f) > 0 && sf.consistent(ls.wi, wi) &&
                    light_visible(sc, offset_point(sf.h, ls.wi), h.p, ls)) {
                    float w = opt.strategy == MIS ? power_heuristic(ls.pdf, bsdf_pdf(sf.m, sf.wo, wi)) : 1;
                    add(beta * f * ls.radiance * (wi.z * w / ls.pdf));
                }
            }
        }

        // 3. Choose where to go next.
        BsdfSample bs;
        if (!bsdf_sample(sf.m, sf.wo, sf.front, s, bs)) break;
        Vec3 d = normalize(sf.frame.to_world(bs.wi));
        if (!sf.consistent(d, bs.wi)) break;
        beta *= bs.weight;
        pdf_bsdf = bs.pdf;
        specular = bs.specular;
        prev = h.p;
        ray = {offset_point(sf.h, d), d};

        // 4. Russian roulette.
        if (depth >= 3) {
            float q = std::min(max_component(beta), 0.95f);
            if (s.next1() >= q) break;
            beta *= 1 / q;
        }
    }
    return L;
}
//: end trace

inline Image render_scene(const Scene &sc, const Camera &cam, int w, int h, int spp,
                          const TraceOptions &opt = {}, SamplerKind kind = RANDOM) {
    return render(w, h, spp, [&](float x, float y, Sampler &s) {
        return trace(sc, cam.ray(x, y, (float)w / h, s), s, opt);
    }, kind);
}
