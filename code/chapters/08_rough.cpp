// Chapter 8: rough surfaces.
#include "studio.h"

Scene row_of(const std::vector<Material> &mats) {
    Scene sc; sc.env = &studio_env();
    sc.quad({-40, 0, 20}, {80, 0, 0}, {0, 0, -80}, sc.add(plastic({0.3f, 0.3f, 0.32f}, 0.5f)));
    int n = (int)mats.size();
    for (int i = 0; i < n; i++) sc.sphere({(i - (n - 1) / 2.0f) * 1.12f, 0.5f, 0}, 0.5f, sc.add(mats[i]));
    return sc;
}

int main() {
    Camera cam; cam.pos = {0, 1.6f, 8}; cam.look_at = {0, 0.45f, 0}; cam.fov = 10.4f;
    std::vector<Material> m;
    Vec3 gold(1.0f, 0.78f, 0.34f), copper(0.95f, 0.64f, 0.54f), silver(0.97f, 0.96f, 0.91f), iron(0.56f, 0.57f, 0.58f);

    for (float r : {0.0f, 0.15f, 0.3f, 0.5f, 0.7f, 1.0f}) m.push_back(metal(gold, r));
    save(render_scene(row_of(m), cam, 800, 170, quality(2048)), "out/08_metal.png", 1, ACES);
    m.clear();
    for (float r : {0.0f, 0.15f, 0.3f, 0.5f, 0.7f, 1.0f}) m.push_back(plastic({0.55f, 0.03f, 0.04f}, r));
    save(render_scene(row_of(m), cam, 800, 170, quality(2048)), "out/08_plastic.png", 1, ACES);
    m = {metal(silver, 0.25f), metal(gold, 0.25f), metal(copper, 0.25f), metal(iron, 0.25f), plastic({0.02f, 0.02f, 0.025f}, 0.1f), plastic({0.85f, 0.83f, 0.78f}, 0.2f)};
    save(render_scene(row_of(m), cam, 800, 170, quality(2048)), "out/08_presets.png", 1, ACES);

    // White furnace: white metals in a uniform world, without and with compensation.
    Env grey = make_env(16, 8, [](Vec3) { return Vec3(0.5f); });
    Scene fur; fur.env = &grey;
    for (int i = 0; i < 6; i++) fur.sphere({(i - 2.5f) * 1.12f, 0.5f, 0}, 0.48f, fur.add(metal(Vec3(1), std::max(0.2f * i, 0.1f))));
    g_energy_compensation = false; Image a = render_scene(fur, cam, 800, 130, quality(512));
    g_energy_compensation = true;  Image b = render_scene(fur, cam, 800, 130, quality(512));
    save(a, "out/08_furnace_loss.png"); save(b, "out/08_furnace_fixed.png");

    FILE *f = fopen("out/08_ggx.csv", "w");
    fprintf(f, "deg,r2,r4,r6,r8\n");
    for (int d = 0; d <= 90; d++) {
        Vec3 h(std::sin(d * PI / 180), 0, std::cos(d * PI / 180));
        fprintf(f, "%d,%g,%g,%g,%g\n", d, ggx_d(h, ggx_alpha(0.2f)), ggx_d(h, ggx_alpha(0.4f)), ggx_d(h, ggx_alpha(0.6f)), ggx_d(h, ggx_alpha(0.8f)));
    }
    fclose(f);
}
