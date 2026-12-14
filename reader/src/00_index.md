# Light, Simulated

This reader takes you from an empty folder to this picture:

{{fig 18_final.png | The last chapter's image. There are no photographs and no downloaded models in it: every shape, texture and lamp is computed by the code in this project.}}

The program that made it is a *path tracer*. It follows light through a scene, one random path at a time, and averages the results. At its core is a loop that fits in thirty lines. Soft shadows, colour bleeding from one wall onto another, reflections, bright patches under glass and blurred backgrounds all come out of that one idea. None of them is a special effect that somebody added.

You need to be able to program, and to be comfortable with vectors and the idea of an integral. [Appendix A](A_maths.html) refreshes both. No graphics experience is assumed.

## How it is organised

Each chapter starts with something that is wrong or missing in the previous chapter's picture, and ends with a better picture.

- **Foundations** (chapters 1 to 5) builds the smallest honest path tracer and shows how to check it.
- **Less noise, better surfaces** (6 to 9) makes it practical, and adds metal, glass and plastic. After chapter 9 you have a real renderer.
- **Richer worlds** (10 to 13) adds triangle meshes, textures, light from the sky, and a camera with a lens. This is where pictures start to look like photographs.
- **Further** (14 to 18) is a set of independent topics, and then the final image. Read these in any order.

If you want quick results, read 1 to 9 in order and then skip to whatever picture you like best.

## The code

Everything is in the `code` folder beside this reader. It needs a C++ compiler and `make`, and nothing else.

~~~~ sh
cd code
make ch04                  # build and run chapter 4; pictures go to code/out
QUALITY=0.1 make ch04      # the same with a tenth of the samples, for a quick look
make test                  # check the mathematics
~~~~

Files in `code/chapters` are short programs, one for each chapter. Files in `code/pt` are the parts they share. The code fragments in this reader are cut from those files by the script that builds these pages, so what you read is what runs. When a chapter only needs the *interface* of something, such as how a ray meets a triangle, it shows just that. The rest is in the full listings in [Appendix C](C_code.html).

The language is C++, used as if it were C with arithmetic on vectors: plain structs, plain functions, no class hierarchies. In plain C, `a + b * t` becomes `add(a, scale(b, t))`, and shading code becomes hard to check against a formula.

> **Write your own.** You will learn far more by typing your own version, in any language you like, than by running this one. Use the code here as something to compare against when your picture looks wrong. [Appendix B](B_bugs.html) shows what common mistakes look like.

## Two sources above all

[*Physically Based Rendering*](https://www.pbr-book.org) by Pharr, Jakob and Humphreys, called **pbrt** here after its renderer, is the standard reference. It is free online and complete, and more than a thousand pages long. Each chapter here ends by naming the sections that go deeper.

[Yūbinkyoku](https://thume.ca/ray-tracer-site) is Tristan Hume's path tracer, written in about a month for a university course. It shows how far one person can get in a side project. Hume's [report](https://thume.ca/ray-tracer-site/report.pdf) names three things that matter most for realism: global illumination, physically based materials, and good tone mapping. That list shaped this reader.

[Appendix D](D_resources.html) lists everything else that was used.
