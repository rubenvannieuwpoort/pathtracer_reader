// mesh.h: triangle meshes: made from formulas, or loaded from an OBJ file.
#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include "vec.h"

//: begin mesh
struct Face { int a, b, c; };
struct Mesh {
    std::vector<Vec3> pos, nrm;                  // one normal per vertex, for smooth shading
    std::vector<Vec2> uv;                        // optional
    std::vector<Face> tris;
    void compute_normals();                      // average of the faces around each vertex
};
//: end mesh

inline void Mesh::compute_normals() {
    nrm.assign(pos.size(), Vec3(0));
    for (auto &f : tris) {                       // the cross product weighs faces by area
        Vec3 n = cross(pos[f.b] - pos[f.a], pos[f.c] - pos[f.a]);
        nrm[f.a] += n; nrm[f.b] += n; nrm[f.c] += n;
    }
    for (auto &n : nrm) n = dot(n, n) > 0 ? normalize(n) : Vec3(0, 1, 0);
}

// A tube swept along a (p, q) torus knot.
inline Mesh torus_knot(int p, int q, float tube, int along, int around) {
    auto curve = [&](float t) {
        float r = 1 + 0.45f * std::cos(q * t);
        return Vec3(r * std::cos(p * t), 0.45f * std::sin(q * t), r * std::sin(p * t));
    };
    Mesh m;
    for (int i = 0; i < along; i++) {
        float t = 2 * PI * i / along;
        Vec3 c = curve(t), tan = normalize(curve(t + 0.001f) - curve(t - 0.001f));
        Vec3 out = normalize(c - Vec3(std::cos(p * t), 0, std::sin(p * t)));     // away from the ring
        out = normalize(out - tan * dot(out, tan));
        Vec3 side = cross(tan, out);
        for (int j = 0; j < around; j++) {
            float a = 2 * PI * j / around;
            Vec3 n = out * std::cos(a) + side * std::sin(a);
            m.pos.push_back(c + n * tube);
            m.uv.push_back({(float)i / along, (float)j / around});
        }
    }
    for (int i = 0; i < along; i++)
        for (int j = 0; j < around; j++) {
            int a = i * around + j, b = i * around + (j + 1) % around;
            int c = (i + 1) % along * around + j, d = (i + 1) % along * around + (j + 1) % around;
            m.tris.push_back({a, b, c}); m.tris.push_back({b, d, c});
        }
    m.compute_normals();
    return m;
}

// Spin a profile of (radius, height) points, listed bottom to top, about the
// y axis. `corner` rounds each point off by that distance; 0 keeps it sharp.
inline Mesh lathe(const std::vector<Vec2> &profile, int around, float corner = 0, int steps = 5) {
    std::vector<Vec2> pts;
    int n = (int)profile.size();
    for (int i = 0; i < n; i++) {
        Vec2 p = profile[i];
        if (corner <= 0 || i == 0 || i == n - 1) { pts.push_back(p); continue; }
        Vec2 a = profile[i - 1], b = profile[i + 1];
        float la = std::hypot(a.x - p.x, a.y - p.y), lb = std::hypot(b.x - p.x, b.y - p.y);
        float ka = std::min(corner / la, 0.45f), kb = std::min(corner / lb, 0.45f);
        Vec2 s = {lerp(p.x, a.x, ka), lerp(p.y, a.y, ka)}, e = {lerp(p.x, b.x, kb), lerp(p.y, b.y, kb)};
        for (int k = 0; k <= steps; k++) {       // a quadratic Bezier around the corner
            float t = (float)k / steps, u = 1 - t;
            pts.push_back({u * u * s.x + 2 * u * t * p.x + t * t * e.x, u * u * s.y + 2 * u * t * p.y + t * t * e.y});
        }
    }
    Mesh m;
    int rows = (int)pts.size();
    for (auto &p : pts)
        for (int j = 0; j < around; j++) {
            float a = 2 * PI * j / around;
            m.pos.push_back({p.x * std::cos(a), p.y, p.x * std::sin(a)});
        }
    for (int i = 0; i + 1 < rows; i++)
        for (int j = 0; j < around; j++) {
            int a = i * around + j, b = i * around + (j + 1) % around, c = a + around, d = b + around;
            if (pts[i].x > 1e-6f)     m.tris.push_back({a, c, b});      // skip slivers on the axis
            if (pts[i + 1].x > 1e-6f) m.tris.push_back({b, c, d});
        }
    m.compute_normals();
    for (int i : {0, rows - 1})                  // points on the axis face straight down or up
        if (pts[i].x <= 1e-6f)
            for (int j = 0; j < around; j++) m.nrm[i * around + j] = Vec3(0, i ? 1 : -1, 0);
    return m;
}

//: begin load_obj
// Reads v, vt, vn and f lines from a Wavefront OBJ. Polygons become triangle
// fans. Materials are ignored. Returns an empty mesh if the file won't open.
inline Mesh load_obj(const std::string &path) {
    Mesh m;
    FILE *f = fopen(path.c_str(), "r");
    if (!f) { fprintf(stderr, "cannot open %s\n", path.c_str()); return m; }
    std::vector<Vec3> v, vn;
    std::vector<Vec2> vt;
    bool missing_normals = false;
    char line[4096];
    while (fgets(line, sizeof line, f)) {
        Vec3 a; Vec2 t;
        if (sscanf(line, "v %f %f %f", &a.x, &a.y, &a.z) == 3) v.push_back(a);
        else if (sscanf(line, "vn %f %f %f", &a.x, &a.y, &a.z) == 3) vn.push_back(a);
        else if (sscanf(line, "vt %f %f", &t.x, &t.y) == 2) vt.push_back(t);
        else if (line[0] == 'f' && line[1] == ' ') {
            int first = (int)m.pos.size(), n = 0;
            for (char *p = line + 2; *p;) {
                while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
                if (!*p) break;
                char *end;
                long i = strtol(p, &end, 10), j = 0, k = 0;        // i, i/j, i//k or i/j/k
                if (end == p) break;
                p = end;
                if (*p == '/') { j = strtol(p + 1, &end, 10); p = end; }
                if (*p == '/') { k = strtol(p + 1, &end, 10); p = end; }
                auto fix = [](long i, size_t n) { return i < 0 ? (long)n + i : i - 1; };   // negative = from the end
                i = fix(i, v.size()); j = j ? fix(j, vt.size()) : -1; k = k ? fix(k, vn.size()) : -1;
                if (i < 0 || i >= (long)v.size()) break;
                bool has_n = k >= 0 && k < (long)vn.size();
                missing_normals |= !has_n;
                m.pos.push_back(v[i]);
                m.nrm.push_back(has_n ? vn[k] : Vec3(0));
                m.uv.push_back(j >= 0 && j < (long)vt.size() ? vt[j] : Vec2{});
                n++;
            }
            for (int i = 2; i < n; i++) m.tris.push_back({first, first + i - 1, first + i});
        }
    }
    fclose(f);
    if (missing_normals) m.compute_normals();    // corners are not shared, so this gives flat shading
    return m;
}
//: end load_obj
