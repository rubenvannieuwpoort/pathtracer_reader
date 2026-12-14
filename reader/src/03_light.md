# Light

Now we can return to the question from chapter 1: how much light leaves a surface toward the eye, when light arrives from everywhere? We need a precise word for "how much light", and then one equation.

## Radiance

The quantity a ray carries is **radiance**, written $L$: the light flowing through a point, in a direction. It is what a camera pixel measures, and roughly what your eye calls brightness. It has one property that makes ray tracing possible. *In empty space, radiance does not change along a ray.* A white wall looks equally bright from one metre and from ten. It covers less of your view, but each part of it that you still see is as bright as before.

So to know what arrives at a point from some direction, we trace a ray that way and ask what *leaves* the first thing it hits.

## Adding up directions

Directions form a sphere around a point. Just as we measure a flat region by its area, we measure a set of directions by the area it covers on a sphere of radius 1. That is its **solid angle**. All directions together make $4\pi$, and the half above a surface makes $2\pi$. A tiny patch of directions is written $d\omega$.

{{diagram radiance | Left: light arriving through a small cone of directions dω, at an angle θ from the normal. Right: the same beam covers more surface when the surface is tilted, so each part of the surface receives less.}}

A beam that arrives at a slant spreads out over more surface, so each point receives less, by a factor $\cos\theta$. That is the cosine from chapter 1, and it belongs to the *geometry of arrival*, whatever the material.

## The surface's answer

What the surface then does with that light is described by its **BRDF**, $f(\omega_o, \omega_i)$: how much of the light arriving from $\omega_i$ is sent on toward $\omega_o$. (The letters stand for *bidirectional reflectance distribution function*.) The simplest material, **diffuse** or matte, scatters equally in every direction, like chalk or unglazed clay. Its BRDF is a constant:

$$f = \frac{\text{albedo}}{\pi}$$

The *albedo* is the fraction of light that is reflected, separately for red, green and blue. The $\pi$ is there because the cosine integrates to $\pi$ over the hemisphere. Without it, a surface of albedo 1 would send out $\pi$ times more light than it received.

Put together, the light leaving a point is

$$L_o(\omega_o) = L_e(\omega_o) + \int_{\text{hemisphere}} f(\omega_o, \omega_i)\; L_i(\omega_i)\; \cos\theta_i \; d\omega_i .$$

This is the **rendering equation** (Kajiya, 1986). In words: what you see is the light the surface emits itself, plus everything that arrives, weighted by what the surface does with it.

## Estimating it

That is an integral, so apply chapter 2. Choose a random direction with density $p$, and compute

$$\frac{f \cdot L_i \cdot \cos\theta}{p}.$$

Which $p$? The obvious choice is uniform over the hemisphere, $p = 1/2\pi$. But directions near the horizon are multiplied by a small cosine and contribute little. Better to sample them less, with $p = \cos\theta/\pi$. There is a lovely way to do it: pick a uniform point on a disk, and lift it straight up onto the dome above.

{{code pt/sampler.h#warps}}

Those functions place the normal along $z$. A `Frame` converts between that *local* space and the world:

{{code pt/vec.h#frame}}

Here is the whole thing for a single bounce, lit by the sky:

{{code chapters/03_light.cpp#one_bounce}}

{{fig 03_sky.png | Matte balls under an open sky, with one bounce. There are soft shadows where the balls touch the ground, and nobody programmed them: fewer directions reach the sky from there.}}

## Importance sampling, visibly

{{compare 03_uniform.png | 03_cosine.png | uniform | cosine | Eight samples per pixel with both densities. Drag to compare. Cosine sampling has about 30% less squared error, and it costs nothing.}}

With cosine sampling, the estimator also becomes wonderfully simple. The cosine and the $\pi$ cancel, and $f \cos\theta / p$ is just the *albedo*. Chapter 4 relies on this.

## Shadow acne

The call to `offset_point` needs explaining. Without it, this happens:

{{fig 03_acne.png | Left: rays that start exactly at the computed hit point. Right: rays that start a tiny step away from the surface.}}

Floating point numbers have limited precision, so a computed hit point lies slightly above or slightly below the real surface. If it is below, the next ray hits the same surface from the inside straight away, and the point believes it is in shadow. The cure is a small step along the normal, toward the side the new ray is going:

{{code pt/shapes.h#offset}}

The right step size depends on the size of the numbers. A `float` has about seven digits, so at coordinate 1000 it can only resolve steps of 0.00006. Our floor is a sphere of radius 1000, and with a fixed step of 0.0001 faint rings remained on it. I only noticed by looking closely. That is why `hit_sphere` scales the step with the radius. pbrt shows how to compute a safe step rigorously.

## What is missing

Look again at the sky picture. The shadows are soft, but the red ball does not tint the floor beside it. We treated anything a second ray hits as black. In reality it would be lit too, and would pass some of its light on. How much? The same equation again, at the next point. And the next.

## Try it

1. Change the sky to black, except for a small bright disc. What happens to the noise? [Chapter 6](06_lights.html) deals with it.
2. Check by hand that $\int \cos\theta \, d\omega = \pi$ over the hemisphere. (In polar coordinates $d\omega = \sin\theta\, d\theta\, d\phi$.)

**Further reading.** pbrt: [Radiometry](https://www.pbr-book.org/4ed/Radiometry,_Spectra,_and_Color/Radiometry), [Surface reflection](https://www.pbr-book.org/4ed/Radiometry,_Spectra,_and_Color/Surface_Reflection), [Managing rounding error](https://www.pbr-book.org/4ed/Shapes/Managing_Rounding_Error).
