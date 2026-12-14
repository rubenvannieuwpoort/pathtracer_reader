// test.cpp: checks on the mathematics. Run with `make test`.
#include "../pt/denoise.h"
#include "../pt/integrator.h"
#include "../pt/texture.h"

static int failures = 0;
static void check(const char *what, double got, double want, double tol) {
    bool ok = std::fabs(got - want) <= tol;
    printf("  %s %-58s %9.4f  (want %.4f +- %.4f)\n", ok ? "ok  " : "FAIL", what, got, want, tol);
    failures += !ok;
}

int main() {
    const int N = 2000000;

    printf("Densities integrate to one, and samplers agree with them\n");
    Material mats[] = {diffuse(Vec3(1)), metal(Vec3(1), 0.3f), metal(Vec3(1), 0.9f), plastic(Vec3(0.5f), 0.4f)};
    const char *names[] = {"diffuse", "metal 0.3", "metal 0.9", "plastic 0.4"};
    for (int k = 0; k < 4; k++)
        for (float c : {0.95f, 0.3f}) {
            Vec3 wo(std::sqrt(1 - c * c), 0, c);
            double integral = 0, kept = 0, mean_s = 0, mean_e = 0, alb_s = 0, alb_e = 0;
            for (int i = 0; i < N; i++) {
                Sampler s(k, i);
                Vec3 wi = sample_hemisphere(s.next2());
                float p = bsdf_pdf(mats[k], wo, wi) * 2 * PI;
                integral += p; mean_e += p * wi.x;
                alb_e += bsdf_eval(mats[k], wo, wi).x * wi.z * 2 * PI;
                BsdfSample b;
                if (bsdf_sample(mats[k], wo, true, s, b)) { kept++; mean_s += b.wi.x; alb_s += b.weight.x; }
            }
            char buf[100];
            snprintf(buf, 100, "%s, cos %.2f: pdf integral = kept samples", names[k], c); check(buf, integral / N, kept / N, 0.01);
            snprintf(buf, 100, "%s, cos %.2f: mean direction", names[k], c);              check(buf, mean_s / N, mean_e / N, 0.01);
            snprintf(buf, 100, "%s, cos %.2f: albedo, sampled = integrated", names[k], c); check(buf, alb_s / N, alb_e / N, 0.01);
        }

    printf("White furnace: nothing creates energy\n");
    for (float r : {0.1f, 0.5f, 1.0f})
        for (float c : {0.9f, 0.2f}) {
            Vec3 wo(std::sqrt(1 - c * c), 0, c);
            double m = 0, p = 0;
            Material mm = metal(Vec3(1), r), pp = plastic(Vec3(1), r);
            for (int i = 0; i < N / 4; i++) {
                Sampler s(9, i); BsdfSample b;
                if (bsdf_sample(mm, wo, true, s, b)) m += b.weight.x;
                if (bsdf_sample(pp, wo, true, s, b)) p += b.weight.x;
            }
            char buf[100];
            snprintf(buf, 100, "white metal, roughness %.1f, cos %.1f", r, c); check(buf, m / (N / 4), 1, 0.02);
            snprintf(buf, 100, "white plastic, roughness %.1f, cos %.1f", r, c); check(buf, p / (N / 4), 1, 0.02);
        }

    printf("Light sampling densities\n");
    {
        Scene sc;
        int l = sc.add(light(Vec3(1)));
        sc.quad({-1, 2, -1}, {2, 0, 0}, {0, 0, 2}, l);
        sc.sphere({3, 1, 0}, 0.7f, l);
        Env env = make_env(64, 32, [](Vec3 d) { return Vec3(d.y > 0.8f ? 20 : 0.5f); });
        sc.env = &env;
        double sum = 0; int bad = 0;
        for (int i = 0; i < N; i++) {
            Sampler s(3, i);
            Vec3 d = sample_sphere(s.next2());
            Hit h; bool f = sc.hit({Vec3(0), d}, h);
            sum += light_pdf(sc, Vec3(0), d, f ? &h : nullptr) * 4 * PI;
            LightSample ls;
            if (i < 20000 && sample_light(sc, Vec3(0), s, ls) && ls.dist < INF) {
                Hit g; sc.hit({Vec3(0), ls.wi}, g);
                bad += std::fabs(light_pdf(sc, Vec3(0), ls.wi, &g) / ls.pdf - 1) > 0.01f;
            }
        }
        // the environment is partly hidden behind the two lights, so a bit under 1
        check("pdf over the whole sphere (2/3 + visible part of env)", sum / N, 0.80, 0.14);
        check("sampled pdf = evaluated pdf, mismatches per 20000", bad, 0, 40);
        double es = 0;
        for (int i = 0; i < N; i++) { Sampler s(4, i); Vec3 d = env.sample(s.next2()); es += luminance(env.radiance(d)) / env.pdf(d); }
        double eu = 0;
        for (int i = 0; i < N; i++) { Sampler s(5, i); eu += luminance(env.radiance(sample_sphere(s.next2()))) * 4 * PI; }
        check("environment total, importance = uniform sampling", es / N / (eu / N), 1, 0.01);
    }

    printf("BVH agrees with testing every triangle\n");
    {
        Bvh b, mid;
        Mesh k = torus_knot(2, 3, 0.2f, 120, 12);
        for (auto &f : k.tris) b.tris.push_back({k.pos[f.a], k.pos[f.b], k.pos[f.c], k.nrm[f.a], k.nrm[f.b], k.nrm[f.c], {}, {}, {}, 0});
        mid = b; mid.use_sah = false;
        b.build(); mid.build();
        int wrong = 0, hits = 0, misplaced = 0;
        for (int i = 0; i < 20000; i++) {
            Sampler s(6, i);
            Vec3 o = sample_sphere(s.next2()) * 3, t = sample_sphere(s.next2());
            Ray r = {o, normalize(t - o)};
            Hit h1, h2; b.hit(r, h1); mid.hit(r, h2);
            float t0 = INF, u, v;
            for (auto &tr : b.tris) hit_triangle(tr, r, t0, u, v);
            wrong += h1.t != t0 || h2.t != t0 || b.hit(r, h1, true); hits += t0 < INF;
            misplaced += h1.t < INF && length(h1.p - (r.o + h1.t * r.d)) > 1e-4f;
        }
        check("wrong answers in 20000 rays", wrong, 0, 0);
        check("hits whose position does not match their distance", misplaced, 0, 0);
        check("rays that hit something, thousands", hits / 1000.0, 10, 8);
    }

    printf("Three strategies, one answer\n");
    {
        Scene sc;
        int grey = sc.add(diffuse(Vec3(0.6f))), gold = sc.add(metal(Vec3(1, 0.8f, 0.4f), 0.4f)), pl = sc.add(plastic(Vec3(0.2f, 0.4f, 0.8f), 0.3f));
        int lamp = sc.add(light(Vec3(5)));
        sc.quad({-4, 0, 4}, {8, 0, 0}, {0, 0, -8}, grey);
        sc.sphere({-1, 1, 0}, 1, gold); sc.sphere({1.2f, 1, 0}, 1, pl);
        sc.quad({-1.5f, 4, -1.5f}, {3, 0, 0}, {0, 0, 3}, lamp);
        sc.sphere({3, 2, 2}, 0.6f, lamp);
        Env env = make_env(128, 64, [](Vec3 d) { return Vec3(0.1f + (d.x > 0.9f ? 4 : 0)); });
        sc.env = &env;
        Camera cam; cam.pos = {0, 2, 7}; cam.look_at = {0, 1, 0};
        double m[4]; int i = 0;
        for (Strategy st : {BSDF_ONLY, LIGHT_ONLY, MIS}) {
            TraceOptions o; o.strategy = st; o.max_depth = 12;
            m[i++] = luminance(mean(render_scene(sc, cam, 120, 90, 2000, o)));
        }
        TraceOptions o; o.max_depth = 12;
        m[3] = luminance(mean(render_scene(sc, cam, 120, 90, 512, o, SOBOL)));
        check("light sampling / BSDF sampling", m[1] / m[0], 1, 0.01);
        check("MIS / BSDF sampling", m[2] / m[0], 1, 0.01);
        check("Sobol / random", m[3] / m[2], 1, 0.01);
    }

    printf("A lamp close to a surface does not shadow itself\n");
    {
        Scene sc;
        int grey = sc.add(diffuse(Vec3(0.5f))), lamp = sc.add(light(Vec3(1)));
        sc.quad({-2, 2, -2}, {4, 0, 0}, {0, 0, 4}, grey);
        sc.sphere({0, 1.6f, 0}, 0.35f, lamp);
        double sum[2] = {};
        for (int k = 0; k < 2; k++)
            for (int i = 0; i < N / 4; i++) {
                Sampler s(8, i); TraceOptions o; o.max_depth = 2; o.strategy = k ? LIGHT_ONLY : BSDF_ONLY;
                sum[k] += trace(sc, {{0.02f, 1.97f, 0}, {0, 1, 0}}, s, o).x / (N / 4);
            }
        check("light sampling, against the exact answer", sum[1], 0.5 * 0.35 * 0.35 / 0.16, 0.01);
        check("BSDF sampling, against the exact answer", sum[0], 0.5 * 0.35 * 0.35 / 0.16, 0.01);
    }

    printf("Sobol points are stratified, even after scrambling\n");
    {
        int bad = 0;
        for (int e = 0; e <= 8; e++) {           // 256 points: every 2^e x 2^(8-e) cell holds exactly one
            std::vector<int> cell(256);
            for (int i = 0; i < 256; i++) { Sampler s(77, i, SOBOL); Vec2 u = s.next2(); cell[(int)(u.x * (1 << e)) * (256 >> e) + (int)(u.y * (256 >> e))]++; }
            for (int c : cell) bad += c != 1;
        }
        check("cells without exactly one point", bad, 0, 0);
    }

    printf("OBJ loading\n");
    {
        FILE *f = fopen("out/test.obj", "w");
        fprintf(f, "v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nvt 0 0\nvt 1 1\nf 1/1 2/2 3/2 4/1\nf -4 -3 -2\n");
        fclose(f);
        Mesh m = load_obj("out/test.obj");
        check("triangles", m.tris.size(), 3, 0);
        check("normal z", m.nrm[0].z, 1, 1e-5);
    }
    printf(failures ? "\n%d FAILED\n" : "\nAll tests passed.\n", failures);
    return failures != 0;
}
