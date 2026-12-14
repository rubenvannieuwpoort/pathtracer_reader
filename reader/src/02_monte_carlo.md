# Integrals by throwing dice

Path tracing is one idea applied over and over: *you can compute an average by sampling at random*. This chapter covers that idea on its own, with no light in sight. If you take your time anywhere in this reader, take it here.

## The estimator

Suppose we want the integral of some function $f$ over $[0, 1]$. Pick a random point $x$, and evaluate $f(x)$. That single number is a terrible guess, but it is right *on average*. So do it many times and take the mean.

This works for functions of any number of variables, however jagged. Ordinary numerical integration, with a regular grid, needs $10^d$ points to have ten along each of $d$ dimensions. The light reaching one pixel after five bounces is an integral over more than ten dimensions. Grids are hopeless there, and random sampling does not care.

## Choosing points unevenly

We don't have to pick points evenly. We may prefer some regions, as long as we correct for it. Let $p(x)$ be the *probability density* with which we choose $x$: high where we sample often, and integrating to 1. Then the estimate is

$$\int f(x)\,dx \;\approx\; \frac1N \sum_{i=1}^{N} \frac{f(x_i)}{p(x_i)}.$$

Dividing by $p$ is the correction. A region we visit twice as often has each visit counted half as much. The result is correct on average for *any* $p$, provided $p$ is never zero where $f$ is not. An estimator that is correct on average is called **unbiased**.

> This formula is the engine of everything that follows. Almost every improvement in this reader is a better choice of $p$.

## Why bother choosing?

Because the noise depends on it. Here are three ways to estimate $\int_0^1 x^2\,dx = \tfrac13$:

{{code chapters/02_monte_carlo.cpp#estimators}}

All three are right on average, but a single sample typically misses by very different amounts:

| Density | Typical error of one sample |
|---|---|
| $p(x) = 1$ | 0.298 |
| $p(x) = 2x$ | 0.118 |
| $p(x) = 3x^2$ | 0 |

The last one is perfect. When $p$ is proportional to $f$, the ratio $f/p$ is the same for every sample, so there is nothing left to vary. Of course, to make $3x^2$ a proper density we had to know that $\int x^2 = \tfrac13$, which was the question. But the lesson holds: **sample more where the function is large**, and the closer $p$ follows the shape of $f$, the less noise. This is *importance sampling*.

## The price of precision

{{plot convergence | Typical error against the number of samples, averaged over 2,000 runs. Both axes are logarithmic. Every line of this kind has the same slope; a better density only moves it down.}}

The error shrinks as $1/\sqrt N$. To halve the noise you need *four times* as many samples. One more digit of accuracy costs a hundred times the work. This is the iron law of path tracing, and it is why cleverness pays off so well. The better density above has 2.5 times less error, which is the same as a computer 6.4 times as fast.

## Getting samples with the density you want

Computers give us uniform numbers in $[0, 1)$. To turn those into numbers with density $p$:

1. Integrate $p$ to get the cumulative function $P(x)$, the chance that a sample falls below $x$.
2. Set $P(x) = u$, with $u$ uniform, and solve for $x$.

For $p(x) = 2x$ we have $P(x) = x^2$, so $x = \sqrt u$. The code writes `1 - u` in place of `u`. That has the same distribution, and it avoids $x = 0$, where we would divide by zero. This recipe is the *inversion method*, and every `sample_...` function in the code comes from it or from a geometric shortcut.

## A pixel is an integral

This already improves our pictures. A pixel is not a point but a small square, and its colour should be the *average* over that square. One ray through the middle is a single, badly chosen sample.

{{fig 02_antialias.png | Stripes that get finer toward the right, with 1, 16 and 256 samples per pixel. With a single sample at the pixel's centre the fine stripes turn into large curves that do not exist. Random samples turn the same error into noise, and the noise averages out.}}

Look at what randomness did here. The regular grid gave a *confidently wrong* answer, and the curves look like real structure. Random samples gave a visibly uncertain one. Noise is a much nicer error than a false pattern: our eyes recognise it, and it goes away with patience.

The `render` function in `pt/camera.h` does this for all later chapters. It calls a function many times for each pixel, with a random position inside the pixel, and averages:

{{code pt/camera.h#render}}

The `#pragma omp` line divides the rows of the image over all processor cores. Pixels never depend on each other, so this is all the parallel programming we need.

## Try it

1. Estimate $\pi$: pick random points in a square and count how many fall inside the circle. How many points give you four correct digits? Predict it before you run it.
2. Estimate $\int_0^1 x^2 dx$ with $p(x) = 2(1 - x)$. It is still correct on average. What happens to the noise, and why?

**Further reading.** pbrt: [Monte Carlo basics](https://www.pbr-book.org/4ed/Monte_Carlo_Integration/Monte_Carlo_Basics), [Improving efficiency](https://www.pbr-book.org/4ed/Monte_Carlo_Integration/Improving_Efficiency), [The inversion method](https://www.pbr-book.org/4ed/Monte_Carlo_Integration/Sampling_Using_the_Inversion_Method). [*Ray Tracing: The Rest of Your Life*](https://raytracing.github.io/books/RayTracingTheRestOfYourLife.html) builds the same ideas up slowly and well.
