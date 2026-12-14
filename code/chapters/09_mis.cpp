// Chapter 9: multiple importance sampling, on Veach's classic test scene.
#include "../pt/integrator.h"

int main() {
//: begin veach
    Scene sc;
    int wall = sc.add(diffuse(Vec3(0.4f)));
    sc.quad({-20, -1, 10}, {40, 0, 0}, {0, 0, -20}, wall);
    sc.quad({-20, -1, -5}, {40, 0, 0}, {0, 30, 0}, wall);
    // Four plates, smooth at the back to rough at the front, each tilted so
    // that the camera sees the lights reflected in it.
    Vec3 eye(0, 3.2f, 13), lights_at(0, 4.6f, -1.5f);
    float rough[] = {0.07f, 0.16f, 0.28f, 0.45f};
    for (int i = 0; i < 4; i++) {
        Vec3 c(0, 1.9f - 0.85f * i, -1.6f + 1.75f * i);
        Vec3 n = normalize(normalize(eye - c) + normalize(lights_at - c));
        Vec3 x(1, 0, 0), up = cross(n, x);
        sc.quad(c - 4.0f * x - 0.55f * up, 8.0f * x, 1.1f * up, sc.add(metal(Vec3(0.75f), rough[i])));
    }
    // Four lights of equal power, from tiny to large.
    Vec3 tint[] = {{1, 0.45f, 0.35f}, {1, 0.9f, 0.4f}, {0.4f, 1, 0.5f}, {0.4f, 0.6f, 1}};
    float radius[] = {0.04f, 0.14f, 0.4f, 0.95f};
    for (int i = 0; i < 4; i++)
        sc.sphere(lights_at + Vec3(-3.4f + 2.2f * i, 0, 0), radius[i], sc.add(light(tint[i] * (0.9f / sqr(radius[i])))));
//: end veach
    Camera cam; cam.pos = eye; cam.look_at = {0, 1.95f, 0}; cam.fov = 36;

    Image ref = render_scene(sc, cam, 398, 300, quality(8192));
    const char *names[] = {"out/09_bsdf.png", "out/09_light.png", "out/09_mis.png"};
    for (Strategy st : {BSDF_ONLY, LIGHT_ONLY, MIS}) {
        TraceOptions o; o.strategy = st; o.max_depth = 5;
        Image img = render_scene(sc, cam, 398, 300, 32, o);
        printf("strategy %d: relative squared error %.4f\n", (int)st, rel_mse(img, ref));
        save(img, names[st], 2.2f, ACES);
    }
    save(render_scene(sc, cam, 800, 600, quality(2048)), "out/09_clean.png", 2.2f, ACES);
}
