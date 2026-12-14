# The camera as a camera

We judge whether a picture is real by comparing it with *photographs*. So imitate the camera as well: its lens, its sensor, and the way it turns light into an image.

## Depth of field

Our camera is a pinhole, with everything in focus from here to the horizon. A real lens has width. Light from one point of the scene passes through all of the lens, and is brought together again in one spot only if that point lies in the **plane of focus**. From any other distance, it lands as a disc.

{{diagram lens | Light from a point in the plane of focus (blue) meets again on the film. Light from a point behind it doesn't, and makes a disc.}}

Two facts give us a method. All rays from one spot of film meet at one point in the plane of focus, wherever they pass through the lens. And the ray through the centre goes straight on. So find the point where the old pinhole ray crosses the focal plane, choose a random point on the lens, and shoot from there to that point.

{{code pt/camera.h#camera}}

That is one more random choice for each path. The average takes care of the rest, as always.

{{fig 13_aperture.png | The same view through a pinhole, a small lens and a large lens, focused on the yellow ball.}}

{{fig 13_bokeh.png | With a six-sided aperture, small lamps out of focus turn into hexagons. Photographers call this bokeh.}}

A wide aperture tells the viewer where to look. It also says something about *size*. Extreme blur makes a scene look like a miniature, since we only see that in close-ups. For a believable lens, work in real units: a 50 mm lens at f/2 has a radius of 12.5 mm.

## From light to picture

Light in a scene can span a factor of a million. A screen manages a few hundred. Something has to give, and until now that was everything above 1, cut off without mercy. Highlights become flat white patches with hard edges, and bright colours shift in hue, because red, green and blue don't reach the limit together.

Film and camera makers solved this with a curve: nearly straight in the middle, and bending gently as it approaches white. This is **tone mapping**.

{{plot tone | From light in the scene to brightness on the screen, for grey. Clamping reaches white less than three stops above middle grey. The others keep room for several more.}}

The colours need care as well. Very bright colours on film fade to white, and we have learned to read that as *bright*. A lamp that stays pure red looks like a red sticker.

{{compare 13_tone_clamp.png | 13_tone_agx.png | clamped | AgX | Glowing balls in four colours, with matte ones in front. Clamping turns red into salmon and blue into cyan.}}

{{compare 13_tone_aces.png | 13_tone_neutral.png | ACES | Khronos Neutral | Two other choices.}}

- **ACES** (here a simple fit by Krzysztof Narkowicz) has strong contrast and a filmic look. It shifts some hues. Most pictures in this reader use it.
- **Khronos Neutral** leaves ordinary colours exactly alone and only compresses the highlights. Use it when a product has to have the right colour.
- **AgX** is the softest. Bright colours fade evenly to white. Blender now uses it by default.

{{code pt/image.h#tonemappers}}

None of them is correct. This is the one step that is taste, not physics. Hume counts good tone mapping among the three things that matter most for realism, and it takes ten lines, so try it early.

**Exposure** comes first: multiply the image by a constant before the curve. If a render looks dull, try one stop up or down (a factor of 2) before touching the lamps. Save the raw floating point image too, and you can do this without rendering again.

## Small imperfections

Lenses aren't perfect, and a little of that helps:

- **Glare.** Some light scatters inside the lens, so bright things have a soft halo. Blend in a few percent of a blurred copy of the image, *before* tone mapping.
- **Vignetting.** The corners are slightly darker.
- **Motion blur.** The shutter is open for a while. Give each path a random moment in time, and move things accordingly.

Restraint is everything here. If someone notices the effect, it is too strong. The last chapter uses 5% glare and a faint vignette.

## Try it

1. Photograph something simple on a table, then render the same thing. Compare them side by side. The differences will teach you more than any book.
2. Give the aperture the shape of a heart.
3. Focus by clicking on a pixel: trace one ray through it, and use that distance.

**Further reading.** pbrt: [Projective camera models](https://www.pbr-book.org/4ed/Cameras_and_Film/Projective_Camera_Models), [Film and imaging](https://www.pbr-book.org/4ed/Cameras_and_Film/Film_and_Imaging). The [Khronos article](https://modelviewer.dev/examples/tone-mapping) on tone mapping compares curves with interactive pictures.
