# Textures

Real surfaces are never the same all over. Wood has grain, metal has fingerprints, paint chips. This chapter lets every property of a material vary from point to point.

## One hook

When a ray hits something, and before we shade it, the material gets a chance to change itself. It receives the hit and may set anything: colour, roughness, even the normal.

{{code chapters/11_textures.cpp#materials}}

{{fig 11_textures.png | Marble, painted iron with rust, hammered copper, and a wooden table. All of the patterns are computed from the position of the hit point.}}

## Images or formulas

The usual way to texture something is with **images**. Each vertex of a mesh stores a position in the image, called $(u, v)$. You interpolate those across the triangle with the same weights as the normals, look up the pixel there, and blend the four nearest pixels so that they don't show up as blocks. Remember to undo the sRGB encoding of *colour* images (chapter 4). Roughness and normal maps hold plain numbers, so leave those alone. Sites such as [Poly Haven](https://polyhaven.com) and [ambientCG](https://ambientcg.com) have excellent free sets.

Here we use **formulas** instead: no files, no seams, and detail at any distance. Both fit the same hook, since the hit already carries `uv`.

## Noise

Nearly every natural pattern starts with a smooth random function. Give each point of an integer grid a random number, and blend between them:

{{code pt/texture.h#noise}}

A single layer looks like soft blobs. `fbm` (*fractal Brownian motion*) adds layers that are each twice as fine and half as strong, as in clouds, mountains and stains: the same structure at every scale.

The rest is play. Marble uses noise to distort where it looks up other noise, and draws a vein where the result crosses a middle value. Wood is rings around an imaginary trunk, disturbed a little. There is no physics in it, only looking hard at real marble and wood.

## Roughness does the work

{{fig 11_layers.png | Left: only the colour varies. Middle: the roughness varies too. Right: bumps as well.}}

In the left image the rust is as shiny as the paint, so it looks like a print on a smooth ball. Varying the roughness makes it into a different *material*. Highlights are what tells our eyes what something is made of, and they depend on roughness and normals far more than on colour.

> If you have an hour to improve a picture, spend it on roughness, not on colour.

## Bumps without geometry

Shading depends on the normal, so if we tilt the normal, the surface looks bumpy although it is still flat:

{{code pt/texture.h#bump}}

The function measures how steeply a height pattern rises in each direction, and leans the normal away from the slope. A *normal map* is the same idea with the normals stored in an image.

The trick has limits. The outline stays smooth, and the bumps cast no shadows on each other. It is also possible for a tilted normal and the real surface to disagree about whether a direction points outward. `Surface::consistent` checks for that, because otherwise light would leak through.

{{code pt/integrator.h#surface}}

## Try it

1. Write a leather, concrete or brushed steel material. Start from a photo, and describe in words what varies and at what scale.
2. Load an image and use it as a texture, with `h.uv`. Write it out first as a PPM file with ImageMagick: that format takes ten lines to read.
3. Add fingerprints: patches of slightly higher roughness on an otherwise clean surface.

**Further reading.** pbrt: [Textures and materials](https://www.pbr-book.org/4ed/Textures_and_Materials). Inigo Quilez has [beautiful articles](https://iquilezles.org/articles/) about noise and patterns, including [domain warping](https://iquilezles.org/articles/warp/), the marble trick.
