# Better random numbers

Random points clump. Throw 256 darts at a square, and some areas get several while others get none. Those gaps and clumps are the noise in our pictures. So don't use random numbers, or not quite.

{{plot points | 256 points. Random ones leave holes. Sobol points are spread evenly, but in a visible pattern. Scrambling removes the pattern and keeps the evenness.}}

## Even, but not regular

The obvious remedy is a grid. But a grid forces you to decide the number of samples in advance, and has the false patterns of chapter 2.

**Low-discrepancy sequences** are cleverer. The Sobol sequence places points one after another so that each falls into a gap left by the earlier ones. Take the first 256, cut the square into 256 equal cells of *any* shape such as 16 × 16, 4 × 64 or 256 × 1, and every cell holds exactly one point. (`make test` checks that.) The code is a handful of bit operations:

{{code pt/sampler.h#sobol}}

Used as it is, every pixel would get the same points, and make the same errors. You would see that as a texture over the image. **Owen scrambling** shuffles the points randomly, in a way that keeps the one-per-cell property. Each pixel gets its own shuffle.

## Many dimensions

A path needs dozens of random numbers: where in the pixel, where on the lens, which point on the lamp, which direction at each bounce. Sequences do exist for many dimensions, but their quality drops.

A simple alternative works well. Make each *decision* with a fresh two-dimensional Sobol pattern, independently scrambled and shuffled. Every decision is then evenly covered by itself, and they don't influence each other.

{{code pt/sampler.h#sampler}}

This is why the interface has `next1` and `next2` instead of only single numbers. `next2` promises that the *pair* is well spread.

## What it buys

{{compare 14_random.png | 14_sobol.png | random | Sobol, scrambled | 16 samples per pixel, with a soft shadow and a wide open lens.}}

{{plot error | The error falls faster with Sobol points, so the advantage grows with the number of samples.}}

In this scene, Sobol points give 1.6 times less squared error at 16 samples and 1.9 times less at 1,024. Put differently, they do the work of nearly twice as many random samples.

It works best where a pixel depends smoothly on few numbers, like depth of field, soft shadows from one large lamp, and antialiasing. It helps least deep in a path, after many bounces, where everything is jumbled. But it never hurts, and costs a few nanoseconds.

> **A trap.** Use sample counts that are powers of two: 16, 64, 256. The evenness guarantee only holds for complete sets.

## Seeds

Whatever generator you use, two pixels must never share a sequence. With the same seed everywhere, all pixels make the same choices, and the noise turns into a pattern that looks like a dirty window. Here the seed is a *hash* of the pixel and sample number. That also makes every render repeatable, whichever processor core does the work.

## Try it

1. Turn off the scrambling and look at the picture.
2. Replace `next2` with two calls to `next1`. How much of the gain remains?
3. Read about *blue noise*, which spreads the error between neighbouring pixels so that the eye averages it away.

**Further reading.** pbrt: [Sobol' samplers](https://www.pbr-book.org/4ed/Sampling_and_Reconstruction/Sobol_Samplers). [Burley 2020](https://jcgt.org/published/0009/04/01/) describes the method used here, and is easy to read.
