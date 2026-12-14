# Field guide to bugs

Start with what you see. Most of these happened to me, and two of them happened while I was writing this reader.

| What you see | Likely cause | Where |
|---|---|---|
| Dark speckles or rings on lit surfaces | Rays hit the surface they start from: the offset is missing or too small | [Chapter 3](03_light.html) |
| Light leaks under objects, shadows detached | The offset is too large | [Chapter 3](03_light.html) |
| Everything too dark and contrasty | No sRGB encoding | [Chapter 4](04_path_tracer.html) |
| Everything washed out | sRGB encoding applied twice | [Chapter 4](04_path_tracer.html) |
| Slightly too dark, worst in corners | Paths cut off, or roulette without reweighting | [Chapter 5](05_is_it_right.html) |
| Too bright by a factor near 2 or 3 | A forgotten $\cos\theta$ or $\pi$ | [Chapter 5](05_is_it_right.html) |
| Lit surfaces too bright once you aim at lamps | Lamps counted twice: by aiming, and again when a path hits them | [Chapter 6](06_lights.html) |
| Brightness changes wrongly with a lamp's size or distance | Density per area not converted to solid angle | [Chapter 6](06_lights.html) |
| Lamps missing from mirrors, or no light through glass | Emission ignored after a *specular* bounce | [Chapter 7](07_glass.html) |
| Black rims on glass objects | Wrong normal or inverted ior when leaving; path limit too low | [Chapter 7](07_glass.html) |
| Rough metal looks dirty | Energy lost between facets | [Chapter 8](08_rough.html) |
| Isolated, very bright pixels | Rare paths with huge weights: a density that is too low where the light is strong | [Chapter 12](12_environment.html) |
| Solid black or white pixels that never go away | NaN or infinity. Find the division. | [Chapter 5](05_is_it_right.html) |
| Each pixel shows the same noise pattern | All pixels have the same random seed | [Chapter 14](14_samples.html) |
| Facets visible in shading | Per-face normals: interpolate them | [Chapter 10](10_triangles.html) |
| Dark bands where light grazes a smoothed mesh | Smoothed normals disagree with the real ones; use more triangles | [Chapter 10](10_triangles.html) |

## Case 1: the streaky rook

{{fig B_uv_bug.png | A chess piece for the last chapter. Matte white, with one large light. Far right: a check of its normals, which were fine.}}

Dark streaks, only on some triangles. They looked like self-intersection, so I first suspected the offset. The same streaks appeared with flat normals and with the piece at the origin, which ruled out smoothing and precision.

The real cause was in the triangle test. It wrote its results $u$ and $v$ *before* it had finished deciding whether the triangle was hit. If a later triangle was rejected halfway, it had already overwritten the position stored for the correct one. The distance stayed right, but the point did not.

My test suite compared the fast triangle search with the slow one and passed, because it only compared distances. The test now also checks that the hit point lies at that distance along the ray. Before the fix, 8,381 of the 12,914 rays that hit something had the wrong position.

**Lessons.** Write outputs only on success. And when a bug slips past a test, fix the test too.

## Case 2: the lamp in its own shadow

{{fig B_near_lamp.png | The ceiling above a large round lamp, from a first version of the last picture in chapter 6.}}

See the dark spot above the lamp? In the caption I had explained it as the lamp's own shadow, in light that comes back up from the floor. That sounds plausible. It is also wrong: direct light is at its *strongest* there.

Comparing the two strategies settled it. Following the material gave 0.902, which is the exact answer. Aiming at the lamp gave 0.03.

Two small safety margins were working against each other. The shadow ray started a little off the surface, *closer* to the lamp, but still travelled 99.9% of the original distance. For a nearby lamp the first margin was larger than the second, so the ray reached the lamp, and the lamp counted as an obstacle to its own light. The fix is to measure the distance again from the new starting point.

**Lessons.** If you can explain an artefact, check the explanation with a number. And have two ways to compute everything.

## A method for finding them

1. **Make it small.** One object, one light, one bounce.
2. **Make it certain.** Choose a case whose answer you can work out on paper, such as a matte floor under a uniform sky, or the furnace.
3. **Show the insides.** Use normals, distance, throughput or the number of bounces as colours.
4. **Swap one part.** Try uniform sampling for clever sampling, all triangles for the BVH, one strategy for the other. The mean should never change. If it does, you have found the part.
