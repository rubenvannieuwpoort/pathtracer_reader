# Resources

## Read these first

- **[Physically Based Rendering: From Theory to Implementation](https://www.pbr-book.org)**, 4th edition. Matt Pharr, Wenzel Jakob, Greg Humphreys. The reference: theory and a complete renderer in one book, free online. Don't read it front to back. Look things up as you need them.
- **[Yūbinkyoku](https://thume.ca/ray-tracer-site)**, Tristan Hume. A one-person path tracer, with pictures for each feature. The [report](https://thume.ca/ray-tracer-site/report.pdf) is short and candid about what took time. The portals are worth the visit.
- **[Ray Tracing in One Weekend](https://raytracing.github.io)**, Peter Shirley and others. Three small books, the gentlest start there is. The third, [*The Rest of Your Life*](https://raytracing.github.io/books/RayTracingTheRestOfYourLife.html), covers the Monte Carlo side.
- **[Eric Veach's thesis](https://graphics.stanford.edu/papers/veach_thesis/)** (1997). The source of multiple importance sampling and much else. Chapters 8 and 9 reward a careful read.

## By topic

**Materials.** [Sampling visible GGX normals with spherical caps](https://arxiv.org/abs/2306.05044) (Dupuy and Benyoub, 2023) is the routine used here, and follows [Heitz 2018](https://jcgt.org/published/0007/04/01/). [Practical multiple scattering compensation](https://blog.selfshadow.com/publications/turquin/ms_comp_final.pdf) (Turquin, 2019) covers lost energy. [Physically based shading at Disney](https://media.disneyanimation.com/uploads/production/publication_asset/48/asset/s2012_pbs_disney_brdf_notes_v3.pdf) (Burley, 2012) explains the material model that most tools now resemble.

**Geometry.** [How to build a BVH](https://jacco.ompf2.com/2022/04/13/how-to-build-a-bvh-part-1-basics/) (Jacco Bikker) is ten articles, from first principles to the GPU. [Distance functions](https://iquilezles.org/articles/distfunctions/) (Inigo Quilez) is the dictionary of shapes for chapter 17. The [Mandelbox estimator](http://blog.hvidtfeldts.net/index.php/2011/11/distance-estimated-3d-fractals-vi-the-mandelbox/) is explained by Mikael Hvidtfeldt Christensen. [Building an orthonormal basis, revisited](https://jcgt.org/published/0006/01/01/) (Duff et al., 2017) is where `Frame` comes from.

**Sampling.** [Practical hash-based Owen scrambling](https://jcgt.org/published/0009/04/01/) (Burley, 2020) is the method of chapter 14.

**Colour.** The [Khronos PBR Neutral](https://github.com/KhronosGroup/ToneMapping) specification; a [minimal AgX](https://iolite-engine.com/blog_posts/minimal_agx_implementation) by Benjamin Wrensch, on which ours is based; and [filmic-blender](https://github.com/sobotka/filmic-blender) by Troy Sobotka, which Hume used.

**Small renderers to read.** [smallpt](https://www.kevinbeason.com/smallpt/): 99 lines. [pbrt-v4](https://github.com/mmp/pbrt-v4): the one from the book.

## Things to render

- [Poly Haven](https://polyhaven.com): environment maps, textures and models, public domain.
- [ambientCG](https://ambientcg.com): surface textures, public domain.
- [pbrt's scenes](https://www.pbrt.org/scenes-v4), and Benedikt Bitterli's [rendering resources](https://benedikt-bitterli.me/resources/), which include reference images to compare with.

## What was used where

The plan for this reader was first drafted from memory, then revised against the sources. Monte Carlo moved ahead of light, and multiple importance sampling moved behind rough materials, both after pbrt. Textures, distance fields, the cone method for round lamps, and a fuller treatment of tone mapping came from Hume. `PLAN.md` in the project folder has both versions. All code was written for this reader, except for the parts credited in the files themselves: the AgX curve, and short routines published in the papers above.
