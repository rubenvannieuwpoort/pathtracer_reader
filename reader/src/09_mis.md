# Two strategies at once

We have two ways to find light: continue in a direction that suits the *material*, or aim at a *lamp*. Which is better depends on the scene, and often on the pixel. This chapter combines them so that we always get the better of the two.

## Each fails somewhere

The classic test, by Eric Veach, has four lamps from tiny to large, reflected in four metal plates from smooth to rough.

{{compare 09_bsdf.png | 09_light.png | following the material | aiming at lamps | 32 samples per pixel with each strategy. The plates run from smooth, at the back, to rough, at the front.}}

**Following the material** works for the large lamp in the smooth plate. The reflection goes in almost one direction, and we pick that direction. For the tiny lamp and the rough plate it fails: we pick from a wide range of directions, and the lamp is hardly ever among them.

**Aiming at the lamps** is the other way round. For the smooth plate and the large lamp, we choose points all over the lamp, but only a tiny part of it lies in the narrow reflection. Most samples give nearly nothing, and a few give a huge value.

In chapter 2's terms, the integrand is a product, $f \times L$. Each strategy follows the shape of one factor and ignores the other.

## Weights

Could we average the two images? That keeps half of the noise from whichever is worse. And a sample with a very low density that happens to land on something bright is terribly loud, so averaging doesn't help much.

Veach's answer is **multiple importance sampling** (MIS). Take one sample with each strategy, and give each a weight that depends on *how likely both strategies were to choose that direction*:

$$w_a = \frac{p_a^2}{p_a^2 + p_b^2}$$

If I found this direction with density $p_a$, but the other strategy would have found it far more easily, my weight is close to 0, and I leave it to the other one. The weights for any one direction add up to 1, so the total remains unbiased. This is the *power heuristic*. Without the squares it also works, but slightly less well here.

{{code pt/integrator.h#heuristic}}

{{fig 09_mis.png | Both strategies with MIS, again with 32 samples of each. Every combination of plate and lamp is now clean.}}

| Strategy, 32 samples | Relative squared error |
|---|---|
| following the material | 3.06 |
| aiming at lamps | 0.58 |
| both, with MIS | 0.007 |

The result isn't a compromise between the two. It is better than either of them nearly everywhere, because the errors came from a small number of terrible samples, and those are exactly the ones that receive a weight close to zero.

## The finished integrator

Here is the loop that the rest of this reader uses. It has the same structure as chapter 4, with all that we have learned built in.

{{code pt/integrator.h#trace}}

Follow the two MIS weights. In step 1, the path has run into light by following the material, and asks `light_pdf` how likely aiming would have been. In step 2 it has aimed, and asks `bsdf_pdf` the reverse. After a perfect mirror or glass there is no competition, because aiming could not have worked, so the weight is 1.

The weights need *the density the other strategy would have used for this direction*, and that is why every sampling function in this renderer comes with a matching density function. Keep them next to each other in your code. When they drift apart you get an image that is slightly and invisibly wrong. So `make test` renders one scene with all three strategies and compares the averages. They agree to within 0.1%.

{{fig 09_clean.png | The same scene after 2,048 samples.}}

## Where you are now

This is a real renderer. The main loop of pbrt's own path tracer has the same steps in the same order. What follows adds *things to render* and *ways to look at them*, and the loop above hardly changes again.

## Try it

1. Replace the power heuristic with plain averaging ($w = \tfrac12$) and look at the plates.
2. Plot the two weights as colours: red for light found by following, green for light found by aiming. The plates make a beautiful pattern.

**Further reading.** pbrt: [Improving efficiency](https://www.pbr-book.org/4ed/Monte_Carlo_Integration/Improving_Efficiency) for MIS itself, and [A better path tracer](https://www.pbr-book.org/4ed/Light_Transport_I_Surface_Reflection/A_Better_Path_Tracer) for the loop. Chapter 9 of [Veach's thesis](https://graphics.stanford.edu/papers/veach_thesis/) is the original, and it is surprisingly readable.
