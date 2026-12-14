// Chapter 18: the final image.
//
// Paul Morphy against the Duke of Brunswick and Count Isouard, Paris, 1858.
// The final position, after 17. Rd8 mate. One square is 1 unit; a1 is at the
// near left as White sees it; y = 0 is the top of the board.
#include "../pt/denoise.h"
#include "../pt/texture.h"

//: begin pieces
std::vector<Vec2> base_profile(float r) {        // the turned foot all pieces share
    return {{0, 0}, {r, 0}, {r, 0.07f}, {r * 0.93f, 0.11f}, {r * 0.96f, 0.15f}, {r * 0.80f, 0.20f}, {r * 0.76f, 0.24f}};
}
void add_ball(std::vector<Vec2> &p, float y, float r, float start) {   // finish a profile with a ball
    for (int i = 0; i <= 14; i++) {
        float a = lerp(start, PI / 2, i / 14.0f);
        p.push_back({i == 14 ? 0 : r * std::cos(a), y + r * std::sin(a)});
    }
}
Mesh turned(std::vector<Vec2> body, const std::vector<Vec2> &rest) {
    body.insert(body.end(), rest.begin(), rest.end());
    return lathe(body, 128, 0.018f, 5);
}
Mesh pawn() {
    std::vector<Vec2> p = {{0.15f, 0.36f}, {0.105f, 0.58f}, {0.19f, 0.63f}, {0.19f, 0.66f}, {0.10f, 0.70f}};
    add_ball(p, 0.83f, 0.165f, -0.9f);
    return turned(base_profile(0.31f), p);
}
Mesh rook() {
    return turned(base_profile(0.35f), {{0.22f, 0.38f}, {0.185f, 0.80f}, {0.25f, 0.88f}, {0.25f, 0.93f}, {0.27f, 0.96f},
                                        {0.28f, 1.07f}, {0.19f, 1.07f}, {0.19f, 1.00f}, {0, 1.00f}});
}
Mesh bishop() {
    std::vector<Vec2> p = {{0.17f, 0.40f}, {0.105f, 0.86f}, {0.20f, 0.92f}, {0.20f, 0.95f}, {0.11f, 0.99f}, {0.165f, 1.09f}, {0.18f, 1.17f}, {0.15f, 1.28f}, {0.09f, 1.38f}, {0.035f, 1.43f}};
    add_ball(p, 1.475f, 0.055f, -0.9f);
    return turned(base_profile(0.34f), p);
}
Mesh queen() {
    std::vector<Vec2> p = {{0.19f, 0.42f}, {0.115f, 1.10f}, {0.22f, 1.17f}, {0.22f, 1.20f}, {0.13f, 1.25f}, {0.145f, 1.38f}, {0.235f, 1.60f}, {0.205f, 1.61f}, {0.15f, 1.60f}, {0.06f, 1.67f}};
    add_ball(p, 1.715f, 0.06f, -0.8f);
    return turned(base_profile(0.38f), p);
}
Mesh king() {
    return turned(base_profile(0.39f), {{0.20f, 0.44f}, {0.125f, 1.20f}, {0.23f, 1.27f}, {0.23f, 1.30f}, {0.14f, 1.35f},
                                        {0.15f, 1.48f}, {0.215f, 1.70f}, {0.19f, 1.73f}, {0.05f, 1.79f}, {0, 1.79f}});
}
// A closed block following part of a ring: the battlements of the rook.
Mesh ring_block(float r0, float r1, float y0, float y1, float a0, float a1) {
    Mesh m; const int N = 12;
    auto quad = [&](Vec3 a, Vec3 b, Vec3 c, Vec3 d) {
        int i = (int)m.pos.size();
        m.pos.insert(m.pos.end(), {a, b, c, d});
        m.tris.push_back({i, i + 1, i + 2}); m.tris.push_back({i, i + 2, i + 3});
    };
    auto P = [](float r, float y, float a) { return Vec3(r * std::cos(a), y, r * std::sin(a)); };
    for (int i = 0; i < N; i++) {
        float a = lerp(a0, a1, (float)i / N), b = lerp(a0, a1, (i + 1.0f) / N);
        quad(P(r1, y0, a), P(r1, y1, a), P(r1, y1, b), P(r1, y0, b));
        quad(P(r0, y0, b), P(r0, y1, b), P(r0, y1, a), P(r0, y0, a));
        quad(P(r0, y1, a), P(r0, y1, b), P(r1, y1, b), P(r1, y1, a));
        quad(P(r0, y0, b), P(r0, y0, a), P(r1, y0, a), P(r1, y0, b));
    }
    quad(P(r0, y0, a0), P(r0, y1, a0), P(r1, y1, a0), P(r1, y0, a0));
    quad(P(r1, y0, a1), P(r1, y1, a1), P(r0, y1, a1), P(r0, y0, a1));
    m.compute_normals();
    return m;
}
//: end pieces

