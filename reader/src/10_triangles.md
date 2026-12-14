# Triangles, a great many of them

Spheres only go so far. Nearly every 3D model in the world is a **mesh** of triangles. We need to hit one triangle, and then to hit one among millions without trying them all.

{{fig 10_knot.png | A torus knot of 960,000 triangles.}}

## One triangle

Any point in a triangle is a weighted average of its three corners: $\mathbf p = w\,\mathbf p_0 + u\,\mathbf p_1 + v\,\mathbf p_2$, with $w + u + v = 1$ and none of them negative. Set that equal to $\mathbf o + t\mathbf d$, and you have three equations with three unknowns: $t$, $u$ and $v$. Möller and Trumbore solve them with a few cross products:

{{code pt/shapes.h#hit_triangle}}

The weights are useful beyond the test. Any property stored at the corners can be blended with them, such as texture coordinates. Or normals:

{{fig 10_smooth.png | The same 1,800 triangles. Left: each with its own flat normal. Right: normals blended between the corners. Look at the outline, which is still made of straight pieces.}}

That is *smooth shading*, or Phong shading. From here on a hit has two normals: `n`, the true one, for deciding which side we are on, and `ns`, the smoothed one, for shading.

## Boxes within boxes

Testing a million triangles for each ray would take days for each picture. Instead, wrap groups of triangles in boxes. If a ray misses a box, it misses everything inside.

{{diagram bvh | Boxes within boxes, and the tree they form.}}

Do this recursively and you get a tree, the **bounding volume hierarchy** (BVH). Each node holds a box and either two children or a few triangles:

{{code pt/bvh.h#bvh_node}}

To test a box, note that it is where three slabs overlap. Work out when the ray enters and leaves each slab. It is inside the box from the *last* entry until the *first* exit, if that interval isn't empty.

{{code pt/bvh.h#hit_box}}

To trace a ray, walk down the tree, visiting the **nearer child first**. As soon as something is hit, every box that starts beyond it can be skipped.

{{code pt/bvh.h#bvh_traverse}}

## Where to split

To build the tree, start with all the triangles, divide them into two groups, and repeat. The simplest choice is to cut the box in half along its longest side.

A better one asks what a split will *cost*. The chance that a random ray through the parent also hits a child is proportional to the child's *surface area*. So the expected work is

$$\text{cost} \;\propto\; A_\text{left} N_\text{left} + A_\text{right} N_\text{right}.$$

This is the **surface area heuristic** (SAH). Trying every possible split would be slow, so we sort triangles into 16 bins along each axis and only consider the borders between bins.

{{code pt/bvh.h#bvh_build}}

{{plot bvh | Time for one ray on one processor core. From 384 triangles to 3 million is 8,192 times as many, and takes less than three times as long with a BVH.}}

On this mesh SAH is only about 10% faster than the simple cut, because the triangles are all about the same size and evenly spread. That is the best case for the simple method. Real scenes have tiny, detailed things in large, empty rooms:

{{fig 10_cost.png | Nodes visited for each pixel, for four copies of the knot from large to tiny, standing on a floor of two huge triangles. Left: cutting in the middle, 11.5 nodes on average. Right: SAH, 8.9 nodes.}}

## Meshes from files

`load_obj` in `pt/mesh.h` reads the common OBJ format, so any model you can download or export from Blender will do:

{{code pt/mesh.h#mesh}}

The models in this reader are made by formulas instead, so that the project has no files to download. The knot is a tube swept along a curve, and the chess pieces of the last chapter are outlines spun around an axis.

## Try it

1. Colour the hits by `h.uv` and by triangle number.
2. Render a model with many thin, diagonal triangles, such as a fence or a tree. Where does the BVH struggle?
3. Put the same mesh in a scene a thousand times without storing it a thousand times: keep one BVH, and transform the *ray* instead. This is called instancing.

**Further reading.** Jacco Bikker's series [How to build a BVH](https://jacco.ompf2.com/2022/04/13/how-to-build-a-bvh-part-1-basics/) is the best hands-on treatment. pbrt: [Triangle meshes](https://www.pbr-book.org/4ed/Shapes/Triangle_Meshes), [Bounding volume hierarchies](https://www.pbr-book.org/4ed/Primitives_and_Intersection_Acceleration/Bounding_Volume_Hierarchies).
