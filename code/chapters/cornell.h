// cornell.h: the Cornell box, our laboratory for chapters 4 to 8 and 15.
#pragma once
#include "../pt/integrator.h"

//: begin cornell
// The room spans x and z from -1 to 1, and y from 0 to 2. The front is open.
inline Scene cornell_room(Vec3 lamp = Vec3(17, 12, 6), float lamp_size = 0.5f) {
    Scene sc;
    int white = sc.add(diffuse({0.73f, 0.73f, 0.73f}));
    int red   = sc.add(diffuse({0.65f, 0.05f, 0.05f}));
    int green = sc.add(diffuse({0.12f, 0.45f, 0.15f}));
    int l     = sc.add(light(lamp));
    sc.quad({-1, 0, 1},  {2, 0, 0}, {0, 0, -2}, white);                 // floor
    sc.quad({-1, 2, -1}, {2, 0, 0}, {0, 0, 2},  white);                 // ceiling
    sc.quad({-1, 0, -1}, {2, 0, 0}, {0, 2, 0},  white);                 // back
    sc.quad({-1, 0, 1},  {0, 0, -2}, {0, 2, 0}, red);                   // left
    sc.quad({1, 0, -1},  {0, 0, 2}, {0, 2, 0},  green);                 // right
    float s = lamp_size;
    sc.quad({-s / 2, 1.995f, -s / 2}, {s, 0, 0}, {0, 0, s}, l);         // lamp, facing down
    return sc;
}
inline Camera cornell_camera() {
    Camera c;
    c.pos = {0, 1, 4.9f}; c.look_at = {0, 1, 0}; c.fov = 29;
    return c;
}
inline Scene cornell_boxes() {
    Scene sc = cornell_room();
    int white = 0;                               // the first material added above
    sc.box({-0.33f, 0.60f, -0.28f}, {0.6f, 1.2f, 0.6f}, 0.30f, white);
    sc.box({0.35f, 0.30f, 0.32f},   {0.6f, 0.6f, 0.6f}, -0.30f, white);
    return sc;
}
//: end cornell
