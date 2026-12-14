// scene.h: everything in the world, and questions to ask about it.
#pragma once
#include <vector>
#include "bvh.h"
#include "env.h"
#include "material.h"
#include "mesh.h"

//: begin scene
struct LightRef { bool is_sphere; int index; };

struct Scene {
    std::vector<Sphere> spheres;
    std::vector<Quad> quads;
    std::vector<Sdf> sdfs;
    Bvh bvh;                                     // holds all triangles
    std::vector<Material> mats;
    std::vector<LightRef> lights;                // every sphere and quad that emits
    const Env *env = nullptr;                    // light from outside, if any

    int add(const Material &m) { mats.push_back(m); return (int)mats.size() - 1; }
    void sphere(Vec3 c, float r, int mat);
    void quad(Vec3 corner, Vec3 u, Vec3 v, int mat);               // front side: cross(u, v)
    void box(Vec3 centre, Vec3 size, float turn, int mat);         // turn: radians about y
    void sdf(float (*dist)(Vec3), Vec3 c, float r, int mat) { sdfs.push_back({dist, c, r, mat}); }
    void mesh(const Mesh &m, Vec3 move, float scale, float turn, int mat);
    void build() { bvh.build(); }                // call once, after adding meshes

    bool hit(const Ray &ray, Hit &h) const;                        // the closest thing
    bool blocked(const Ray &ray, float dist) const;                // anything before dist?
};
//: end scene

inline void Scene::sphere(Vec3 c, float r, int mat) {
    int light = -1;
    if (max_component(mats[mat].emit) > 0) { light = (int)lights.size(); lights.push_back({true, (int)spheres.size()}); }
    spheres.push_back({c, r, mat, light});
}
inline void Scene::quad(Vec3 o, Vec3 u, Vec3 v, int mat) {
    int light = -1;
    if (max_component(mats[mat].emit) > 0) { light = (int)lights.size(); lights.push_back({false, (int)quads.size()}); }
    quads.push_back({o, u, v, mat, light});
}
inline Vec3 turn_y(Vec3 p, float a) {
    float c = std::cos(a), s = std::sin(a);
    return {c * p.x + s * p.z, p.y, -s * p.x + c * p.z};
}
inline void Scene::box(Vec3 c, Vec3 size, float turn, int mat) {
    Vec3 x = turn_y({size.x, 0, 0}, turn), y(0, size.y, 0), z = turn_y({0, 0, size.z}, turn);
    Vec3 o = c - (x + y + z) * 0.5f;
    quad(o + z, x, y, mat);     quad(o, y, x, mat);         // front, back
    quad(o, z, y, mat);         quad(o + x, y, z, mat);     // left, right
    quad(o + y, z, x, mat);     quad(o, x, z, mat);         // top, bottom
}
inline void Scene::mesh(const Mesh &m, Vec3 move, float scale, float turn, int mat) {
    auto P = [&](int i) { return turn_y(m.pos[i], turn) * scale + move; };
    auto N = [&](int i) { return turn_y(m.nrm[i], turn); };
    auto T = [&](int i) { return m.uv.empty() ? Vec2{} : m.uv[i]; };
    for (auto &f : m.tris)
        bvh.tris.push_back({P(f.a), P(f.b), P(f.c), N(f.a), N(f.b), N(f.c), T(f.a), T(f.b), T(f.c), mat});
}

inline bool Scene::hit(const Ray &ray, Hit &h) const {
    bool any = false;
    for (auto &s : spheres) any |= hit_sphere(s, ray, h);
    for (auto &q : quads)   any |= hit_quad(q, ray, h);
    any |= bvh.hit(ray, h);
    for (auto &s : sdfs)    any |= hit_sdf(s, ray, h);
    return any;
}
inline bool Scene::blocked(const Ray &ray, float dist) const {
    Hit h;
    h.t = dist;
    for (auto &q : quads)   if (hit_quad(q, ray, h)) return true;
    for (auto &s : spheres) if (hit_sphere(s, ray, h)) return true;
    if (bvh.hit(ray, h, true)) return true;
    for (auto &s : sdfs)    if (hit_sdf(s, ray, h)) return true;
    return false;
}
