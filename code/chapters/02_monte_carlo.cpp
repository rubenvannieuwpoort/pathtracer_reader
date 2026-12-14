// Chapter 2: integrals by throwing dice.
#include "../pt/camera.h"

//: begin estimators
// Three ways to estimate the integral of x^2 over [0, 1], which is 1/3.
float uniform_estimate(Sampler &s) {
    float x = s.next1();                         // p(x) = 1
    return x * x;
}
float linear_estimate(Sampler &s) {
    float x = std::sqrt(1 - s.next1());          // p(x) = 2x, by inverting P(x) = x^2
    return x * x / (2 * x);
}
float perfect_estimate(Sampler &s) {
    float x = std::cbrt(1 - s.next1());          // p(x) = 3x^2, proportional to the integrand
    return x * x / (3 * x * x);
}
//: end estimators

// A test pattern with detail at every scale: coarse to the left, fine to the right.
Vec3 pattern(float x, float y) {
    float cx = x * 2 - 0.0f, r = cx * cx * 90 + 4 * y * cx;
    return Vec3(std::fmod(r, 2.0f) < 1 ? 0.9f : 0.05f);
}

int main() {
    printf("Estimating 1/3 with 1,000,000 samples\n");
    struct { const char *name; float (*f)(Sampler &); } list[] = {
        {"uniform", uniform_estimate}, {"p = 2x", linear_estimate}, {"p = 3x^2", perfect_estimate}};
    for (auto &e : list) {
        double sum = 0, sum2 = 0; const int N = 1000000;
        Sampler s(0, 0);
        for (int i = 0; i < N; i++) { double v = e.f(s); sum += v; sum2 += v * v; }
        double m = sum / N;
        printf("  %-9s mean %.5f   standard deviation of one sample %.5f\n", e.name, m, std::sqrt(std::max(0.0, sum2 / N - m * m)));
    }

    // Error against sample count, averaged over many runs, for the plot.
    FILE *f = fopen("out/02_convergence.csv", "w");
    fprintf(f, "n,uniform,linear,one_run\n");
    for (int n = 1; n <= 65536; n *= 2) {
        double e[2] = {}, one = 0;
        const int RUNS = 2000;
        for (int r = 0; r < RUNS; r++)
            for (int k = 0; k < 2; k++) {
                Sampler s(r, k); double sum = 0;
                for (int i = 0; i < n; i++) sum += list[k].f(s);
                double d = sum / n - 1 / 3.0;
                e[k] += d * d / RUNS;
                if (r == 7 && k == 0) one = std::fabs(d);
            }
        fprintf(f, "%d,%g,%g,%g\n", n, std::sqrt(e[0]), std::sqrt(e[1]), one);
    }
    fclose(f);

//: begin aa
    // A pixel is an integral too: the average of the scene over a small square.
    const int W = 264, H = 200;
    std::vector<Image> row;
    for (int spp : {1, 16, 256}) {
        Image img(W, H);
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) {
                Vec3 sum;
                for (int i = 0; i < spp; i++) {
                    Sampler s(y * W + x, i);
                    Vec2 u = spp == 1 ? Vec2{0.5f, 0.5f} : s.next2();
                    sum += pattern((x + u.x) / W, (y + u.y) / H);
                }
                img.at(x, y) = sum / (float)spp;
            }
        row.push_back(img);
    }
    save(side_by_side(row), "out/02_antialias.png");
//: end aa
}
