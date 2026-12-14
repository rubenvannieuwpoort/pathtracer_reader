# Rough surfaces

Most things are neither matte nor mirror. Brushed steel, varnished wood, plastic and skin all show reflections, but blurred ones. One idea covers them all.

## Microfacets

Zoom in on a rough surface, and imagine that it is made of tiny flat mirrors, tilted this way and that. Each reflects light perfectly. Together they blur it.

{{diagram facets | A rough surface up close. The more the facets vary in angle, the blurrier the reflection.}}

A facet sends light from $\omega_i$ to $\omega_o$ only if its own normal lies exactly halfway between them. Call that direction $\mathbf h$. So the brightness of the reflection depends on *how many facets point toward* $\mathbf h$. The full formula has three factors:

$$f(\omega_o, \omega_i) = \frac{F \; D(\mathbf h)\; G(\omega_o, \omega_i)}{4\cos\theta_o\cos\theta_i}$$

- $D$, the **distribution**: how densely facets point toward $\mathbf h$. This sets the size and shape of highlights.
- $G$, **masking and shadowing**: the fraction of those facets that aren't hidden behind their neighbours, from either side.
- $F$, **Fresnel**: how much each tiny mirror reflects, as in the last chapter.

## GGX

The usual choice for $D$ is called GGX, or Trowbridge–Reitz. Compared with a bell curve it has long tails: a bright centre that fades into a wide glow. Real materials do that too, and it is a large part of why modern renders look better than older ones.

{{plot ggx | The GGX distribution for three roughnesses. A smooth surface has nearly all of its facets within a few degrees of the normal.}}

{{code pt/material.h#ggx}}

The formulas for $G$ follow from $D$, if you assume that the height of a facet is unrelated to its tilt. The derivation is in pbrt. Note how `ggx_d` is written: the textbook form subtracts two numbers that are nearly equal at low roughness, and in single precision that ruins smooth surfaces.

## Sampling it

We want directions in proportion to the BRDF, or as close as we can get. The modern method picks a facet with a probability proportional to *how much of it is visible* from our side, and then reflects off it. In 2023 Dupuy and Benyoub found a strikingly short way to do that:

{{code pt/material.h#ggx_sample}}

Nearly everything cancels. The weight of a sample is just $F \cdot G_2/G_1$, which never exceeds 1. There are no wild values, whatever the angle.

{{fig 08_metal.png | Gold with roughness 0, 0.15, 0.3, 0.5, 0.7 and 1.}}

## Metals and everything else

Physically there are two families of material, and the difference matters more than any other choice you will make.

- **Metals** reflect light at the surface and absorb what gets in. The reflection itself is *coloured*: gold is yellow because it reflects less blue. A metal has no matte component at all.
- **Everything else** (*dielectrics*: plastic, wood, stone, paint, skin) reflects about 4% at the surface, *uncoloured*. The rest goes in, scatters around, picks up the pigment's colour, and comes back out as a matte base.

So a plastic ball has white highlights and a gold ball has golden ones. Swapping these is the classic beginner's material mistake.

{{fig 08_plastic.png | The same roughnesses on red plastic. The highlight stays white, and the red base never changes into a mirror.}}

Our plastic is a clear rough coat over a matte base. The base receives what the coat lets through, and part of what it sends back is reflected down again from underneath. That makes real plastic colours slightly deeper than their pigment.

{{code pt/material.h#bsdf_eval}}

To *sample* plastic, flip a weighted coin: follow the coat or follow the base. The density is then the same mixture of both densities, whichever side the coin landed on. Forgetting that last part is a common bug.

## Lost energy

Run the furnace test on white metals:

{{compare 08_furnace_loss.png | 08_furnace_fixed.png | one bounce between facets | compensated | White metals in a white furnace, with roughness 0.1 to 1. They should be invisible. Without a correction, the roughest lose a large share of the light.}}

The model follows light to one facet. On a rough surface it often hits a second, and that light has been dropped. We can measure how much is missing by simulation, once, and store it in a small table. Turquin's fix, from the film studio ILM, then makes the highlight brighter by exactly that factor. It is one line in the renderer.

{{code pt/material.h#energy}}

The same kind of table tells our plastic how much light its rough coat lets through.

## Choosing values

{{fig 08_presets.png | Silver, gold, copper and iron with roughness 0.25; black and white plastic.}}

A few rules keep materials believable:

- Keep the albedo of non-metals between about 0.03 (coal) and 0.85 (fresh snow). Pure black and pure white don't exist, and albedos near 1 make light bounce forever.
- Metal colours are bright, 0.5 and up. A "dark metal" is usually a dirty or painted one.
- Nothing is perfectly smooth or uniformly rough. [Chapter 11](11_textures.html) varies roughness over the surface, and that does more for realism than any colour.

## Try it

1. Make a row of plastics with roughness 0.3 and different base colours. Then give a *metal* each of those colours. Which of them look like something you own?
2. Add *anisotropy*, as in brushed steel: use different values of `a` for $x$ and $y$. pbrt has the formulas.
3. Harder: rough glass. The facets now also refract.

**Further reading.** pbrt: [Roughness using microfacet theory](https://www.pbr-book.org/4ed/Reflection_Models/Roughness_Using_Microfacet_Theory). [Dupuy and Benyoub](https://arxiv.org/abs/2306.05044) on sampling, and [Turquin](https://blog.selfshadow.com/publications/turquin/ms_comp_final.pdf) on lost energy. Hume used the "Disney" material of [Burley 2012](https://media.disneyanimation.com/uploads/production/publication_asset/48/asset/s2012_pbs_disney_brdf_notes_v3.pdf), which puts a set of artist-friendly controls on top of the same theory.
