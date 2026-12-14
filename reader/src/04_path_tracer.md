# The first path tracer

The light arriving at a point is the light leaving some other point. So the rendering equation contains itself, which suggests recursion: to estimate the light at one point, trace a random ray, and estimate the light at the point *it* hits.

## From recursion to a loop

If each point sent out ten rays, five bounces would need a hundred thousand of them. Send just one. The estimate stays correct on average, and what we follow is now a single **path** that wanders through the scene until it finds a light or gives up.

{{diagram path | A path, followed backwards from the camera. The throughput β is the product of everything that happened so far: the fraction of any light found at the end that would make it back to the camera.}}

A path needs no recursion, only one running product. Call it the **throughput**, $\beta$. It starts at 1, and each bounce multiplies it by $f\cos\theta/p$. Whenever the path runs into something that glows, we add $\beta \times$ its emission to the pixel.

{{code chapters/04_path_tracer.cpp#path}}

That is a complete, correct path tracer.

## When to stop

Light can bounce forever, but we can't. If we cut paths off after a fixed number of bounces, we lose a little light, and the picture is slightly too dark however long we render. That is *bias*.

**Russian roulette** avoids it. At each bounce the path survives with probability $q$. If it survives, divide $\beta$ by $q$. On average nothing changes: a fraction $q$ of the paths each count $1/q$ times as much. We choose $q$ from the throughput itself, so that paths which can hardly contribute any more are usually dropped and important ones usually live. The first three bounces are exempt, because they carry most of the picture.

## The Cornell box

Our test scene was built for real at Cornell University in the 1980s, so that renderings could be compared with measurements. It has a lamp, two boxes, and one red and one green wall.

{{code chapters/cornell.h#cornell}}

{{fig 04_cornell.png | The Cornell box, with 8,192 paths for each pixel. Look at the sides of the two boxes: the red and green on them is light that bounced off the walls. The ceiling is lit only by light coming back up.}}

Compare this with the last picture of chapter 1. The difference is *global illumination*: light that arrives by way of other surfaces. Here it is built up one bounce at a time:

{{fig 04_bounces.png | Light after at most 1, 2 and 3 bounces. With one bounce the ceiling and the shadows are black. The second adds the coloured reflections. After the third, changes become hard to see.}}

## From light to pixels

The numbers we compute are proportional to light. Image files are not: they store roughly the square root, because our eyes are better at telling dark shades apart than bright ones. The conversion is called sRGB encoding.

{{code pt/image.h#srgb}}

Forgetting it is a classic mistake that makes everything too dark and contrasty, and people then "fix" it by adding fake lights. Do all arithmetic in linear light, and encode once, at the very end.

Values above 1 are simply cut off for now. The lamp has radiance 17, so it shows up as flat white. [Chapter 13](13_camera.html) treats this properly.

## The price

{{fig 04_noise.png | 16, 256 and 4,096 paths for each pixel.}}

Each picture here has sixteen times as many paths as the one before, and so a quarter of the noise. The problem is not that our estimate is wrong, but that it is *unlucky*. A path adds nothing unless it happens to run into the lamp, and the lamp is small. At 16 paths, most pixels have seen no light at all.

In chapter 6 we will stop waiting for luck. First, something more important: how do we know any of this is right?

## Try it

1. Make the lamp four times smaller and four times as bright. The picture should be the same apart from the shadows' edges. What about the noise?
2. Remove the Russian roulette and cut paths off at 5 bounces. How much darker does the image get? Now paint the walls with albedo 0.95 and try again.

**Further reading.** pbrt: [Path tracing](https://www.pbr-book.org/4ed/Light_Transport_I_Surface_Reflection/Path_Tracing), [A simple path tracer](https://www.pbr-book.org/4ed/Light_Transport_I_Surface_Reflection/A_Simple_Path_Tracer). Kevin Beason's [smallpt](https://www.kevinbeason.com/smallpt/) is a famous path tracer in 99 lines, and you can now read it.
