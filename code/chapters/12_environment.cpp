// Chapter 12: light from everywhere.
#include "../pt/texture.h"
#include "studio.h"

void tiles(Hit &h, Material &m) {
    bool odd = ((int)std::floor(h.p.x * 0.9f) + (int)std::floor(h.p.z * 0.9f)) & 1;
    m.color = (odd ? Vec3(0.62f, 0.58f, 0.52f) : Vec3(0.36f, 0.33f, 0.30f)) * (0.85f + 0.3f * fbm(h.p * 5.0f, 4));
}

int main(int argc, char **argv) {
    Scene sc;
    Material ground = diffuse(Vec3(0.5f)); ground.texture = tiles;
    sc.quad({-200, 0, 200}, {400, 0, 0}, {0, 0, -400}, sc.add(ground));
    sc.mesh(torus_knot(2, 3, 0.2f, 1500, 96), {0, 0.68f, 0}, 1, 0.5f, sc.add(plastic({0.7f, 0.1f, 0.06f}, 0.2f)));
    sc.sphere({-2.1f, 0.6f, 0.2f}, 0.6f, sc.add(metal(Vec3(0.95f), 0)));
    sc.sphere({2.1f, 0.6f, 0.2f}, 0.6f, sc.add(diffuse(Vec3(0.75f))));
    sc.build();
    Camera cam; cam.pos = {0, 2.1f, 8}; cam.look_at = {0, 0.75f, 0}; cam.fov = 26;

    if (argc > 1) {                              // ./build/12_environment sky.hdr
        Env e;
        if (!load_hdr(argv[1], e.img)) { fprintf(stderr, "cannot read %s as a Radiance .hdr\n", argv[1]); return 1; }
        e.build(); sc.env = &e;
        save(render_scene(sc, cam, 800, 450, quality(1024)), "out/12_custom.png", 1, ACES);
        return 0;
    }

//: begin skies
    Env noon = make_env(2048, 1024, [](Vec3 d) {
        return simple_sky(d, normalize(Vec3(-0.5f, 0.9f, 0.5f)), Vec3(2.4f, 2.2f, 1.9f), 0.01f);
    });
    Env dusk = make_env(2048, 1024, [](Vec3 d) {
        Vec3 warm = lerp(Vec3(1.0f, 0.45f, 0.18f), Vec3(0.10f, 0.14f, 0.35f), std::pow(std::max(d.y, 0.0f), 0.4f));
        return warm * 0.35f + simple_sky(d, normalize(Vec3(-0.8f, 0.16f, -0.35f)), Vec3(3.2f, 1.3f, 0.45f), 0.02f) * 0.35f;
    });
//: end skies
    TraceOptions calm; calm.clamp = 12;          // see "Fireflies" in the text
    sc.env = &noon; save(render_scene(sc, cam, 800, 450, quality(2048), calm), "out/12_noon.png", 0.42f, ACES);
    sc.env = &dusk; Image a = render_scene(sc, cam, 398, 224, quality(4096), calm);
    sc.env = &studio_env(); Image b = render_scene(sc, cam, 398, 224, quality(4096), calm);
    for (auto &p : a.px) p *= 1.6f;
    save(side_by_side({a, b}), "out/12_moods.png", 1, ACES);

    sc.env = &noon;
    Image ref = render_scene(sc, cam, 264, 200, quality(16384));
    std::vector<Image> row;
    for (Strategy st : {BSDF_ONLY, LIGHT_ONLY, MIS}) {
        TraceOptions o; o.strategy = st;
        row.push_back(render_scene(sc, cam, 264, 200, 32, o));
        printf("strategy %d: relative squared error %.3f\n", (int)st, rel_mse(row.back(), ref));
    }
    save(side_by_side(row), "out/12_strategies.png", 0.42f, ACES);
}
