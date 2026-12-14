// Chapter 4: the first real path tracer.
#include "cornell.h"

int max_bounces = 1000;

//: begin path
Vec3 path(const Scene &sc, Ray ray, Sampler &s) {
    Vec3 L;                                      // light gathered so far
    Vec3 beta(1);                                // throughput: the fraction that survives to the camera
    for (int depth = 0;; depth++) {
        Hit h;
        if (!sc.hit(ray, h)) break;              // left the room
        const Material &m = sc.mats[h.mat];

        bool front = dot(ray.d, h.n) < 0;
        if (front) L += beta * m.emit;           // ran into a light
        if (depth == max_bounces) break;

        Vec3 wi = sample_cosine_hemisphere(s.next2());
        beta *= m.color;                         // f * cos / pdf = (color / pi) * cos / (cos / pi)

        if (depth >= 3) {                        // Russian roulette
            float q = std::min(max_component(beta), 0.95f);
            if (s.next1() >= q) break;
            beta *= 1 / q;
        }
        Vec3 d = Frame(front ? h.n : -h.n).to_world(wi);
        ray = {offset_point(h, d), d};
    }
    return L;
}
//: end path

int main() {
    Scene sc = cornell_boxes();
    Camera cam = cornell_camera();
    auto shot = [&](int size, int spp) {
        return render(size, size, quality(spp), [&](float x, float y, Sampler &s) { return path(sc, cam.ray(x, y, 1, s), s); });
    };
    save(side_by_side({shot(264, 16), shot(264, 256), shot(264, 4096)}), "out/04_noise.png");

    std::vector<Image> row;
    for (int b : {1, 2, 3}) { max_bounces = b; row.push_back(shot(264, 8192)); }
    save(side_by_side(row), "out/04_bounces.png");

    max_bounces = 1000;
    save(shot(720, 8192), "out/04_cornell.png");
}
