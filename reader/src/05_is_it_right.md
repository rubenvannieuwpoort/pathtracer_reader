# Is it right?

A wrong path tracer makes pictures too. Often they look fine. A missing factor of two looks like a brighter lamp, and a wrong density looks like a slightly different material. Since your eyes won't tell you, build the habit of testing now, while the program is small.

## The furnace

Put a perfectly white object in a world that glows equally in every direction. Every path, however it bounces, must end up with a throughput of exactly 1. So the object should be *invisible*. This is called the **white furnace test**.

{{code chapters/05_is_it_right.cpp#furnace}}

To see what it catches, here is a bounce with three bugs to choose from, all of them easy to write by accident:

{{code chapters/05_is_it_right.cpp#buggy}}

{{fig 05_furnace.png | The furnace test. From left to right: correct; the cosine forgotten; Russian roulette without the reweighting; and directions chosen uniformly but divided by the cosine density.}}

The second image has exploded. Each bounce doubles the light on average, and paths caught where the ball touches the ground bounce many times. The third is too dark in the crevice, where paths are long. The first is flat grey, as it should be, apart from a little noise in the crevice.

And so is the fourth, although it is wrong.

## What the furnace cannot see

In the last variant the numerator and the density agree with each other, so $f\cos\theta/p$ is always 1 and the furnace is happy. But the directions were not really drawn with that density. In a world where all directions are equally bright, *which* direction you choose doesn't matter, so this test can't notice.

A different test does notice: **compute the same thing in two ways and compare.**

{{fig 05_compare.png | The same bug in the Cornell box. Left: correct. Middle: wrong density. Right: the difference, blue where the wrong version is too dark and orange where it is too bright. Overall it loses 10% of the light.}}

Side by side, would you have spotted it? I would have called the middle one fine. This is why the difference image matters.

## A working set of tests

`make test` runs these for our renderer. They are worth copying.

- **Furnace.** Nothing creates energy. Run it for each material, at several angles and roughnesses.
- **Densities integrate to 1.** Average $p(\omega)\cdot 4\pi$ over uniform random directions.
- **Samplers match their densities.** The average direction that `sample` returns should equal the average weighted by `pdf`. This catches the bug above.
- **Fast against slow.** The clever structure of chapter 10 must find exactly the same hits as testing every triangle.
- **Strategies agree.** Later chapters give us several ways to render the same scene. Their averages must match to well within a percent.

These found real mistakes while I was writing this reader. The furnace showed my rough plastic losing up to 30% of its light at shallow angles. And one test that was *too weak* let a bug through: the fast triangle search returned the right distance with the wrong position. Comparing strategies exposed a third, which I had already explained away in a caption. [Appendix B](B_bugs.html) tells both stories.

## Other habits

- **Look at the average, not just the picture.** More samples must not change the image's mean. If it drifts as you add samples, something is biased or has rare, huge values.
- **Never hide NaNs.** One invalid number turns a whole pixel black or white. Find the division by zero that caused it.
- **Make runs repeatable.** Our random numbers depend only on the pixel and the sample number, so a bad pixel stays bad and you can step through it.
- **Compare with another renderer.** Hume rendered the same scene in Blender's Cycles and checked that the two matched. That is the strongest test there is, and it lets you tune materials in a comfortable editor.

## Try it

1. Change the furnace so that it does catch the fourth bug. (Hint: what if the world were white above and black below? What should the answer be then?)
2. Break something in your own path tracer on purpose, and see which test notices.

**Further reading.** pbrt puts unit tests of this kind next to its source, and discusses checking in [Monte Carlo basics](https://www.pbr-book.org/4ed/Monte_Carlo_Integration/Monte_Carlo_Basics).
