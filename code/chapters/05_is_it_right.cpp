// Chapter 5: how to know that it is right.
#include "cornell.h"

enum Bug { NONE, NO_COSINE, NO_REWEIGHT, WRONG_PDF };

//: begin buggy
// One bounce off a diffuse surface, right or wrong in one of three ways.
// Returns false if the path should end.
bool bounce(Bug bug, Vec3 color, int depth, Sampler &s, Vec3 &wi, Vec3 &beta) {
    Vec3 f = color / PI;
    wi = bug == NO_COSINE || bug == WRONG_PDF ? sample_hemisphere(s.next2()) : sample_cosine_hemisphere(s.next2());
    float pdf_uniform = 1 / (2 * PI), pdf_cosine = wi.z / PI;
    if (wi.z <= 0) return false;
    if (bug == NO_COSINE)      beta *= f / pdf_uniform;           // should be f * wi.z / pdf_uniform
    else if (bug == WRONG_PDF) beta *= f * wi.z / pdf_cosine;     // but wi was chosen uniformly!
    else                       beta *= f * wi.z / pdf_cosine;     // correct
    if (depth >= 1) {
        if (s.next1() >= 0.8f) return false;
        if (bug != NO_REWEIGHT) beta *= 1 / 0.8f;
    }
    return true;
}
//: end buggy

Vec3 path(const Scene &sc, Ray ray, Sampler &s, Bug bug, Vec3 sky) {
    Vec3 L, beta(1);
    for (int depth = 0; depth < 100; depth++) {
        Hit h;
        if (!sc.hit(ray, h)) return L + beta * sky;
        bool front = dot(ray.d, h.n) < 0;
        if (front) L += beta * sc.mats[h.mat].emit;
        Vec3 wi;
        if (!bounce(bug, sc.mats[h.mat].color, depth, s, wi, beta)) break;
        Vec3 d = Frame(front ? h.n : -h.n).to_world(wi);
        ray = {offset_point(h, d), d};
    }
    return L;
}

int main() {
//: begin furnace
    Scene sc;                                    // a white ball in a uniformly white world
    sc.sphere({0, 0, 0}, 1, sc.add(diffuse(Vec3(1))));
    sc.sphere({0, -101, 0}, 100, 0);             // resting on a white planet
//: end furnace
    Camera cam; cam.pos = {0, 0.6f, 6}; cam.look_at = {0, 0, 0}; cam.fov = 28;
    std::vector<Image> row;
    for (Bug bug : {NONE, NO_COSINE, NO_REWEIGHT, WRONG_PDF}) {
        Image i = render(197, 197, quality(2048), [&](float x, float y, Sampler &s) { return path(sc, cam.ray(x, y, 1, s), s, bug, Vec3(1)); });
        printf("variant %d: mean %.4f (should be 1)\n", (int)bug, mean(i).x);
        for (auto &p : i.px) p *= 0.3f;          // show 1.0 as mid grey, so that excess is visible too
        row.push_back(i);
    }
    save(side_by_side(row), "out/05_furnace.png");

    // The bug that the furnace cannot see, caught by comparing two estimators.
    Scene box = cornell_boxes(); Camera cc = cornell_camera();
    auto shot = [&](Bug bug) { return render(264, 264, quality(16384), [&](float x, float y, Sampler &s) { return path(box, cc.ray(x, y, 1, s), s, bug, Vec3(0)); }); };
    Image good = shot(NONE), bad = shot(WRONG_PDF), diff(264, 264);
    for (size_t i = 0; i < diff.px.size(); i++) {          // red: too bright, blue: too dark
        float d = luminance(bad.px[i]) - luminance(good.px[i]);
        diff.px[i] = d > 0 ? Vec3(d, 0.1f * d, 0) * 3.0f : Vec3(0, -0.3f * d, -d) * 3.0f;
    }
    printf("means in the box: correct %.4f, wrong pdf %.4f\n", luminance(mean(good)), luminance(mean(bad)));
    save(side_by_side({good, bad, diff}), "out/05_compare.png");
}
