// Chapter 3: light. One bounce, lit by the sky.
#include "../pt/integrator.h"

//: begin sky_light
Vec3 sky(Vec3 d) { return lerp(Vec3(0.85f, 0.92f, 1.0f), Vec3(0.3f, 0.5f, 0.95f), clampf(d.y, 0, 1)); }
//: end sky_light

bool use_cosine = true, use_offset = true;

//: begin one_bounce
// Outgoing light at the first surface we see: one random direction, one look.
Vec3 one_bounce(const Scene &sc, const Ray &ray, Sampler &s) {
    Hit h;
    if (!sc.hit(ray, h)) return sky(ray.d);
    Vec3 albedo = sc.mats[h.mat].color;
    Frame frame(h.n);

    Vec3 wi  = use_cosine ? sample_cosine_hemisphere(s.next2()) : sample_hemisphere(s.next2());
    float pdf = use_cosine ? wi.z / PI : 1 / (2 * PI);
    if (pdf <= 0) return Vec3(0);

    Vec3 d = frame.to_world(wi);
    Ray next = {use_offset ? offset_point(h, d) : h.p, d};
    Hit blocker;
    Vec3 incoming = sc.hit(next, blocker) ? Vec3(0) : sky(d);

    return (albedo / PI) * incoming * wi.z / pdf;         // f * L * cos / p
}
//: end one_bounce

int main() {
    Scene sc;
    sc.sphere({0, -1000, 0}, 1000, sc.add(diffuse({0.55f, 0.55f, 0.5f})));
    sc.sphere({-2.1f, 1, 0}, 1, sc.add(diffuse({0.8f, 0.25f, 0.2f})));
    sc.sphere({0, 1, 0}, 1, sc.add(diffuse({0.8f, 0.8f, 0.8f})));
    sc.sphere({2.1f, 1, 0}, 1, sc.add(diffuse({0.25f, 0.4f, 0.8f})));
    Camera cam; cam.pos = {0, 2.0f, 8}; cam.look_at = {0, 0.85f, 0}; cam.fov = 25;

    auto shot = [&](int w, int h, int spp) {
        return render(w, h, quality(spp), [&](float x, float y, Sampler &s) { return one_bounce(sc, cam.ray(x, y, (float)w / h, s), s); });
    };
    save(shot(800, 400, 1024), "out/03_sky.png");

    cam.fov = 17; cam.look_at = {0, 0.9f, 0};
    use_cosine = false; Image a = shot(398, 300, 8);
    use_cosine = true;  Image b = shot(398, 300, 8), ref = shot(398, 300, 4096);
    printf("relative squared error at 8 samples: uniform %.4f, cosine %.4f\n", rel_mse(a, ref), rel_mse(b, ref));
    save(a, "out/03_uniform.png"); save(b, "out/03_cosine.png");

    use_offset = false; Image acne = shot(398, 300, 256);
    use_offset = true;  Image fine = shot(398, 300, 256);
    save(side_by_side({acne, fine}), "out/03_acne.png");
}
