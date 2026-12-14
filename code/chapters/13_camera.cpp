// Chapter 13: a camera with a lens, and film.
#include "../pt/texture.h"
#include "studio.h"

void planks(Hit &h, Material &m) { m.color = wood(h.p, {0.46f, 0.25f, 0.11f}, {0.17f, 0.075f, 0.03f}); }

int main() {
    // A dark room with small lamps far away, which a lens turns into discs.
    Env night = make_env(4096, 2048, [](Vec3 d) {
        Vec3 c = lerp(Vec3(0.05f, 0.045f, 0.06f), Vec3(0.015f, 0.018f, 0.035f), clampf(d.y + 0.2f, 0, 1));
        Frame key(normalize(Vec3(-0.8f, 0.8f, 0.9f)));
        Vec3 l = key.to_local(d);
        if (l.z > 0 && std::fabs(l.x / l.z) < 0.45f && std::fabs(l.y / l.z) < 0.45f) c += Vec3(7, 6.2f, 5.2f);
        for (int i = 0; i < 46; i++) {
            Sampler s(500 + i, 0);
            float az = (s.next1() - 0.5f) * 1.5f, el = 0.015f + 0.24f * s.next1() * s.next1(), hue = s.next1();
            Vec3 at = normalize(Vec3(std::sin(az), el, -std::cos(az)));
            if (dot(d, at) > std::cos(0.008f)) c += lerp(Vec3(1, 0.45f, 0.12f), hue > 0.75f ? Vec3(0.3f, 0.6f, 1) : Vec3(1, 0.85f, 0.6f), hue) * 24.0f;
        }
        return c;
    });
    Scene sc; sc.env = &night;
    Material table = plastic(Vec3(1), 0.3f); table.texture = planks;
    sc.quad({-8, 0, 6}, {16, 0, 0}, {0, 0, -14}, sc.add(table));
    Vec3 cols[] = {{0.7f, 0.08f, 0.05f}, {0.85f, 0.5f, 0.05f}, {0.1f, 0.4f, 0.15f}, {0.05f, 0.2f, 0.6f}, {0.4f, 0.1f, 0.45f}};
    for (int i = 0; i < 5; i++) sc.sphere({-1.5f + 0.85f * i, 0.4f, 1.6f - 1.5f * i}, 0.4f, sc.add(plastic(cols[i], 0.08f)));
    Camera cam; cam.pos = {0, 0.95f, 6}; cam.look_at = {0, 0.62f, 0}; cam.fov = 24;
    cam.focus = 5.9f;

    std::vector<Image> row;
    for (float r : {0.0f, 0.05f, 0.16f}) { cam.lens_radius = r; row.push_back(render_scene(sc, cam, 264, 200, quality(4096))); }
    save(side_by_side(row), "out/13_aperture.png", 1.3f, ACES);
    cam.lens_radius = 0.12f; cam.blades = 6;
    save(render_scene(sc, cam, 800, 450, quality(4096)), "out/13_bokeh.png", 1.3f, ACES);

    // One bright scene through five tone curves.
    Scene t;
    Env dim = make_env(64, 32, [](Vec3 d) { return Vec3(0.25f, 0.27f, 0.3f) * (0.7f + 0.5f * d.y); });
    t.env = &dim;
    t.quad({-40, 0, 20}, {80, 0, 0}, {0, 0, -80}, t.add(diffuse(Vec3(0.5f))));
    Vec3 hues[] = {{1, 0.06f, 0.03f}, {1, 0.45f, 0.03f}, {0.05f, 0.8f, 0.1f}, {0.04f, 0.12f, 1}};
    for (int i = 0; i < 4; i++) {                // each colour as a dark, a lit and a glowing ball
        t.sphere({(i - 1.5f) * 0.9f, 0.35f, 0.9f}, 0.35f, t.add(plastic(hues[i] * 0.8f, 0.25f)));
        t.sphere({(i - 1.5f) * 0.9f, 0.35f, -0.4f}, 0.35f, t.add(light(hues[i] * 9.0f)));
    }
    Camera c2; c2.pos = {0, 3.2f, 6}; c2.look_at = {0, 0.25f, 0.2f}; c2.fov = 26;
    Image hdr = render_scene(t, c2, 528, 396, quality(2048));
    ToneMap maps[] = {CLAMP, REINHARD, ACES, NEUTRAL, AGX};
    const char *names[] = {"clamp", "reinhard", "aces", "neutral", "agx"};
    for (int i = 0; i < 5; i++) save(hdr, std::string("out/13_tone_") + names[i] + ".png", 1, maps[i]);

    FILE *f = fopen("out/13_tone.csv", "w");
    fprintf(f, "stops,clamp,reinhard,aces,neutral,agx\n");
    for (float s = -6; s <= 6.01f; s += 0.1f) {
        fprintf(f, "%g", s);
        for (ToneMap m : maps) fprintf(f, ",%g", srgb_encode(tone_map(Vec3(0.18f * std::exp2(s)), m).y));
        fprintf(f, "\n");
    }
    fclose(f);
}