//: begin board
void board_texture(Hit &h, Material &m) {
    float x = h.p.x + 4, z = h.p.z + 4;
    bool inside = x > 0 && x < 8 && z > 0 && z < 8;
    float e = std::min(std::min(x, 8 - x), std::min(z, 8 - z));
    if (inside) {
        int i = (int)x, j = (int)z;
        bool dark = (i + j) & 1;                 // a1, at i = 0, j = 7, is dark
        Sampler s(i * 8 + j, 3);                 // every square is its own piece of wood
        Vec3 shift(s.next1() * 20, 0, s.next1() * 1.5f);
        Vec3 q = dark ? Vec3(h.p.z, 0, h.p.x) : h.p;
        float tone = 0.88f + 0.24f * s.next1();
        m.color = dark ? wood(q + shift, {0.15f, 0.058f, 0.026f}, {0.055f, 0.02f, 0.01f}) * tone
                       : wood(q + shift, {0.70f, 0.48f, 0.27f}, {0.50f, 0.30f, 0.14f}) * tone;
        float fx = x - i, fz = z - j, seam = std::min(std::min(fx, 1 - fx), std::min(fz, 1 - fz));
        m.color *= lerp(0.35f, 1, smoothstep(0.0f, 0.007f, seam));
    } else {
        Vec3 q = std::fabs(h.p.x) > std::fabs(h.p.z) ? Vec3(h.p.z, 0, h.p.x) : h.p;
        m.color = wood(q * 0.9f, {0.12f, 0.045f, 0.02f}, {0.045f, 0.016f, 0.008f});
        if (e > -0.14f && e < -0.10f && h.n.y > 0.5f) m.color = Vec3(0.62f, 0.42f, 0.20f);   // an inlaid line
    }
    m.roughness = 0.20f + 0.16f * fbm(h.p * 3.0f, 4);      // a varnish with a history
    bump(h, [](Vec3 p) { return 0.0005f * fbm(Vec3(p.x * 9, p.y, p.z * 9), 3); });
}
void table_texture(Hit &h, Material &m) {
    float plank = std::floor(h.p.z / 2.6f);
    m.color = wood(Vec3(h.p.x * 0.5f + plank * 7.3f, 0, h.p.z * 0.5f + plank * 3.1f), {0.30f, 0.17f, 0.085f}, {0.13f, 0.065f, 0.03f});
    float f = h.p.z / 2.6f - plank;
    m.color *= lerp(0.25f, 1, smoothstep(0, 0.012f, std::min(f, 1 - f)));
    m.roughness = 0.35f + 0.3f * fbm(h.p * 1.7f, 4);
}
//: end board
void ivory_texture(Hit &h, Material &m) {        // faint grain, and small wear in the polish
    m.color = lerp(Vec3(0.80f, 0.70f, 0.52f), Vec3(0.70f, 0.56f, 0.37f), fbm(Vec3(h.p.x * 9, h.p.y * 2.2f, h.p.z * 9), 4));
    m.roughness = 0.16f + 0.14f * fbm(h.p * 5.0f, 3);
}
void ebony_texture(Hit &h, Material &m) {
    m.color = lerp(Vec3(0.012f, 0.009f, 0.008f), Vec3(0.035f, 0.022f, 0.016f), fbm(Vec3(h.p.x * 11, h.p.y * 2, h.p.z * 11), 4));
    m.roughness = 0.13f + 0.14f * fbm(h.p * 5.0f, 3);
}

//: begin room
// The room: a tall window to the left, and lamps far behind, out of focus.
Env room_light() {
    return make_env(4096, 2048, [](Vec3 d) {
        Vec3 c = lerp(Vec3(0.085f, 0.05f, 0.034f), Vec3(0.016f, 0.018f, 0.028f), smoothstep(-0.12f, 0.35f, d.y));
        auto panel = [&](Vec3 to, float w, float h, int nx, int ny, Vec3 e) {
            Frame f(normalize(to));
            Vec3 x = normalize(cross(Vec3(0, 1, 0), f.n)), y = cross(f.n, x);
            float z = dot(d, f.n);
            if (z <= 0) return;
            float u = dot(d, x) / z / w, v = dot(d, y) / z / h;
            if (std::fabs(u) > 1 || std::fabs(v) > 1) return;
            float a = (u + 1) / 2 * nx, b = (v + 1) / 2 * ny;        // glazing bars
            a -= std::floor(a); b -= std::floor(b);
            if (std::min(a, 1 - a) < 0.045f || std::min(b, 1 - b) < 0.035f) return;
            c += e;
        };
        panel({-1.0f, 0.75f, -0.15f}, 0.50f, 0.72f, 2, 3, Vec3(10.5f, 11.0f, 12.0f));
        panel({0.9f, 0.55f, 1.0f}, 0.40f, 0.30f, 1, 1, Vec3(2.6f, 1.7f, 0.95f));
        for (int i = 0; i < 60; i++) {
            Sampler s(900 + i, 1);
            float az = 0.55f + (s.next1() - 0.5f) * 1.9f, el = -0.02f + 0.30f * s.next1(), hue = s.next1(), size = 0.008f + 0.007f * s.next1();
            Vec3 at = normalize(Vec3(std::sin(az), el, -std::cos(az)));
            if (dot(d, at) > std::cos(size)) c += lerp(Vec3(1, 0.36f, 0.08f), Vec3(1, 0.72f, 0.40f), hue) * lerp(1.5f, 9.0f, s.next1());
        }
        return c;
    });
}
//: end room

