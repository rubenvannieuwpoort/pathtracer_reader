// camera.h: where the rays start, and the loop over pixels.
#pragma once
#include <chrono>
#include "image.h"
#include "sampler.h"
#include "shapes.h"

//: begin camera
struct Camera {
    Vec3 pos, look_at = Vec3(0, 0, 0);
    float fov = 40;                              // vertical, in degrees
    float lens_radius = 0;                       // 0 = pinhole: everything is sharp
    float focus = 0;                             // distance in focus, 0 = at look_at
    int blades = 0;                              // 0 = round aperture, n = polygon

    // x and y run over [0, 1) from the top left corner of the image.
    Ray ray(float x, float y, float aspect, Sampler &s) const {
        Vec3 f = normalize(look_at - pos);                         // forward
        Vec3 r = normalize(cross(f, Vec3(0, 1, 0))), u = cross(r, f);   // right, up
        float h = std::tan(fov * PI / 360);
        Vec3 d = f + r * ((2 * x - 1) * h * aspect) + u * ((1 - 2 * y) * h);
        if (lens_radius <= 0) return {pos, normalize(d)};
        float dist = focus > 0 ? focus : length(look_at - pos);
        Vec3 target = pos + d * dist;            // d reaches 1 unit forward, so this is on the focal plane
        Vec2 l = sample_aperture(s);
        Vec3 o = pos + (r * l.x + u * l.y) * lens_radius;
        return {o, normalize(target - o)};
    }
    Vec2 sample_aperture(Sampler &s) const {
        if (blades < 3) return sample_disk(s.next2());
        int i = std::min(blades - 1, (int)(s.next1() * blades));   // one triangle of the polygon
        Vec2 u = s.next2();
        float a = std::sqrt(u.x), b = u.y * a;
        float p0 = 2 * PI * i / blades + 0.3f, p1 = 2 * PI * (i + 1) / blades + 0.3f;
        return {(a - b) * std::cos(p0) + b * std::cos(p1), (a - b) * std::sin(p0) + b * std::sin(p1)};
    }
};
//: end camera

// `QUALITY=0.1 make ch04` renders with a tenth of the samples.
inline int quality(int spp) {
    const char *q = getenv("QUALITY");
    return std::max(1, (int)(spp * (q ? atof(q) : 1.0)));
}

inline double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

//: begin render
// Calls shade(x, y, sampler) spp times per pixel and averages. x and y are in
// [0, 1), jittered inside the pixel, which is what smooths the edges.
template <class F> Image render(int w, int h, int spp, F shade, SamplerKind kind = RANDOM) {
    Image img(w, h);
    double t0 = now();
    #pragma omp parallel for schedule(dynamic, 1)
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            Vec3 sum;
            for (int i = 0; i < spp; i++) {
                Sampler s(y * w + x, i, kind);
                Vec2 j = s.next2();
                sum += shade((x + j.x) / w, (y + j.y) / h, s);
            }
            img.at(x, y) = sum / (float)spp;
        }
    printf("  %dx%d, %d samples per pixel: %.1f s\n", w, h, spp, now() - t0);
    fflush(stdout);
    return img;
}
//: end render
