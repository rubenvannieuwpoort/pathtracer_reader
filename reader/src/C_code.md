# Code tour and listings

All of these are files in the `code` folder. There is no need to copy anything from here.

## Where to find things

| File | What is in it | First used |
|---|---|---|
| `pt/vec.h` | vectors, colours, coordinate frames | 1 |
| `pt/shapes.h` | rays, hits, and how to hit each kind of shape | 1 |
| `pt/image.h` | images, tone mapping, writing PNG, reading HDR | 1 |
| `pt/sampler.h` | random numbers, and shaping them | 2 |
| `pt/camera.h` | the camera, and the loop over pixels | 2 |
| `pt/scene.h` | the list of everything | 3 |
| `pt/lights.h` | aiming at lamps | 6 |
| `pt/material.h` | BRDFs | 7 |
| `pt/integrator.h` | the path tracer | 9 |
| `pt/bvh.h`, `pt/mesh.h` | triangles in bulk | 10 |
| `pt/texture.h` | noise and patterns | 11 |
| `pt/env.h` | light from the surroundings | 12 |
| `pt/denoise.h` | the denoiser | 16 |

Each file only includes files above it in spirit: shapes know nothing of materials, and materials know nothing of lamps. Everything is in headers, so each chapter compiles with one command and no build system to speak of.

## Use your own models and skies

~~~~ cpp
Mesh m = load_obj("model.obj");
scene.mesh(m, Vec3(0, 0, 0), 1.0f, 0.0f, scene.add(plastic({0.6f, 0.2f, 0.1f}, 0.3f)));
scene.build();                                   // once, after the last mesh
~~~~

For an environment map, download an `.hdr` file (not `.exr`) and run

~~~~ sh
make build/12_environment && ./build/12_environment sky.hdr
~~~~

## The shared files

{{listing pt/vec.h}}
{{listing pt/shapes.h}}
{{listing pt/image.h}}
{{listing pt/sampler.h}}
{{listing pt/camera.h}}
{{listing pt/scene.h}}
{{listing pt/lights.h}}
{{listing pt/material.h}}
{{listing pt/integrator.h}}
{{listing pt/bvh.h}}
{{listing pt/mesh.h}}
{{listing pt/texture.h}}
{{listing pt/env.h}}
{{listing pt/denoise.h}}

## The chapters

{{listing chapters/cornell.h}}
{{listing chapters/studio.h}}
{{listing chapters/01_rays.cpp}}
{{listing chapters/02_monte_carlo.cpp}}
{{listing chapters/03_light.cpp}}
{{listing chapters/04_path_tracer.cpp}}
{{listing chapters/05_is_it_right.cpp}}
{{listing chapters/06_lights.cpp}}
{{listing chapters/07_glass.cpp}}
{{listing chapters/08_rough.cpp}}
{{listing chapters/09_mis.cpp}}
{{listing chapters/10_triangles.cpp}}
{{listing chapters/11_textures.cpp}}
{{listing chapters/12_environment.cpp}}
{{listing chapters/13_camera.cpp}}
{{listing chapters/14_samples.cpp}}
{{listing chapters/15_fog.cpp}}
{{listing chapters/16_denoise.cpp}}
{{listing chapters/17_fields.cpp}}
{{listing chapters/18_final.cpp}}

## Tests and build

{{listing tests/test.cpp}}
{{listing Makefile}}
