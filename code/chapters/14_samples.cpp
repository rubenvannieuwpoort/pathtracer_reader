// Chapter 14: better random numbers.
#include "cornell.h"

int main() {
    FILE *f = fopen("out/14_points.csv", "w");
    fprintf(f, "rx,ry,sx,sy,ox,oy\n");
    for (int i = 0; i < 256; i++) {
        Vec2 r = Sampler(5, i).next2(), o = Sampler(5, i, SOBOL).next2();
        fprintf(f, "%g,%g,%g,%g,%g,%g\n", r.x, r.y, to_unit_float(sobol_x(i)), to_unit_float(sobol_y(i)), o.x, o.y);
    }
    fclose(f);

    // A scene where sampling matters: soft shadows and a wide open lens.
    Scene sc = cornell_room(Vec3(17, 12, 6) * 0.4f, 0.9f);
    sc.sphere({-0.4f, 0.35f, -0.4f}, 0.35f, sc.add(plastic({0.2f, 0.35f, 0.7f}, 0.25f)));
    sc.sphere({0.35f, 0.3f, 0.35f}, 0.3f, sc.add(metal({1, 0.78f, 0.34f}, 0.35f)));
    Camera cam = cornell_camera(); cam.lens_radius = 0.12f; cam.focus = 4.55f;

    Image ref = render_scene(sc, cam, 264, 264, quality(32768), {}, SOBOL);
    f = fopen("out/14_error.csv", "w");
    fprintf(f, "spp,random,sobol\n");
    for (int spp = 1; spp <= 1024; spp *= 2) {
        double e[2];
        for (int k = 0; k < 2; k++) e[k] = rel_mse(render_scene(sc, cam, 264, 264, spp, {}, (SamplerKind)k), ref);
        fprintf(f, "%d,%g,%g\n", spp, e[0], e[1]);
        printf("%5d spp: random %.5f  sobol %.5f  ratio %.2f\n", spp, e[0], e[1], e[0] / e[1]);
    }
    fclose(f);
    save(render_scene(sc, cam, 398, 398, 16, {}, RANDOM), "out/14_random.png", 1, ACES);
    save(render_scene(sc, cam, 398, 398, 16, {}, SOBOL), "out/14_sobol.png", 1, ACES);
}
