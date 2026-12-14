// Chapter 11: textures.
#include "../pt/texture.h"
#include "studio.h"

//: begin materials
void marble_texture(Hit &h, Material &m) {
    m.color = marble(h.p * 1.6f, {0.86f, 0.85f, 0.82f}, {0.16f, 0.17f, 0.20f});
}
void wood_texture(Hit &h, Material &m) {
    m.color = wood(h.p, {0.46f, 0.25f, 0.11f}, {0.17f, 0.075f, 0.03f});
    m.roughness = 0.38f + 0.25f * fbm(Vec3(h.p.x * 4, h.p.y * 60, h.p.z * 60), 2);
}
// Painted iron: where the noise is high the paint is gone, and rust is left.
int detail = 3;                                  // 1: colour, 2: + roughness, 3: + bumps
void rust_texture(Hit &h, Material &m) {
    auto wear = [](Vec3 p) { return smoothstep(0.52f, 0.56f, fbm(p * 2.2f, 6)); };
    float w = wear(h.p), grain = fbm(h.p * 14.0f, 4);
    Vec3 rust = lerp(Vec3(0.12f, 0.035f, 0.015f), Vec3(0.45f, 0.17f, 0.05f), grain);
    m.color = lerp(Vec3(0.05f, 0.22f, 0.25f), rust, w);
    if (detail >= 2) m.roughness = lerp(0.18f, 0.85f, w);
    if (detail >= 3) bump(h, [&](Vec3 p) { return -0.012f * wear(p) + wear(p) * 0.015f * fbm(p * 22.0f, 4); });
}
void hammered_texture(Hit &h, Material &) {
    bump(h, [](Vec3 p) { return 0.035f * noise(p * 9.0f); });
}
//: end materials

int main() {
    Scene sc; sc.env = &studio_env();
    Material m = plastic(Vec3(0.5f), 0.4f);
    m.texture = wood_texture;
    sc.quad({-40, 0, 20}, {80, 0, 0}, {0, 0, -80}, sc.add(m));
    m = plastic(Vec3(1), 0.08f); m.texture = marble_texture;                         sc.sphere({-1.15f, 0.5f, 0}, 0.5f, sc.add(m));
    m = plastic(Vec3(1), 0.3f);  m.texture = rust_texture;                           sc.sphere({0, 0.5f, 0}, 0.5f, sc.add(m));
    m = metal({0.95f, 0.64f, 0.54f}, 0.18f); m.texture = hammered_texture;           sc.sphere({1.15f, 0.5f, 0}, 0.5f, sc.add(m));
    Camera cam; cam.pos = {0, 1.9f, 6}; cam.look_at = {0, 0.42f, 0}; cam.fov = 16.5f;
    save(render_scene(sc, cam, 800, 400, quality(2048)), "out/11_textures.png", 1, ACES);

    cam.look_at = {0, 0.5f, 0}; cam.fov = 11.5f;
    std::vector<Image> row;
    for (detail = 1; detail <= 3; detail++) row.push_back(render_scene(sc, cam, 264, 264, quality(2048)));
    save(side_by_side(row), "out/11_layers.png", 1, ACES);
}
