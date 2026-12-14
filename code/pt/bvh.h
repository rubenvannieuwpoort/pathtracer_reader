// bvh.h: a bounding volume hierarchy over triangles.
#pragma once
#include <vector>
#include "shapes.h"

//: begin bvh_node
struct Box {
    Vec3 lo = Vec3(INF), hi = Vec3(-INF);
    void grow(Vec3 p)       { lo = vmin(lo, p); hi = vmax(hi, p); }
    void grow(const Box &b) { lo = vmin(lo, b.lo); hi = vmax(hi, b.hi); }
    float half_area() const { Vec3 d = hi - lo; return d.x < 0 ? 0 : d.x * d.y + d.y * d.z + d.z * d.x; }
};

// 32 bytes. If count > 0 this is a leaf holding triangles first..first+count-1.
// Otherwise its two children are nodes `first` and `first + 1`.
struct BvhNode { Vec3 lo; int first; Vec3 hi; int count; };
//: end bvh_node

//: begin hit_box
// Distance at which the ray enters the box, or INF if it misses.
inline float hit_box(Vec3 lo, Vec3 hi, Vec3 o, Vec3 inv_d, float tmax) {
    Vec3 a = (lo - o) * inv_d, b = (hi - o) * inv_d;
    Vec3 tn = vmin(a, b), tf = vmax(a, b);
    float t0 = std::max(tn.x, std::max(tn.y, tn.z));
    float t1 = std::min(tf.x, std::min(tf.y, tf.z)) * 1.0000004f;   // rounding safety, as in pbrt
    return t1 >= std::max(t0, 0.0f) && t0 < tmax ? t0 : INF;
}
//: end hit_box

struct Bvh {
    std::vector<Triangle> tris;
    std::vector<BvhNode> nodes;
    bool use_sah = true;                         // false: split in the middle, for comparison

    void build() {
        nodes.clear();
        if (tris.empty()) return;
        std::vector<Ref> refs(tris.size());
        for (size_t i = 0; i < tris.size(); i++) {
            refs[i].box.grow(tris[i].p0); refs[i].box.grow(tris[i].p1); refs[i].box.grow(tris[i].p2);
            refs[i].c = (refs[i].box.lo + refs[i].box.hi) * 0.5f;
            refs[i].tri = (int)i;
        }
        nodes.reserve(2 * tris.size());
        nodes.push_back({});
        split(refs, 0, 0, (int)tris.size(), 0);
        std::vector<Triangle> sorted(tris.size());     // store triangles in leaf order
        for (size_t i = 0; i < refs.size(); i++) sorted[i] = tris[refs[i].tri];
        tris.swap(sorted);
    }

//: begin bvh_traverse
    // Finds the closest hit, or with any = true stops at the first one.
    bool hit(const Ray &ray, Hit &h, bool any = false, int *cost = nullptr) const {
        if (nodes.empty()) return false;
        Vec3 inv(1 / ray.d.x, 1 / ray.d.y, 1 / ray.d.z);
        int stack[64], sp = 0, best = -1;
        float t = h.t, u = 0, v = 0;
        int n = hit_box(nodes[0].lo, nodes[0].hi, ray.o, inv, t) < INF ? 0 : -1;
        while (n >= 0) {
            const BvhNode &node = nodes[n];
            if (cost) ++*cost;
            n = -1;
            if (node.count > 0) {
                for (int i = node.first; i < node.first + node.count; i++)
                    if (hit_triangle(tris[i], ray, t, u, v)) {
                        best = i;
                        if (any) return true;
                    }
            } else {                             // visit the nearer child first
                int a = node.first, b = a + 1;
                float ta = hit_box(nodes[a].lo, nodes[a].hi, ray.o, inv, t);
                float tb = hit_box(nodes[b].lo, nodes[b].hi, ray.o, inv, t);
                if (tb < ta) { std::swap(a, b); std::swap(ta, tb); }
                if (ta < INF) n = a;
                if (tb < INF) stack[sp++] = b;
            }
            while (n < 0 && sp > 0) {            // skip anything a closer hit has since ruled out
                int s = stack[--sp];
                if (hit_box(nodes[s].lo, nodes[s].hi, ray.o, inv, t) < INF) n = s;
            }
        }
        if (best < 0) return false;
        fill_triangle_hit(tris[best], t, u, v, h);
        return true;
    }
//: end bvh_traverse

private:
    struct Ref { Box box; Vec3 c; int tri; };

//: begin bvh_build
    void split(std::vector<Ref> &refs, int node, int first, int count, int depth) {
        Box box, centres;
        for (int i = first; i < first + count; i++) { box.grow(refs[i].box); centres.grow(refs[i].c); }
        nodes[node] = {box.lo, first, box.hi, count};
        if (count <= 2 || depth >= 60) return;

        // Try 16 bins along each axis. The cost of a split is the number of
        // triangles on each side, weighted by the chance a ray visits it,
        // which is proportional to the surface area of its box.
        const int BINS = 16;
        float best_cost = count * box.half_area();       // the cost of not splitting
        int best_axis = -1, best_bin = 0;
        Vec3 size = centres.hi - centres.lo;
        auto bin_of = [&](const Ref &r, int axis) {
            return std::min(BINS - 1, (int)(BINS * (r.c[axis] - centres.lo[axis]) / size[axis]));
        };
        if (use_sah) {
            for (int axis = 0; axis < 3; axis++) {
                if (!(size[axis] > 0)) continue;
                Box bins[BINS];
                int n[BINS] = {};
                for (int i = first; i < first + count; i++) {
                    int b = bin_of(refs[i], axis);
                    bins[b].grow(refs[i].box); n[b]++;
                }
                float right_cost[BINS] = {};
                Box acc; int cnt = 0;
                for (int b = BINS - 1; b > 0; b--) {
                    acc.grow(bins[b]); cnt += n[b];
                    right_cost[b] = cnt * acc.half_area();
                }
                acc = Box(); cnt = 0;
                for (int b = 0; b < BINS - 1; b++) {
                    acc.grow(bins[b]); cnt += n[b];
                    if (cnt == 0 || cnt == count) continue;
                    float cost = cnt * acc.half_area() + right_cost[b + 1] + 0.5f * box.half_area();
                    if (cost < best_cost) { best_cost = cost; best_axis = axis; best_bin = b; }
                }
            }
        } else {
            best_axis = size.x > size.y ? (size.x > size.z ? 0 : 2) : (size.y > size.z ? 1 : 2);
            best_bin = BINS / 2 - 1;
            if (!(size[best_axis] > 0)) best_axis = -1;
        }
        if (best_axis < 0) return;               // a leaf is cheaper
        auto mid = std::partition(refs.begin() + first, refs.begin() + first + count,
                                  [&](const Ref &r) { return bin_of(r, best_axis) <= best_bin; });
        int left = (int)(mid - refs.begin()) - first;
        if (left == 0 || left == count) return;

        int child = (int)nodes.size();
        nodes.push_back({}); nodes.push_back({});
        nodes[node].first = child; nodes[node].count = 0;
        split(refs, child, first, left, depth + 1);
        split(refs, child + 1, first + left, count - left, depth + 1);
    }
//: end bvh_build
};
