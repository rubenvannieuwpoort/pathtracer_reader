// Chapter 10: triangles, a great many of them.
#include "studio.h"

int main() {
    // Rays against meshes of growing size, three ways.
    FILE *f = fopen("out/10_bvh.csv", "w");
    fprintf(f, "triangles,every,middle,sah\n");
    printf("%12s %14s %14s %14s   (nanoseconds per ray, one thread)\n", "triangles", "test them all", "middle split", "SAH");
    for (int k = 1; k <= 512; k *= 2) {
        Mesh m = torus_knot(2, 3, 0.2f, 24 * k, std::min(8 * k, 1024) > 512 ? 512 : 8 * k);
        if (m.tris.size() > 4000000) break;
        Scene sc; sc.mesh(m, Vec3(0), 1, 0, 0);
        Bvh flat = sc.bvh, mid = sc.bvh, sah = sc.bvh;
        mid.use_sah = false; mid.build(); sah.build();
        auto time = [&](auto hit, int rays) {
            double t0 = now(); volatile float sink = 0;
            for (int i = 0; i < rays; i++) {
                Sampler s(1, i);
                Vec3 o = sample_sphere(s.next2()) * 4, to = sample_sphere(s.next2()) * 1.4f;
                sink = sink + hit(Ray{o, normalize(to - o)});
            }
            return (now() - t0) / rays * 1e9;
        };
        double a = m.tris.size() > 200000 ? 0 : time([&](const Ray &r) { float t = INF, u, v; for (auto &tr : flat.tris) hit_triangle(tr, r, t, u, v); return t; }, std::max(20, (int)(4000000 / m.tris.size())));
        double b = time([&](const Ray &r) { Hit h; mid.hit(r, h); return h.t; }, 200000);
        double c = time([&](const Ray &r) { Hit h; sah.hit(r, h); return h.t; }, 200000);
        printf("%12zu %14.0f %14.0f %14.0f\n", m.tris.size(), a, b, c);
        fprintf(f, "%zu,%g,%g,%g\n", m.tris.size(), a, b, c);
    }
    fclose(f);

//: begin knot
    Scene sc; sc.env = &studio_env();
    sc.quad({-40, 0, 20}, {80, 0, 0}, {0, 0, -80}, sc.add(plastic({0.16f, 0.17f, 0.2f}, 0.35f)));
    Mesh knot = torus_knot(2, 3, 0.2f, 3000, 160);
    sc.mesh(knot, {0, 0.68f, 0}, 1, 0.5f, sc.add(metal({1.0f, 0.78f, 0.34f}, 0.22f)));
    sc.build();
//: end knot
    printf("%zu triangles, %zu nodes\n", sc.bvh.tris.size(), sc.bvh.nodes.size());
    Camera cam; cam.pos = {0, 3.0f, 6}; cam.look_at = {0, 0.55f, 0}; cam.fov = 27;
    save(render_scene(sc, cam, 800, 500, quality(2048)), "out/10_knot.png", 1, ACES);

    // Flat normals against smoothed ones, on a coarse mesh.
    std::vector<Image> row;
    for (bool smooth : {false, true}) {
        Scene s2 = sc; s2.bvh = Bvh();
        s2.mesh(torus_knot(2, 3, 0.2f, 90, 10), {0, 0.68f, 0}, 1, 0.5f, 1);
        if (!smooth) for (auto &t : s2.bvh.tris) t.n0 = t.n1 = t.n2 = normalize(cross(t.p1 - t.p0, t.p2 - t.p0));
        s2.build();
        row.push_back(render_scene(s2, cam, 398, 250, quality(1024)));
    }
    save(side_by_side(row), "out/10_smooth.png", 1, ACES);

    // Detail in one small corner of a big place: how many nodes does each
    // camera ray visit? Shown as brightness.
    Scene big;
    for (int i = 0; i < 4; i++) big.mesh(knot, {-3.0f + 1.9f * i, 0.7f * std::pow(0.4f, (float)i), 2.2f - 0.4f * i}, std::pow(0.4f, (float)i), 0.5f, 0);
    auto floor_tri = [&](Vec3 a, Vec3 b, Vec3 c) { Vec3 n(0, 1, 0); big.bvh.tris.push_back({a, b, c, n, n, n, {}, {}, {}, 0}); };
    floor_tri({-50, 0, 50}, {50, 0, 50}, {50, 0, -50}); floor_tri({-50, 0, 50}, {50, 0, -50}, {-50, 0, -50});
    cam.pos = {0, 3.4f, 10}; cam.look_at = {-0.8f, 0.4f, 1.5f}; cam.fov = 28;
    row.clear();
    for (bool sah : {false, true}) {
        Bvh b = big.bvh; b.use_sah = sah; b.build();
        double total = 0;
        Image img(398, 220);
        for (int y = 0; y < img.h; y++) for (int x = 0; x < img.w; x++) {
            Sampler s(0, 0); Hit h; int cost = 0;
            b.hit(cam.ray((x + 0.5f) / img.w, (y + 0.5f) / img.h, (float)img.w / img.h, s), h, false, &cost);
            total += cost;
            float c = cost / 100.0f;
            img.at(x, y) = Vec3(c, c * c * 0.6f, c * c * c * 0.3f) * 1.2f;
        }
        printf("%s: %.1f nodes per camera ray\n", sah ? "SAH" : "middle", total / (img.w * img.h));
        row.push_back(img);
    }
    save(side_by_side(row), "out/10_cost.png");
}
