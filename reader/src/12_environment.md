# Light from everywhere

Our scenes have been lit by lamps, or by a plain sky. Real light is messier: windows, clouds, a white wall on the left, the photographer's shirt. This chapter lights a scene with a *picture of the surroundings*, which is the cheapest way to make a render look real.

## The map

An **environment map** stores the radiance arriving from every direction, as an image. The horizontal axis is the compass direction, and the vertical one runs from straight up to straight down. It is treated as infinitely far away, so a ray that hits nothing looks up its direction there.

It has to be an image of *light*, not a normal photo. The sun is hundreds of thousands of times brighter than blue sky, and that ratio is what casts shadows. Ordinary image files stop at 255. The `.hdr` format stores a shared exponent with each pixel, so it can hold such ranges. The code reads those files, and [Poly Haven](https://polyhaven.com/hdris) has hundreds of free ones. Here we compute our own, so that nothing needs downloading:

{{code chapters/12_environment.cpp#skies}}

{{fig 12_noon.png | Midday sun. The shadows are blue because they are lit by the sky and not by the sun. We did nothing to get that.}}

{{fig 12_moods.png | The same scene at dusk and in a studio. Only the map has changed.}}

## Finding the sun

In our map the sun covers about one part in forty thousand of all directions. A random direction almost never finds it, and when it does, it brings an enormous value. So sample the map in proportion to its brightness.

That is the inversion method from chapter 2, on a grid of pixels. Make a running total of the brightness of each row, and pick a row by finding where a random number falls in it. Then do the same for the columns within that row.

{{code pt/env.h#env}}

Two details. Rows near the poles are squeezed together on the sphere, so each pixel's brightness is multiplied by $\sin\theta$. And a small constant is added everywhere, so that no direction has density zero: a direction that *can* carry light but is *never* chosen means bias.

The environment is now one more lamp in `sample_light`. Multiple importance sampling covers it without any extra work.

{{fig 12_strategies.png | 32 samples per pixel. Left: following the material, which hardly ever finds the sun, and so misses most of the light. Middle: aiming, which handles the sun but makes reflections noisy. Right: both.}}

Look at the left image again. It isn't merely noisy, it seems to show a different scene: an overcast evening. Its average is right in theory, but the missing sunlight is concentrated in a few white dots. If a scene gets brighter the longer you render it, this is what is going on.

## Fireflies

Even with MIS, a few pixels stay stubbornly bright. They come from paths like floor → mirror ball → sun. Aiming can't find those, for the mirror allows only one exact direction, and following finds them once in a blue moon with a huge value. They are caustics, as in chapter 7, but with the harshest lamp there is.

The honest cures are more samples, a larger sun, or a better algorithm. The practical cure is to **clamp**: limit what a single indirect path may add. That removes some real light, so it is bias, accepted with open eyes. The two larger images above use it. The comparison of strategies doesn't, and neither should any test.

## Try it

1. Download a few `.hdr` files and run `./build/12_environment sky.hdr`. Compare an overcast sky, a forest and a city at night.
2. Rotate the map to move the sun behind the objects. Light from behind is the photographer's favourite trick. Why does it look so good?
3. Make the sun its real size (0.0047 radians). You will need a map with more pixels, or a separate lamp for the sun.

**Further reading.** pbrt: [Infinite area lights](https://www.pbr-book.org/4ed/Light_Sources/Infinite_Area_Lights).
