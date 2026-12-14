# Maths refresher

Only what the chapters use.

## Vectors

A vector $\mathbf a = (a_x, a_y, a_z)$ is a point or a direction. Its length is $|\mathbf a| = \sqrt{a_x^2 + a_y^2 + a_z^2}$, and dividing by it (*normalising*) leaves only the direction.

**Dot product.** $\mathbf a\cdot\mathbf b = a_x b_x + a_y b_y + a_z b_z = |\mathbf a||\mathbf b|\cos\theta$. For unit vectors it is the cosine of the angle between them. It is positive when they point roughly the same way, zero when perpendicular, and negative when opposed. It also tells how far $\mathbf a$ reaches along a unit vector $\mathbf b$.

**Cross product.** $\mathbf a\times\mathbf b$ is perpendicular to both. Its length is the area of the parallelogram they span, so half of it is the area of a triangle. Swapping the two flips its sign, which makes it the usual way to get a normal, and the usual way to get one that points inward by accident.

**Reflection.** Mirroring $\mathbf w$ in a unit normal $\mathbf n$, with both pointing away from the surface: $2(\mathbf w\cdot\mathbf n)\mathbf n - \mathbf w$.

**Frames.** Three perpendicular unit vectors $\mathbf t, \mathbf b, \mathbf n$ form a coordinate system. To express a vector in it, take its dot product with each of them. To go back, compute $x\mathbf t + y\mathbf b + z\mathbf n$.

## Angles in three dimensions

A direction can be given by $\theta$, the angle from the pole, and $\phi$, the angle around it:

$$(\sin\theta\cos\phi,\; \sin\theta\sin\phi,\; \cos\theta).$$

A small patch of directions covers a solid angle $d\omega = \sin\theta\,d\theta\,d\phi$. The sine appears because circles of latitude shrink toward the pole. From it follow

$$\int_{\text{sphere}} d\omega = 4\pi, \qquad \int_{\text{hemisphere}} d\omega = 2\pi, \qquad \int_{\text{hemisphere}}\cos\theta\,d\omega = \pi.$$

## Probability

A **density** $p(x)$ says how thickly samples are spread. The chance of landing between $a$ and $b$ is $\int_a^b p(x)\,dx$, and over everything it must be 1. A density can be larger than 1. It isn't a probability, and it has units: *per metre, per area, per solid angle*.

The **expected value** is the average you would get from endlessly many samples: $E[g] = \int g(x)\,p(x)\,dx$. Put $g = f/p$ into that and $p$ cancels: $E[f/p] = \int f(x)\,dx$. That one line is the proof that Monte Carlo integration works. It also shows the condition: wherever $f \ne 0$, we need $p > 0$.

The **variance** is the average squared distance from the mean, and its square root is the *standard deviation*, or typical error. Averaging $N$ independent samples divides the variance by $N$, and therefore the typical error by $\sqrt N$.

**Changing variables.** If $y = g(x)$, then equal amounts of probability must fall in corresponding places: $p_y(y)\,|dy| = p_x(x)\,|dx|$. The conversion from area to solid angle in chapter 6 is an example.

**Delta functions.** A "density" that is zero everywhere but at one point and still integrates to 1. Perfect mirrors have one. You can't evaluate it, only sample it, so the code carries a `specular` flag in place of a number.

## Floating point

A `float` has 24 bits of precision, about seven decimal digits, *relative to its size*. Near 1 the steps are 0.00000006, and near 1,000 they are 0.00006. Two habits prevent most trouble:

- Don't subtract nearly equal numbers. Rewrite the formula. For instance, $1 - \cos\theta = \dfrac{\sin^2\theta}{1 + \cos\theta}$.
- Keep the scene near the origin, and of moderate size.
