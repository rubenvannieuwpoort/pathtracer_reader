# Plan for the reader

## Version 1: rough plan, from memory, before consulting sources

Guiding idea: every chapter ends in an image, and every chapter starts from
something visibly wrong or missing in the previous chapter's image.

1. **An image from nothing**: pixels, a camera, rays, hitting a sphere.
2. **Light, measured**: radiance, irradiance, solid angle, the cosine; BRDFs;
   the rendering equation.
3. **Monte Carlo**: estimating integrals with random samples; variance; noise
   falls as 1/sqrt(N); importance sampling.
4. **The first path tracer**: recursion to loop, throughput, diffuse surfaces,
   Cornell box, Russian roulette.
5. **Less noise, same time**: direct light sampling, then multiple importance
   sampling.
6. **Materials**: mirrors, glass, Fresnel; microfacets (GGX); rough metals;
   plastic.
7. **Geometry**: triangles, meshes, bounding volume hierarchy.
8. **Making it look like a photograph**: depth of field, environment lighting,
   tone mapping, antialiasing filter.
9. **Volumes**: absorption, scattering, fog.
10. **Better samples and denoising**: stratification, low discrepancy, denoise.
11. **Final image and where to go next**: spectral, bidirectional, ReSTIR, GPU.

Appendices: full listings, maths refresher.

## What the sources changed

| Source | What it changed |
|---|---|
| Yūbinkyoku (site and project report) | Hume names three drivers of realism: path traced global illumination, physically based materials, and good HDR tone mapping. Tone mapping gets a real treatment. Textures and bump mapping were missing from my draft: added. Distance fields and the Mandelbox: added as a fun chapter. Sampling the cone a spherical light subtends: added. Checking renders against a reference: became a whole chapter. |
| pbrt, 4th edition | Monte Carlo comes *before* radiometry, so integrals are never scary. MIS moves *after* glossy materials, because without them it solves no visible problem. One light sample plus one BSDF sample per bounce. Rounding error and ray offsets treated explicitly. |
| Dupuy & Benyoub 2023 | GGX visible normal sampling in about eight lines, replacing the older, longer routine. |
| Turquin (ILM) | Energy compensation for rough metal as one multiplication. |
| Burley 2020 | Hash-based Owen scrambling: good Sobol samples with no tables. |
| Bikker's BVH series | BVH layout and the binned SAH build. |

## Version 2: the plan as written

Part I, Foundations: 1 Rays · 2 Monte Carlo · 3 Light · 4 The first path tracer · 5 Is it right?
Part II, Less noise, better surfaces: 6 Sampling lights · 7 Mirrors and glass · 8 Rough surfaces · 9 Multiple importance sampling
Part III, Richer worlds: 10 Triangles and the BVH · 11 Textures · 12 Environment light · 13 The camera as a camera
Part IV, Further: 14 Better random numbers · 15 Fog · 16 Denoising · 17 Distance fields · 18 The final image
Appendices: A Maths refresher · B Field guide to bugs · C Code tour and full listings · D Resources

## Technology

C++ used as "C with vector operators": structs, free functions, no class
hierarchies, no dependencies, OpenMP for threads. Plain C has no operator
overloading, and the shading maths reads far better with it. JavaScript would
need WebGL or patience.

Code shown in the reader is extracted from the files that actually run, so the
two cannot drift apart.
