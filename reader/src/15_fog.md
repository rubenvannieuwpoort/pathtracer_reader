# Fog

Until now, light only changed when it hit a surface. But air holds dust, water and smoke, and then light can turn around in the middle of nowhere.

{{fig 15_beams.png | A lamp far above a ceiling with three slots, in slightly misty air.}}

## Three things that can happen

As light crosses a fog, over each small stretch some is **absorbed**, some is **scattered** into another direction, and the rest passes. If we call the total chance of an event per unit of length $\sigma$, the fraction that gets through a distance $d$ untouched is

$$T(d) = e^{-\sigma d}.$$

That is Beer's law from chapter 7 again.

## Choosing where to turn

We treat the first event the way we treat everything: at random, with the right probabilities. The distance until the next event has density $\sigma e^{-\sigma t}$. Inversion gives $t = -\ln(1-u)/\sigma$.

- If $t$ is *less* than the distance to the next surface, the path turns in mid-air.
- Otherwise it reaches the surface, and everything goes on as before.

The chance of reaching the surface is exactly $T(d)$, so transmittance and probability cancel, and the throughput doesn't change. It is the same gift as with cosine sampling.

## The BRDF of a droplet

In mid-air there is no normal and no cosine. Instead of a BRDF there is a **phase function**, which gives the distribution of the new direction. Nearly everyone uses the one that Henyey and Greenstein devised in 1941 for dust between the stars. Its single parameter $g$ says how strongly light keeps going forward.

{{code chapters/15_fog.cpp#fog}}

Real mist scatters strongly forward ($g$ around 0.8 or more). That is why fog glows when you look toward the sun, and looks dull with the sun behind you.

## The loop, with air

The path tracer gets one new branch. At a point in the air it does what it does on a surface: aim at a lamp, then choose a direction, with MIS between the two. Light on its way to or from a lamp now also loses the part that the fog takes.

{{code chapters/15_fog.cpp#trace_fog}}

The fog lives in a box, and `span` finds the part of a ray inside it. In my first version the fog was endless, and it ruined the beam picture: fog right next to the small, fierce lamp produced rare paths of enormous value, and 8,192 samples were not enough to calm them. With the box, 245 samples looked better. *Where* a scene has no interesting light, it pays to have nothing at all.

{{fig 15_density.png | Nearly clear air, light haze and thick fog.}}

## Where this leads

Everything translucent is this same process: milk, wax, marble, skin. The "fog" is inside the object and a thousand times denser, and light that enters at one point leaves at another. That is *subsurface scattering*, and the loop above can already do it, though it needs hundreds of bounces.

Clouds and smoke vary in density from place to place. Then $\ln$ no longer gives the distance directly. *Delta tracking* solves this neatly: pretend the fog has its maximum density everywhere, and at each event roll a die to decide whether it was real.

## Try it

1. Change $g$ from $-0.8$ to $0.9$ in the beam picture. How does the brightness of the beams change, seen from the side?
2. Put a fog inside a glass sphere, and make a glass of milk.
3. Implement delta tracking, with `fbm` as the density, and you have clouds.

**Further reading.** pbrt: [Volume scattering](https://www.pbr-book.org/4ed/Volume_Scattering), [Volume scattering integrators](https://www.pbr-book.org/4ed/Light_Transport_II_Volume_Rendering/Volume_Scattering_Integrators).
