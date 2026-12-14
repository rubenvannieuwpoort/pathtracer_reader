// Chapter 7: mirrors and glass.
#include "cornell.h"

int main() {
    Camera cam = cornell_camera();
    {
        Scene sc = cornell_room(Vec3(17, 12, 6) * 0.65f, 0.7f);
        sc.sphere({-0.42f, 0.42f, -0.35f}, 0.42f, sc.add(metal(Vec3(0.95f), 0)));
        sc.sphere({0.42f, 0.42f, 0.3f}, 0.42f, sc.add(glass(1.5f)));
        save(render_scene(sc, cam, 720, 720, quality(16384)), "out/07_cornell.png", 1, ACES);
    }
    {
        // Left to right: no refraction, water, glass, diamond, then tinted glass.
        Env env = make_env(1024, 512, [](Vec3 d) {
            float stripes = std::fabs(d.x) < 0.75f && d.y > 0.25f && d.y < 0.75f && d.z > 0 ? 4.0f : 0.0f;
            return lerp(Vec3(0.35f, 0.38f, 0.42f), Vec3(0.9f, 0.95f, 1.0f), clampf(d.y * 0.5f + 0.5f, 0, 1)) + Vec3(stripes);
        });
        Scene sc; sc.env = &env;
        Material checks = diffuse(Vec3(1));
        checks.texture = [](Hit &h, Material &m) {
            bool odd = ((int)std::floor(h.p.x * 2) + (int)std::floor(h.p.z * 2)) & 1;
            m.color = odd ? Vec3(0.75f) : Vec3(0.12f, 0.16f, 0.25f);
        };
        sc.quad({-40, 0, 20}, {80, 0, 0}, {0, 0, -80}, sc.add(checks));
        Material kinds[] = {glass(1.02f), glass(1.33f), glass(1.5f), glass(2.4f), glass(1.5f, {0.25f, 0.9f, 1.4f})};
        for (int i = 0; i < 5; i++) sc.sphere({(i - 2) * 1.12f, 0.5f, 0}, 0.5f, sc.add(kinds[i]));
        Camera c; c.pos = {0, 1.7f, 8}; c.look_at = {0, 0.42f, 0}; c.fov = 15;
        save(render_scene(sc, c, 800, 266, quality(4096)), "out/07_ior.png", 0.9f, ACES);
    }
    FILE *f = fopen("out/07_fresnel.csv", "w");
    fprintf(f, "deg,into_glass,out_of_glass,gold_r\n");
    for (int d = 0; d <= 90; d++) {
        float c = std::cos(d * PI / 180);
        fprintf(f, "%d,%g,%g,%g\n", d, fresnel_dielectric(c, 1.5f), fresnel_dielectric(c, 1 / 1.5f), fresnel_schlick(c, Vec3(1, 0.78f, 0.34f)).z);
    }
    fclose(f);
}
