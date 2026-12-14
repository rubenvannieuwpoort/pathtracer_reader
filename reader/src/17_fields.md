# Distance fields

Here is a completely different way to describe shapes, in which a few lines of code can hold endless detail.

## Marching

A **signed distance function** takes a point and answers one question: how far is it to the nearest surface? (Negative means inside.) For a sphere that is `length(p) - r`.

To find where a ray hits such a shape, ask for the distance, and move ahead by that much. Nothing is closer, so you can't go through anything. Repeat until the distance is practically zero.

{{diagram march | Sphere tracing. The steps shrink when the ray passes close to something, and grow again behind it.}}

{{code pt/shapes.h#hit_sdf}}

The normal comes from measuring the distance a little to each side: it points where the distance grows fastest.

## Building with functions

With distances, combining shapes is easy. The **union** of two shapes is the smaller of the distances, their **intersection** is the larger, and to **subtract** a shape, flip its sign. If you round off the minimum where two distances are nearly equal, shapes melt together:

{{code chapters/17_fields.cpp#sdf_shapes}}

{{fig 17_csg.png | Left: a rounded cube intersected with a ball, minus three cylinders. Right: four balls in a smooth union.}}

Doing this with triangles is remarkably hard. The price is speed: one ray may need a hundred evaluations, where a BVH finds its triangle in a few dozen cheap steps.

One warning: the function may report *less* than the true distance, but never more. `max` and `smooth_min` both underestimate, which only costs time. Stretching a shape along one axis overestimates, and leaves holes.

## A shape with no end

Hume's final image shows a **Mandelbox** on a pedestal. It comes from a rule like the one behind the Mandelbrot set. Take a point. If it lies outside a box, fold it back in. If it is inside a small sphere, turn it inside out. Scale it up, add the original position, repeat. Points that never escape belong to the shape.

While doing this, keep track of how much space has been stretched. At the end, divide by it, and the size of the result becomes an estimate of the distance.

{{code chapters/17_fields.cpp#mandelbox}}

{{fig 17_mandelbox.png | The Mandelbox with one corner cut away, in sunlight. No triangles, and no data: the shape is the function above.}}

The path tracer doesn't know that it is dealing with something strange. Sunlight, blue shadows and light bouncing around in the crevices all come from the loop of chapter 9.

## Try it

1. Change `scale` to $-1.5$ or 3, and the radius of the spheres. Each value is a different world. The bounding sphere may have to change too.
2. Put the camera *inside*.
3. Repeat space: `p.x - round(p.x)` turns one column into an endless colonnade.
4. Build one of Hume's portals: a rectangle that sends rays on into a different scene.

**Further reading.** Inigo Quilez's list of [distance functions](https://iquilezles.org/articles/distfunctions/), and his articles on combining them. Mikael Hvidtfeldt Christensen on [the Mandelbox](http://blog.hvidtfeldts.net/index.php/2011/11/distance-estimated-3d-fractals-vi-the-mandelbox/).
