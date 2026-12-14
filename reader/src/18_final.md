# The final image

Time to make something you would hang on a wall.

{{fig 18_final.png | Paul Morphy against the Duke of Brunswick and Count Isouard. Paris, 1858, after 17. Rd8 mate.}}

It is a real position, from one of the most famous games ever played. White has given up nearly everything, and the rook in front, protected by a bishop you can't see, has just ended it. One piece is left out on purpose. Black still has a knight on b8, beyond the left edge of the frame. Knights can't be turned on a lathe.

## What is in it

**Pieces.** Each is an outline of ten to twenty points, rounded at the corners and spun around an axis. About 690,000 triangles in total.

{{code chapters/18_final.cpp#pieces}}

**Materials.** Wood, under varnish. The position of a point decides which square it belongs to, and each square draws its grain from a different place in the same imaginary trunk. The varnish has a slightly uneven roughness, which you can see where the board reflects the window.

{{code chapters/18_final.cpp#board}}

**Light.** One tall window to the left, large enough to give soft shadows. A weak warm light from behind the camera. And sixty small lamps far away, which only exist to be out of focus.

{{code chapters/18_final.cpp#room}}

**Camera.** Low, as if you had your chin on the table. The focus is on the rook.

{{code chapters/18_final.cpp#setup}}

**Development.** A touch of glare, a faint vignette, and the ACES curve.

{{code chapters/18_final.cpp#develop}}

## What makes a render look real

Roughly in order of how much they helped, here and in general:

1. **Light with a shape.** A window reflected in varnish says more than any texture. Lighting made of large, bright, *bounded* areas on a dark background nearly always beats even light from all sides.
2. **Roughness that varies.**
3. **Rounded edges.** In reality no edge is perfectly sharp, and each one catches a thin line of light. In `lathe`, the parameter `corner` does this.
4. **Imperfection.** Every piece stands slightly off-centre, and is turned by a random angle. No two squares match.
5. **A lens.** Focus on one thing, and let go of the rest.
6. **Tone mapping.**
7. **Something to look at.** Hume spent over fifteen hours arranging the final scene, after all the programming was done. That is normal.

Work at a tenth of the resolution and with few samples. Change one thing at a time. Look at photographs of similar things, constantly.

## Where to go from here

**Make difficult light easier**

- *Bidirectional path tracing* grows paths from both ends, the camera and the lamp, and connects them. Better for lamps in corners and behind shades.
- *Photon mapping* and its descendants (SPPM, VCM) are made for caustics.
- *Metropolis light transport* finds one good path and explores its neighbourhood.
- *Path guiding* learns, while rendering, where the light comes from.
- *ReSTIR* lets neighbouring pixels and frames share their good samples. It is what makes path tracing in games possible.

**Make light more real**

- *Spectral rendering* carries wavelengths in place of red, green and blue. It gives rainbows, and correct colours under strange lamps. pbrt's 4th edition works this way throughout.
- *Subsurface scattering* for skin, wax and marble. *Hair* and *cloth* have models of their own.

**Make it faster**

- *The GPU.* A graphics card can be ten to a hundred times as fast as a processor, and modern ones trace rays in hardware. pbrt's chapter on [wavefront rendering](https://www.pbr-book.org/4ed/Wavefront_Rendering_on_GPUs) explains how the program has to be turned inside out.
- *Adaptive sampling* spends samples where the noise is.
- *Wider trees*: BVH nodes with four or eight children, tested at once with SIMD instructions.

**Make better pictures**

- Load models and an environment map, and write an exporter for Blender. Hume did, and it made the final scene possible.
- Enter something in a [rendering competition](https://graphics.stanford.edu/courses/cs348b-competition/), or just make a wallpaper that nobody else has.

The last idea is the best one. Pick a picture you want to exist, and add only what that picture needs.
