# Cheating, carefully

The last bit of noise is the most expensive. Halving it always costs four times the work, however little is left. At some point it is cheaper to *guess* what the clean picture looks like.

{{compare 16_noisy.png | 16_denoised.png | 8 samples | 8 samples, denoised | The filter takes 0.05 seconds.}}

## Blurring without blurring

Neighbouring pixels usually have nearly the same light, so averaging them removes noise. But a plain blur also smears every edge. We must average only pixels that *belong together*. How can we tell, when the colours themselves are noisy?

By looking at things that are not. At the first hit, each ray knows the surface's colour, its normal and its distance, all nearly free of noise:

{{code pt/denoise.h#features}}

{{fig 16_features.png | Colour, normal and distance at the first hit.}}

If two pixels differ in any of these, there is an edge between them, and they shouldn't be mixed.

## The filter

Two tricks make this work well.

**Divide by the surface colour first.** What remains is the light alone, which changes smoothly even across a checkered floor. Filter that, and multiply the colour back in afterwards. The texture stays perfectly sharp, because it never went through the filter.

**Blur in growing steps.** A wide blur is slow. Instead apply a small one, 5 × 5 pixels, five times over. Leave gaps of 1, 2, 4, 8 and then 16 pixels between the points. (The French name is *à trous*, "with holes".) That covers more than a hundred pixels across for the price of 125 lookups.

{{code pt/denoise.h#denoise}}

Here it takes a twentieth of a second. The squared error drops from 0.060 to 0.0085. Without the filter, that would have taken about 48 samples in place of 8.

{{fig 16_crop.png | Enlarged: 8 samples, denoised, and a reference with 4,096 samples.}}

## What it costs

Denoising is **bias**. The result is wrong, in ways chosen to please the eye. Look closely at reflections. The first-hit features say nothing about what is *in* a mirror or on a glossy floor, so detail there gets smeared. Fine shadows can vanish too.

So use it last, on an image that is already good. Never use it to compare algorithms or to check correctness. And keep the raw picture.

The best denoisers today are neural networks, trained on pairs of noisy and clean renders. [Open Image Denoise](https://www.openimagedenoise.org) is free, works on any recent processor, and takes exactly the features above as input. For serious pictures, use that. The final image of this reader has not been denoised at all.

## Try it

1. Leave out the division by the surface colour. What happens to the floor?
2. Render two half-quality images with different seeds, and compare them. Where they differ a lot, the noise is high. Use that to decide how hard to filter each pixel.

**Further reading.** pbrt: [Further reading on image reconstruction](https://www.pbr-book.org/4ed/Cameras_and_Film/Further_Reading). The filter here follows Dammertz and others, *Edge-Avoiding À-Trous Wavelet Transform for fast Global Illumination Filtering* (2010).
