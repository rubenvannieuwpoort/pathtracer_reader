// Chapter 1: an image from nothing.
#include "../pt/camera.h"

//: begin closest
const Sphere SPHERES[] = {
    {{0, -1000, 0}, 1000},                       // a huge sphere makes a good floor
    {{-2.1f, 1, 0}, 1},
    {{0, 1, 0}, 1},
    {{2.1f, 1, 0}, 1},
};

bool closest_hit(const Ray &ray, Hit &h) {
    bool any = false;
    for (const Sphere &s : SPHERES) any |= hit_sphere(s, ray, h);   // h.t shrinks as we go
    return any;
}
//: end closest

int main() {
    const int W = 800, H = 400;

//: begin main
    Image img(W, H);
    Vec3 eye(0, 1.5f, 7);
    float half = std::tan(28 * PI / 360);        // a 28 degree vertical field of view
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            float sx = (2 * (x + 0.5f) / W - 1) * half * W / H;
            float sy = (1 - 2 * (y + 0.5f) / H) * half;
            Ray ray = {eye, normalize(Vec3(sx, sy - 0.08f, -1))};   // tipped down a little
            Hit h;
            img.at(x, y) = closest_hit(ray, h) ? h.n * 0.5f + Vec3(0.5f)
                                               : Vec3(0.8f, 0.9f, 1.0f);
        }
    save(img, "out/01_normals.png");
//: end main

    // The same view with the simplest shading there is, as a taste of what is missing.
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            float sx = (2 * (x + 0.5f) / W - 1) * half * W / H, sy = (1 - 2 * (y + 0.5f) / H) * half;
            Ray ray = {eye, normalize(Vec3(sx, sy - 0.08f, -1))};
            Hit h;
            Vec3 sun = normalize(Vec3(1, 2, 1.5f));
            img.at(x, y) = closest_hit(ray, h) ? Vec3(0.7f) * std::max(0.0f, dot(h.n, sun)) : Vec3(0.5f, 0.7f, 1.0f);
        }
    save(img, "out/01_lambert.png");
}
