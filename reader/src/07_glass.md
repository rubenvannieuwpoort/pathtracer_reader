# Mirrors and glass

So far everything has been matte. This chapter adds the opposite: surfaces so smooth that light leaves in one exact direction.

## Mirrors

A mirror sends light from $\omega_i$ out at the mirrored angle. In the local frame, where the normal is $z$, reflection just flips two signs: $(x, y, z) \to (-x, -y, z)$.

A mirror's BRDF is zero everywhere except in one direction, where it is infinite. You can't evaluate it, but you can *sample* it: there is only one direction to choose, and the weight is the fraction of light reflected. So we now need two ways to ask about a material, and the rest of the renderer will treat them as a pair:

- **evaluate**: how much light goes from this direction to that one? Aiming at lamps needs this.
- **sample**: give me a direction to continue in, with its weight and density.

{{code pt/material.h#bsdf_sample}}

For perfectly smooth materials, evaluating gives zero. The chance that a point we picked on a lamp lies *exactly* in the mirror direction is nil, so aiming is useless. Light can then only be found by the path running into it, and the path must count it in full. The `specular` flag is there to say so.

## Glass

Light that reaches glass splits. Some is reflected and the rest passes through, bent according to **Snell's law**:

$$\sin\theta_i = \eta \,\sin\theta_t, \qquad \eta = \frac{\text{ior of the far side}}{\text{ior of the near side}}.$$

The *index of refraction* (ior) says how much the material slows light down: 1 for air, 1.33 for water, 1.5 for common glass, 2.4 for diamond.

{{diagram refract | Left: light entering glass splits into a reflected and a refracted part. Right: inside the glass, light that hits the surface at a shallow angle cannot get out at all.}}

How much is reflected follows from the **Fresnel equations**, which depend on the angle:

{{code pt/material.h#fresnel}}

{{plot fresnel | The fraction of light reflected. Seen head-on, glass reflects only 4%, but near 90° everything becomes a mirror. From the inside, everything beyond 41.8° is reflected. Gold reflects little blue light head-on, but that too goes to 100% at the edge.}}

This curve is one of the strongest cues that something is real. Look at a window, a table top or a wet road: head-on you see into it, and at a low angle you see a mirror. **Everything has Fresnel**, even materials you think of as dull. Renders without it look like painted cardboard.

We can't follow both parts, so we choose at random: reflect with probability $F$, refract with probability $1 - F$. The weight is then $F/F$ or $(1-F)/(1-F)$, which is 1 either way.

Tinted glass absorbs light along the way. Equal thicknesses remove equal *fractions*, which gives an exponential, known as Beer's law: after a distance $d$, a fraction $e^{-a d}$ is left.

{{fig 07_ior.png | Index of refraction 1.02, 1.33 (water), 1.5 (glass) and 2.4 (diamond), and then glass that absorbs green and blue. The amber ball is darker where light travels further through it.}}

> **A detail we skip.** When light enters glass its radiance is also multiplied by $\eta^2$, because the same light is squeezed into a narrower cone. On the way out this is undone. Since our camera and lamps are never inside the glass, the two always cancel and we leave both out. A renderer with an underwater camera can't do this.

## Caustics

{{fig 07_cornell.png | Glass and mirror in the box. The bright patch below the glass ball is a caustic: light from the lamp, focused by the ball. There is a second one low on the green wall.}}

Nobody programmed the bright patch on the floor. It is made of paths that go floor → glass → lamp. It is also by far the noisiest part of the picture. From the floor, aiming at the lamp is blocked by the glass, so these paths can only be found by luck, as in chapter 4. This is the main weakness of path tracing, and chapter 18 lists the methods that attack it. Meanwhile, large light sources help a great deal.

## Try it

1. Put an air bubble in the glass ball: a smaller sphere with ior $1/1.5$. Why does that work?
2. Give the glass a slightly different ior for red, green and blue, choose one colour at random for each path, and weight it by 3. You have dispersion: rainbows.

**Further reading.** pbrt: [Specular reflection and transmission](https://www.pbr-book.org/4ed/Reflection_Models/Specular_Reflection_and_Transmission), [Dielectric BSDF](https://www.pbr-book.org/4ed/Reflection_Models/Dielectric_BSDF).
