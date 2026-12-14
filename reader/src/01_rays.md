# An image from nothing

A picture is a grid of pixels, and each pixel has a colour. To choose it we ask one question: *what would you see if you looked through this pixel?* This chapter builds just enough to ask it.

{{diagram camera | For each pixel, we shoot a ray from the eye through the image plane, and find what it hits first.}}

## Rays

A ray starts at a point $\mathbf o$ and travels in a direction $\mathbf d$. Every point on it can be written as

$$\mathbf p(t) = \mathbf o + t\,\mathbf d, \qquad t > 0.$$

We always keep $\mathbf d$ at length 1, so that $t$ is a distance. When a ray hits something we will want to know where, how far away, and which way the surface faces there. That last one is the *normal*: the direction that sticks straight out.

{{code pt/shapes.h#ray}}

Ignore `ns`, `uv`, `light` and `eps` for now; later chapters use them. `Vec3` is three floats with the usual arithmetic, and it serves for points, directions and colours alike.

## Hitting a sphere

A sphere is every point at distance $r$ from a centre $\mathbf c$. Put the ray into that definition and you get a quadratic equation in $t$: no solutions if the ray misses, two if it goes in and comes out.

There is a way to see the answer without solving anything. Walk along the ray to the point closest to the centre. If that point is further than $r$ from the centre, the ray misses. Otherwise Pythagoras tells us how far to back up to reach the surface.

{{code pt/shapes.h#hit_sphere}}

One convention matters here. `h.t` starts out huge, and a hit function only reports something *closer* than that. So to find the nearest object, try all of them with the same `Hit`:

{{code chapters/01_rays.cpp#closest}}

## The camera

Put the eye somewhere and have it look along $-z$. Imagine a window one unit in front of it. Its height follows from the field of view: for a vertical angle of $\phi$, the window reaches $\tan(\phi/2)$ above and below the centre. A pixel is a small square of that window, and its ray runs from the eye through the middle of it.

{{code chapters/01_rays.cpp#main}}

There are no lights yet, so this colours each surface by its normal: $x$, $y$ and $z$ become red, green and blue.

{{fig 01_normals.png | Normals as colours. This view is worth keeping around for debugging: a wrong normal is obvious here and puzzling everywhere else.}}

`save` writes a PNG. The format can hold uncompressed data, so the writer is short enough to have no dependencies. Like all the plumbing, it is in [Appendix C](C_code.html).

## A first attempt at light

The oldest shading trick is to make a surface brighter the more it faces the light, with the cosine of the angle: $\max(0, \mathbf n \cdot \mathbf l)$.

{{fig 01_lambert.png | Cosine shading with one distant light. It looks like a computer made it.}}

Why does this look so fake? The dark sides are completely black, because no light reaches them except straight from the source. The balls cast no shadows, so they seem to float. In a real room light arrives from everywhere, having bounced off everything else first. To find the colour of one point we would have to *add up light from every direction*. That is an integral, and a nasty one, so next we need a way to compute nasty integrals.

## Try it

1. Move the eye inside one of the spheres. What do you expect, and which line of `hit_sphere` makes it work?
2. Add a shadow: from each hit point, trace a second ray toward the light, and paint the point black if something is in the way. You will probably see speckles. [Chapter 3](03_light.html) explains them.

**Further reading.** pbrt: [Spheres](https://www.pbr-book.org/4ed/Shapes/Spheres), [Projective camera models](https://www.pbr-book.org/4ed/Cameras_and_Film/Projective_Camera_Models). For a gentler pace, [*Ray Tracing in One Weekend*](https://raytracing.github.io/books/RayTracingInOneWeekend.html) spends a whole short book on this material.