int main(int argc, char **argv) {
    const int W = argc > 2 ? atoi(argv[1]) : 1600, H = argc > 2 ? atoi(argv[2]) : 1000;
    const char *out = argc > 3 ? argv[3] : "out/18_final.png";

//: begin setup
    Scene sc;
    Env env = room_light();
    sc.env = &env;
    Material b = plastic(Vec3(1), 0.25f); b.texture = board_texture;
    sc.box({0, -0.25f, 0}, {9.4f, 0.5f, 9.4f}, 0, sc.add(b));
    Material t = plastic(Vec3(1), 0.4f); t.texture = table_texture;
    sc.quad({-9, -0.5f, 9}, {18, 0, 0}, {0, 0, -16}, sc.add(t));
    Material mw = plastic(Vec3(1), 0.2f); mw.texture = ivory_texture;
    Material mb = plastic(Vec3(1), 0.15f); mb.texture = ebony_texture;
    int white = sc.add(mw), black = sc.add(mb);
    int brass = sc.add(metal({0.91f, 0.70f, 0.36f}, 0.4f));

    Mesh P = pawn(), R = rook(), B = bishop(), Q = queen(), K = king();
    auto place = [&](const char *list) {         // "Kc1" is a white king on c1; lower case is black
        for (const char *p = list; *p; p += p[3] ? 4 : 3) {
            bool is_white = *p < 'a';
            int file = p[1] - 'a', rank = p[2] - '1', mat = is_white ? white : black;
            Sampler s(file * 8 + rank, 7);       // nobody centres pieces perfectly
            Vec3 at(file - 3.5f + 0.1f * (s.next1() - 0.5f), 0.0005f, 3.5f - rank + 0.1f * (s.next1() - 0.5f));
            float turn = 2 * PI * s.next1();
            char kind = is_white ? *p : *p - 32;
            if (kind == 'K') turn = -0.8f;       // so that the cross catches the window
            sc.mesh(kind == 'P' ? P : kind == 'R' ? R : kind == 'B' ? B : kind == 'Q' ? Q : K, at, 1, turn, mat);
            if (kind == 'R')
                for (int i = 0; i < 5; i++) sc.mesh(ring_block(0.19f, 0.28f, 1.06f, 1.17f, i * 2 * PI / 5, (i + 0.68f) * 2 * PI / 5), at, 1, turn, mat);
            if (kind == 'Q')
                for (int i = 0; i < 9; i++) sc.sphere(at + Vec3(0.222f * std::cos(turn + i * 2 * PI / 9), 1.612f, 0.222f * std::sin(turn + i * 2 * PI / 9)), 0.034f, mat);
            if (kind == 'K') {                   // a cross, in brass
                sc.box(at + Vec3(0, 1.90f, 0), {0.055f, 0.25f, 0.055f}, turn, brass);
                sc.box(at + Vec3(0, 1.93f, 0), {0.18f, 0.055f, 0.0545f}, turn, brass);
            }
        }
    };
    place("Kc1 Rd8 Bg5 Pa2 Pb2 Pc2 Pe4 Pf2 Pg2 Ph2 ke8 qe6 bf8 rh8 pa7 pe5 pf7 pg7 ph7");
    sc.build();
    printf("%zu triangles\n", sc.bvh.tris.size());

    Camera cam;
    cam.pos = {-3.1f, 1.75f, 3.0f}; cam.look_at = {0.55f, 0.72f, -3.0f}; cam.fov = 28;
    cam.lens_radius = 0.085f; cam.blades = 7;
    Vec3 rook_at(-0.5f, 0.6f, -3.5f);            // focus on the rook that gives mate
    cam.focus = dot(rook_at - cam.pos, normalize(cam.look_at - cam.pos));
//: end setup

    TraceOptions o; o.clamp = 20; o.max_depth = 24;
    Image img = render_scene(sc, cam, W, H, quality(2048), o, SOBOL);

//: begin develop
    // Glare: a little of every bright spot is scattered by the lens itself.
    Image glow(W, H), tmp(W, H);
    int rad = W / 40;
    auto blur = [&](const Image &in, Image &to, int dx, int dy) {
        #pragma omp parallel for
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) {
                Vec3 s; float n = 0;
                for (int k = -rad; k <= rad; k++) {
                    int px = std::min(W - 1, std::max(0, x + k * dx)), py = std::min(H - 1, std::max(0, y + k * dy));
                    float g = std::exp(-4.0f * k * k / (rad * rad));
                    s += in.at(px, py) * g; n += g;
                }
                to.at(x, y) = s / n;
            }
    };
    blur(img, tmp, 1, 0); blur(tmp, glow, 0, 1);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            float r2 = sqr((x + 0.5f) / W - 0.5f) + sqr((y + 0.5f) / H - 0.5f);
            img.at(x, y) = lerp(img.at(x, y), glow.at(x, y), 0.05f) * (1 - 0.55f * r2);   // and a vignette
        }
    save(img, out, 1.0f, ACES);
//: end develop
}
