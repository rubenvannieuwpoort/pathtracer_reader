# Aiming at the light

Our path tracer waits for paths to stumble into the lamp. But we *know* where the lamp is. So at every bounce, let us also look straight at it.

## Splitting the light in two

Divide the light arriving at a point into two parts: light that comes **directly** from a lamp, and light that comes from anything else. For the first part, choose a point on the lamp and check that nothing is in the way. For the second, continue the path as before.

One rule is essential: **count nothing twice**. If we now add the lamp's light on purpose at every bounce, then we must ignore it when a path runs into the lamp by chance. The one exception is the very first ray from the camera, because nobody has aimed for the lamp yet.

{{code chapters/06_lights.cpp#path_nee}}

This is called *next event estimation*. It is the single largest improvement in this reader:

{{compare 06_blind.png | 06_aimed.png | waiting for luck | aiming | 16 paths for each pixel, both ways. Aiming has 69 times less squared error, so waiting for luck would need 69 times as many paths to match it. Both have the same average.}}

## Densities over area and over angle

We pick a point uniformly on the lamp, so the density is $1/A$ *per unit of area*. But the rendering equation integrates over *directions*. Densities have units, and we need to convert.

{{diagram nee | A lamp covers a smaller solid angle when it is far away or turned away from us.}}

How much solid angle does a small piece of lamp cover, as seen from the surface? It shrinks with the square of the distance $d$, and with the cosine of the angle $\theta_\ell$ at which the lamp faces us. Less solid angle for the same area means a higher density per solid angle:

$$p_\omega = \frac{1}{A}\cdot\frac{d^2}{\cos\theta_\ell}.$$

{{code pt/lights.h#light_quad}}

The familiar rule that light falls off with the square of the distance comes out of this formula. We never put it in.

> When two estimators disagree, suspect this conversion first. Every density in the renderer is per unit *solid angle*, and the comments say so.

The check that nothing is in the way has a trap of its own, which caught me. [Appendix B](B_bugs.html) has the story.

{{code pt/lights.h#light_visible}}

## Spherical lamps

Picking a uniform point on a sphere wastes half of the samples on its far side. Hume's renderer does something better, from pbrt. Seen from any point outside it, a sphere fills a round *cone* of directions. Sample that cone uniformly, and every sample faces the lamp.

{{code pt/lights.h#light_sphere}}

The odd-looking `cone_one_minus_cos` computes $1-\cos\theta$ without subtracting two nearly equal numbers. For a small or distant lamp the plain version would lose most of its digits.

{{fig 06_sizes.png | Three lamps that give off the same amount of light. A small lamp gives hard shadows and a large one gives soft shadows.}}

Photographers know this well. A bare bulb is harsh, and a big diffuser is flattering. If you want your renders to look good, start with large light sources.

## Many lamps

With several lamps, pick one at random and divide by the chance of having picked it. That is the same estimator again, now over a list in place of an integral. The interface we use from here on hides the details:

{{code pt/lights.h#light_interface}}

`light_pdf` answers the reverse question: if some other method had produced this direction, how likely would *we* have been to choose it? Nothing needs it yet. Chapter 9 will.

With hundreds of lamps it pays to choose more cleverly, in favour of bright and nearby ones.

## Try it

1. Shrink the lamp to almost nothing while keeping its power the same. How does the noise behave now, compared with the first exercise of chapter 4?
2. Choose lamps in proportion to their power. Which line of `light_pdf` has to change along with `sample_light`?

**Further reading.** pbrt: [Light sampling](https://www.pbr-book.org/4ed/Light_Sources/Light_Sampling), [The light transport equation](https://www.pbr-book.org/4ed/Light_Transport_I_Surface_Reflection/The_Light_Transport_Equation).
