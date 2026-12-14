// Chapter 6: aiming at the light.
#include "cornell.h"

//: begin path_nee
Vec3 path_nee(const Scene &sc, Ray ray, Sampler &s) {
    Vec3 L, beta(1);
    for (int depth = 0;; depth++) {
        Hit h;
        if (!sc.hit(ray, h)) break;
        const Material &m = sc.mats[h.mat];
        bool front = dot(ray.d, h.n) < 0;
        if (depth == 0 && front) L += m.emit;    // only when the camera looks straight at a light

        Vec3 n = front ? h.n : -h.n;
        LightSample ls;
        if (sample_light(sc, h.p, s, ls)) {
            float cos_surface = dot(ls.wi, n);
            if (cos_surface > 0 && light_visible(sc, offset_point(h, ls.wi), h.p, ls))
                L += beta * (m.color / PI) * ls.radiance * cos_surface / ls.pdf;
        }

        beta *= m.color;                         // carry on exactly as before
        if (depth >= 3) {
            float q = std::min(max_component(beta), 0.95f);
            if (s.next1() >= q) break;
            beta *= 1 / q;
        }
        Vec3 d = Frame(n).to_world(sample_cosine_hemisphere(s.next2()));
        ray = {offset_point(h, d), d};
    }
    return L;
}
//: end path_nee

int main() {
    Scene sc = cornell_boxes();
    Camera cam = cornell_camera();
    TraceOptions blind; blind.strategy = BSDF_ONLY;
    auto nee = [&](int size, int spp) {
        return render(size, size, spp, [&](float x, float y, Sampler &s) { return path_nee(sc, cam.ray(x, y, 1, s), s); });
    };
    Image a = render_scene(sc, cam, 398, 398, 16, blind), b = nee(398, 16), ref = nee(398, quality(16384));
    save(a, "out/06_blind.png"); save(b, "out/06_aimed.png");
    double ea = rel_mse(a, ref), eb = rel_mse(b, ref);
    printf("relative squared error at 16 samples: blind %.4f, aimed %.4f, ratio %.0f\n", ea, eb, ea / eb);
    printf("means: aimed at 16 spp %.4f, reference %.4f\n", luminance(mean(b)), luminance(mean(ref)));

    // Three lamps of equal power and different size, each a sphere.
    std::vector<Image> row;
    for (float r : {0.03f, 0.12f, 0.35f}) {
        Scene room = cornell_room(Vec3(0));
        room.quads.pop_back();                   // take down the ceiling lamp
        room.sphere({0.35f, 1.45f, 0.1f}, r, room.add(light(Vec3(17, 12, 6) * (0.022f / (r * r)))));
        room.box({-0.35f, 0.45f, -0.15f}, {0.5f, 0.9f, 0.5f}, 0.3f, 0);
        row.push_back(render_scene(room, cam, 264, 264, quality(2048)));
    }
    save(side_by_side(row), "out/06_sizes.png", 1, ACES);
}
