// Chapter 16: cheating, carefully.
#include "../pt/denoise.h"
#include "../pt/texture.h"
#include "studio.h"

void checks(Hit &h, Material &m) {
    bool odd = ((int)std::floor(h.p.x * 2.5f) + (int)std::floor(h.p.z * 2.5f)) & 1;
    m.color = odd ? Vec3(0.7f, 0.66f, 0.6f) : Vec3(0.2f, 0.1f, 0.06f);
}
void marbled(Hit &h, Material &m) { m.color = marble(h.p * 1.6f, {0.86f, 0.85f, 0.82f}, {0.16f, 0.17f, 0.20f}); }

int main() {
    Scene sc; sc.env = &studio_env();
    Material f = plastic(Vec3(0.5f), 0.35f); f.texture = checks;
    sc.quad({-40, 0, 20}, {80, 0, 0}, {0, 0, -80}, sc.add(f));
    Material m = plastic(Vec3(1), 0.15f); m.texture = marbled;
    sc.sphere({-1.2f, 0.6f, 0.3f}, 0.6f, sc.add(m));
    sc.sphere({1.25f, 0.6f, 0.3f}, 0.6f, sc.add(diffuse({0.2f, 0.45f, 0.3f})));
    sc.mesh(torus_knot(2, 3, 0.2f, 1500, 96), {0, 0.75f, -1.2f}, 0.9f, 0.5f, sc.add(metal({1, 0.78f, 0.34f}, 0.35f)));
    sc.build();
    Camera cam; cam.pos = {0, 2.1f, 7}; cam.look_at = {0, 0.6f, 0}; cam.fov = 24;
    const int W = 800, H = 450;

    Image noisy = render_scene(sc, cam, W, H, 8, {}, SOBOL);
    Image ref = render_scene(sc, cam, W, H, quality(4096), {}, SOBOL);
    Features feat = render_features(sc, cam, W, H, 8);
    double t0 = now();
    Image clean = denoise(noisy, feat);
    printf("denoised in %.2f s; relative squared error %.4f -> %.4f\n", now() - t0, rel_mse(noisy, ref), rel_mse(clean, ref));
    for (int spp = 16; spp <= 512; spp *= 2) {
        Image more = render_scene(sc, cam, W, H, spp, {}, SOBOL);
        printf("  %d samples without denoising: %.4f\n", spp, rel_mse(more, ref));
    }
    save(noisy, "out/16_noisy.png", 1, ACES); save(clean, "out/16_denoised.png", 1, ACES); save(ref, "out/16_reference.png", 1, ACES);

    Image n = feat.normal, d = feat.depth;
    for (auto &p : n.px) p = p * 0.5f + Vec3(0.5f);
    for (auto &p : d.px) p = Vec3(clampf(1.6f - p.x / 9, 0, 1));
    auto half = [](const Image &s) { Image o(s.w / 3, s.h / 3); for (int y = 0; y < o.h; y++) for (int x = 0; x < o.w; x++) o.at(x, y) = s.at(3 * x + 1, 3 * y + 1); return o; };
    save(side_by_side({half(feat.albedo), half(n), half(d)}, 3), "out/16_features.png");
    int cx = 60, cy = 150;
    save(side_by_side({crop(noisy, cx, cy, 88, 88, 3), crop(clean, cx, cy, 88, 88, 3), crop(ref, cx, cy, 88, 88, 3)}), "out/16_crop.png", 1, ACES);
}
