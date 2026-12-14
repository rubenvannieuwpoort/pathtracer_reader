// env.h: light arriving from infinitely far away, stored as an image.
#pragma once
#include "image.h"
#include "sampler.h"

//: begin env
// A latitude-longitude map: x is the compass direction, y runs from straight
// up (top row) to straight down (bottom row).
struct Env {
    Image img;
    std::vector<float> row_cdf, col_cdf;         // cumulative sums for sampling
    double total = 0;

    static Vec2 dir_to_uv(Vec3 d) { return {std::atan2(d.z, d.x) / (2 * PI) + 0.5f, std::acos(clampf(d.y, -1, 1)) / PI}; }
    static Vec3 uv_to_dir(Vec2 uv) {
        float phi = (uv.x - 0.5f) * 2 * PI, th = uv.y * PI;
        return {std::sin(th) * std::cos(phi), std::cos(th), std::sin(th) * std::sin(phi)};
    }

    // How often to pick a pixel: its brightness, times sin(theta) because rows
    // near the poles cover less sky. The small floor keeps every pdf above 0.
    float weight(int x, int y) const { return (luminance(img.at(x, y)) + floor_) * std::sin(PI * (y + 0.5f) / img.h); }

    void build() {
        int w = img.w, h = img.h;
        double sum = 0;
        for (auto &p : img.px) sum += luminance(p);
        floor_ = float(0.01 * sum / img.px.size() + 1e-9);
        row_cdf.assign(h + 1, 0);
        col_cdf.assign((size_t)(w + 1) * h, 0);
        std::vector<double> rows(h);
        total = 0;
        for (int y = 0; y < h; y++) {
            double r = 0;
            for (int x = 0; x < w; x++) r += weight(x, y);
            double c = 0;
            for (int x = 0; x < w; x++) { c += weight(x, y); col_cdf[(size_t)y * (w + 1) + x + 1] = float(c / r); }
            rows[y] = r; total += r;
        }
        double c = 0;
        for (int y = 0; y < h; y++) { c += rows[y]; row_cdf[y + 1] = float(c / total); }
    }

    void pixel_of(Vec3 d, int &x, int &y) const {
        Vec2 uv = dir_to_uv(d);
        x = std::min(img.w - 1, (int)(uv.x * img.w)); y = std::min(img.h - 1, (int)(uv.y * img.h));
    }
    Vec3 radiance(Vec3 d) const { int x, y; pixel_of(d, x, y); return img.at(x, y); }

    // Density per unit solid angle: (chance of the pixel) / (its solid angle).
    float pdf(Vec3 d) const {
        int x, y; pixel_of(d, x, y);
        float sin_th = std::sqrt(std::max(1e-12f, 1 - d.y * d.y));
        return float(weight(x, y) / total) * img.w * img.h / (2 * PI * PI * sin_th);
    }

    // Find the row, then the column, whose slice of the cumulative sum holds u.
    Vec3 sample(Vec2 u) const {
        auto find = [](const float *cdf, int n, float u, float &frac) {
            int i = std::min(n - 1, std::max(0, int(std::upper_bound(cdf, cdf + n + 1, u) - cdf) - 1));
            frac = clampf((u - cdf[i]) / std::max(1e-12f, cdf[i + 1] - cdf[i]), 0, 0.9999f);
            return i;
        };
        float fy, fx;
        int y = find(row_cdf.data(), img.h, u.x, fy);
        int x = find(&col_cdf[(size_t)y * (img.w + 1)], img.w, u.y, fx);
        return uv_to_dir({(x + fx) / img.w, (y + fy) / img.h});
    }
private:
    float floor_ = 0;
};
//: end env

// Fill a map from any function of direction.
template <class F> Env make_env(int w, int h, F f) {
    Env e;
    e.img = Image(w, h);
    #pragma omp parallel for
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) e.img.at(x, y) = f(Env::uv_to_dir({(x + 0.5f) / w, (y + 0.5f) / h}));
    e.build();
    return e;
}

//: begin sky
// An artist's clear sky: not physically derived, but the right colours in the
// right places. `sun_radius` is in radians; the real sun's is 0.0047.
inline Vec3 simple_sky(Vec3 d, Vec3 sun, Vec3 sun_color, float sun_radius) {
    float up = std::max(d.y, 0.0f);
    Vec3 c = lerp(Vec3(0.75f, 0.85f, 1.0f), Vec3(0.12f, 0.28f, 0.75f), std::pow(up, 0.45f));
    float s = std::max(0.0f, dot(d, sun));
    c += sun_color * (0.25f * std::pow(s, 8.0f) + 0.6f * std::pow(s, 200.0f)) * 0.5f;   // glow
    if (d.y < 0) c = lerp(c, Vec3(0.18f, 0.16f, 0.14f), smoothstep(0, -0.05f, d.y));    // ground
    if (s > std::cos(sun_radius)) c += sun_color * (1.2f / sqr(sun_radius));            // same power at any size
    return c;
}
//: end sky
