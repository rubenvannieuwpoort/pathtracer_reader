// denoise.h: an edge-avoiding "a trous" wavelet filter (Dammertz et al. 2010).
#pragma once
#include "integrator.h"

//: begin features
// Noise-free facts about what each pixel sees, used to find edges.
struct Features { Image albedo, normal, depth; };

inline Features render_features(const Scene &sc, const Camera &cam, int w, int h, int spp) {
    Features f = {Image(w, h), Image(w, h), Image(w, h)};
    #pragma omp parallel for schedule(dynamic, 1)
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            for (int i = 0; i < spp; i++) {
                Sampler s(y * w + x, i, SOBOL);
                Vec2 j = s.next2();
                Ray ray = cam.ray((x + j.x) / w, (y + j.y) / h, (float)w / h, s);
                Hit hit;
                Vec3 a(1), n, d(1e3f);
                if (sc.hit(ray, hit)) {
                    Surface sf(sc, ray, hit);
                    a = sf.m.type == GLASS || max_component(sf.m.emit) > 0 ? Vec3(1) : vmax(sf.m.color, Vec3(0.02f));
                    n = sf.frame.n; d = Vec3(hit.t);
                }
                f.albedo.at(x, y) += a / (float)spp; f.normal.at(x, y) += n / (float)spp; f.depth.at(x, y) += d / (float)spp;
            }
    return f;
}
//: end features

//: begin denoise
inline Image denoise(const Image &noisy, const Features &f, int passes = 5, float strength = 1) {
    int w = noisy.w, h = noisy.h;
    Image cur(w, h), next(w, h);
    for (size_t i = 0; i < cur.px.size(); i++) cur.px[i] = noisy.px[i] / f.albedo.px[i];   // blur the light, not the texture
    const float kernel[5] = {1 / 16.f, 1 / 4.f, 3 / 8.f, 1 / 4.f, 1 / 16.f};
    for (int pass = 0; pass < passes; pass++) {
        int step = 1 << pass;                    // same 5x5 kernel, with growing holes in it
        float sigma = 1.2f * strength / step;    // trust the colour more as it gets cleaner
        #pragma omp parallel for
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                Vec3 c0 = cur.at(x, y), n0 = f.normal.at(x, y), a0 = f.albedo.at(x, y), sum;
                float z0 = f.depth.at(x, y).x, l0 = std::log(1 + luminance(c0)), total = 0;
                for (int j = -2; j <= 2; j++)
                    for (int i = -2; i <= 2; i++) {
                        int px = x + i * step, py = y + j * step;
                        if (px < 0 || py < 0 || px >= w || py >= h) continue;
                        Vec3 c = cur.at(px, py), dn = f.normal.at(px, py) - n0, da = f.albedo.at(px, py) - a0;
                        float dl = std::log(1 + luminance(c)) - l0;
                        float dz = (f.depth.at(px, py).x - z0) / (0.02f * z0 * step + 1e-4f);
                        float wgt = kernel[i + 2] * kernel[j + 2] *
                                    std::exp(-dl * dl / (sigma * sigma) - dot(dn, dn) / 0.05f - dot(da, da) / 0.02f - dz * dz);
                        sum += c * wgt; total += wgt;
                    }
                next.at(x, y) = sum / total;
            }
        std::swap(cur, next);
    }
    for (size_t i = 0; i < cur.px.size(); i++) cur.px[i] *= f.albedo.px[i];
    return cur;
}
//: end denoise
