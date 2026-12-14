// Chapter 17: shapes made of nothing but a distance function.
#include "../pt/texture.h"
#include "studio.h"

//: begin sdf_shapes
float sd_sphere(Vec3 p, float r) { return length(p) - r; }
float sd_box(Vec3 p, Vec3 b) {                   // Quilez; b is half the size
    Vec3 q(std::fabs(p.x) - b.x, std::fabs(p.y) - b.y, std::fabs(p.z) - b.z);
    return length(vmax(q, Vec3(0))) + std::min(max_component(q), 0.0f);
}
float sd_cylinder(float a, float b, float r) { return std::hypot(a, b) - r; }
float smooth_min(float a, float b, float k) {    // a union with a soft seam
    float h = std::max(k - std::fabs(a - b), 0.0f) / k;
    return std::min(a, b) - h * h * k * 0.25f;
}

// The textbook shape: a rounded cube and a ball, with three holes drilled out.
float csg(Vec3 p) {
    float body = std::max(sd_box(p, Vec3(0.7f)) - 0.05f, sd_sphere(p, 1.0f));
    float holes = std::min(sd_cylinder(p.x, p.y, 0.42f), std::min(sd_cylinder(p.y, p.z, 0.42f), sd_cylinder(p.z, p.x, 0.42f)));
    return std::max(body, -holes);
}
float blob(Vec3 p) {
    float d = sd_sphere(p - Vec3(0, -0.25f, 0), 0.55f);
    d = smooth_min(d, sd_sphere(p - Vec3(0.45f, 0.25f, 0.1f), 0.38f), 0.35f);
    d = smooth_min(d, sd_sphere(p - Vec3(-0.35f, 0.42f, 0.15f), 0.30f), 0.35f);
    return smooth_min(d, sd_sphere(p - Vec3(0.02f, 0.72f, -0.1f), 0.17f), 0.3f);
}
//: end sdf_shapes

//: begin mandelbox
// Fold space, scale it, repeat. `dr` tracks how much space has been stretched,
// which turns the final length back into a distance.
float mandelbox(Vec3 c) {
    const float scale = 2.0f, min_r2 = 0.25f, fixed_r2 = 1.0f;
    Vec3 z = c;
    float dr = 1;
    for (int i = 0; i < 11; i++) {
        for (int k = 0; k < 3; k++) z[k] = clampf(z[k], -1, 1) * 2 - z[k];     // box fold
        float r2 = dot(z, z);
        float m = r2 < min_r2 ? fixed_r2 / min_r2 : r2 < fixed_r2 ? fixed_r2 / r2 : 1;   // sphere fold
        z = z * (m * scale) + c;
        dr = dr * m * scale + 1;
    }
    return length(z) / dr;
}
// The outside is dull, so cut the box open and look within.
float carved(Vec3 p) {
    float cut = sd_box(p - Vec3(3.4f, 3.4f, 3.4f), Vec3(3.1f));
    return std::max(mandelbox(p), -cut);
}
//: end mandelbox

int main() {
    {
        Scene sc; sc.env = &studio_env();
        sc.quad({-40, -1, 20}, {80, 0, 0}, {0, 0, -80}, sc.add(plastic({0.3f, 0.3f, 0.32f}, 0.5f)));
        sc.sdf([](Vec3 p) { return csg(turn_y(p - Vec3(-1.15f, -0.25f, 0), 0.6f)); }, {-1.15f, -0.25f, 0}, 1.1f, sc.add(plastic({0.75f, 0.25f, 0.04f}, 0.25f)));
        sc.sdf([](Vec3 p) { return blob(p - Vec3(1.15f, -0.2f, 0)); }, {1.15f, -0.1f, 0}, 1.2f, sc.add(metal({0.95f, 0.93f, 0.88f}, 0.06f)));
        Camera cam; cam.pos = {0, 1.2f, 9}; cam.look_at = {0, -0.22f, 0}; cam.fov = 17;
        save(render_scene(sc, cam, 800, 400, quality(1024), {}, SOBOL), "out/17_csg.png", 1, ACES);
    }
    Scene sc;
    Env sky = make_env(2048, 1024, [](Vec3 d) { return simple_sky(d, normalize(Vec3(0.75f, 0.75f, 0.35f)), Vec3(2.8f, 2.1f, 1.4f), 0.03f); });
    sc.env = &sky;
    Material m = plastic(Vec3(0.5f), 0.4f);
    m.texture = [](Hit &h, Material &m) {        // colour by where the point sits in the folds
        float r = length(h.p), a = 0.5f + 0.5f * std::sin(r * 2.2f);
        m.color = lerp(Vec3(0.62f, 0.16f, 0.06f), Vec3(0.75f, 0.55f, 0.28f), a);
        m.color = lerp(m.color, Vec3(0.08f, 0.22f, 0.28f), smoothstep(0.55f, 0.75f, noise(h.p * 1.3f)) * 0.8f);
    };
    sc.sdf(carved, Vec3(0), 10.5f, sc.add(m));
    Camera cam; cam.pos = {13.5f, 11.5f, 15.5f}; cam.look_at = {1.2f, 0.7f, 1.2f}; cam.fov = 29;
    TraceOptions o; o.max_depth = 12;
    save(render_scene(sc, cam, 800, 600, quality(512), o, SOBOL), "out/17_mandelbox.png", 0.95f, ACES);
}
