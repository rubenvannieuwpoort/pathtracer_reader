// image.h: a float image, tone mapping, and a tiny dependency-free PNG writer.
//
// tm_agx() is adapted from "Minimal AgX Implementation",
// Copyright (c) 2024 Missing Deadlines (Benjamin Wrensch), MIT License:
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions: the above copyright
// notice and this permission notice shall be included in all copies or
// substantial portions of the Software. THE SOFTWARE IS PROVIDED "AS IS",
// WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO
// THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
// NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE
// FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
// TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR
// THE USE OR OTHER DEALINGS IN THE SOFTWARE.
#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include "vec.h"

struct Image {
    int w = 0, h = 0;
    std::vector<Vec3> px;
    Image() {}
    Image(int w, int h) : w(w), h(h), px((size_t)w * h) {}
    Vec3 &at(int x, int y)             { return px[(size_t)y * w + x]; }
    const Vec3 &at(int x, int y) const { return px[(size_t)y * w + x]; }
};

//: begin srgb
// Linear light to the non-linear encoding that image files and screens expect.
inline float srgb_encode(float x) {
    x = clampf(x, 0, 1);
    return x <= 0.0031308f ? 12.92f * x : 1.055f * std::pow(x, 1 / 2.4f) - 0.055f;
}
//: end srgb
inline float srgb_decode(float x) { return x <= 0.04045f ? x / 12.92f : std::pow((x + 0.055f) / 1.055f, 2.4f); }

//: begin tonemappers
enum ToneMap { CLAMP, REINHARD, ACES, NEUTRAL, AGX };

inline Vec3 tm_reinhard(Vec3 c) {                // on luminance, so hue is kept
    float l = luminance(c);
    return c / (1 + l);
}

inline Vec3 tm_aces(Vec3 c) {                    // Narkowicz's fit to the ACES curve
    c *= 0.6f;
    return c * (2.51f * c + Vec3(0.03f)) / (c * (2.43f * c + Vec3(0.59f)) + Vec3(0.14f));
}

inline Vec3 tm_neutral(Vec3 c) {                 // Khronos PBR Neutral, from its specification
    const float f90 = 0.04f, ks = 0.8f - f90, kd = 0.15f;
    float x = std::min(c.x, std::min(c.y, c.z));
    float f = x <= 2 * f90 ? x - x * x / (4 * f90) : f90;
    c = c - Vec3(f);
    float p = max_component(c);
    if (p <= ks) return c;
    float pn = 1 - sqr(1 - ks) / (p + 1 - 2 * ks);
    float g = 1 / (kd * (p - pn) + 1);
    return lerp(Vec3(pn), c * (pn / p), g);
}

inline Vec3 tm_agx(Vec3 c) {                     // Wrensch's minimal fit to Sobotka's AgX
    Vec3 v(0.842479062253094f * c.x + 0.0784335999999992f * c.y + 0.0792237451477643f * c.z,
           0.0423282422610123f * c.x + 0.878468636469772f * c.y + 0.0791661274605434f * c.z,
           0.0423756549057051f * c.x + 0.0784336f * c.y + 0.879142973793104f * c.z);
    for (int i = 0; i < 3; i++) {                // a log encoding, then an S-shaped curve
        float x = (clampf(std::log2(std::max(v[i], 1e-10f)), -12.47393f, 4.026069f) + 12.47393f) / 16.5f;
        float x2 = x * x, x4 = x2 * x2;
        v[i] = 15.5f * x4 * x2 - 40.14f * x4 * x + 31.96f * x4 - 6.868f * x2 * x + 0.4298f * x2 + 0.1191f * x - 0.00232f;
    }
    Vec3 o(1.19687900512017f * v.x - 0.0980208811401368f * v.y - 0.0990297440797205f * v.z,
           -0.0528968517574562f * v.x + 1.15190312990417f * v.y - 0.0989611768448433f * v.z,
           -0.0529716355144438f * v.x - 0.0980434501171241f * v.y + 1.15107367264116f * v.z);
    for (int i = 0; i < 3; i++) o[i] = std::pow(clampf(o[i], 0, 1), 2.2f);   // back to linear
    return o;
}

inline Vec3 tone_map(Vec3 c, ToneMap t) {
    switch (t) {
        case REINHARD: return tm_reinhard(c);
        case ACES:     return tm_aces(c);
        case NEUTRAL:  return tm_neutral(c);
        case AGX:      return tm_agx(c);
        default:       return c;
    }
}
//: end tonemappers

// --- PNG -------------------------------------------------------------------
// PNG wraps zlib data, and zlib permits "stored" blocks with no compression.
// That makes a valid writer very short, at the price of larger files.
inline void png_chunk(FILE *f, const char *type, const std::vector<uint8_t> &data) {
    static uint32_t table[256];
    if (!table[1])
        for (uint32_t i = 0; i < 256; i++) {
            uint32_t c = i;
            for (int k = 0; k < 8; k++) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1;
            table[i] = c;
        }
    auto be32 = [&](uint32_t v) { uint8_t b[4] = {uint8_t(v >> 24), uint8_t(v >> 16), uint8_t(v >> 8), uint8_t(v)}; fwrite(b, 1, 4, f); };
    uint32_t crc = ~0u;
    for (int i = 0; i < 4; i++) crc = table[(crc ^ (uint8_t)type[i]) & 255] ^ (crc >> 8);
    for (uint8_t b : data)      crc = table[(crc ^ b) & 255] ^ (crc >> 8);
    be32((uint32_t)data.size());
    fwrite(type, 1, 4, f);
    fwrite(data.data(), 1, data.size(), f);
    be32(~crc);
}

inline void write_png_bytes(const std::string &path, int w, int h, const std::vector<uint8_t> &rgb) {
    FILE *f = fopen(path.c_str(), "wb");
    if (!f) { fprintf(stderr, "cannot write %s (does the folder exist?)\n", path.c_str()); exit(1); }
    fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
    std::vector<uint8_t> head = {uint8_t(w >> 24), uint8_t(w >> 16), uint8_t(w >> 8), uint8_t(w),
                                 uint8_t(h >> 24), uint8_t(h >> 16), uint8_t(h >> 8), uint8_t(h), 8, 2, 0, 0, 0};
    png_chunk(f, "IHDR", head);
    std::vector<uint8_t> raw;                    // each row starts with a filter byte, 0 = none
    for (int y = 0; y < h; y++) {
        raw.push_back(0);
        raw.insert(raw.end(), rgb.begin() + (size_t)y * w * 3, rgb.begin() + (size_t)(y + 1) * w * 3);
    }
    std::vector<uint8_t> z = {0x78, 0x01};
    uint32_t a = 1, b = 0;                       // the Adler-32 checksum
    for (size_t i = 0; i < raw.size();) {
        size_t n = std::min<size_t>(65535, raw.size() - i);
        z.push_back(i + n == raw.size());
        z.push_back(n & 255); z.push_back(n >> 8); z.push_back(~n & 255); z.push_back((~n >> 8) & 255);
        for (size_t k = 0; k < n; k++) { a = (a + raw[i + k]) % 65521; b = (b + a) % 65521; }
        z.insert(z.end(), raw.begin() + i, raw.begin() + i + n);
        i += n;
    }
    for (uint32_t v : {b >> 8, b & 255, a >> 8, a & 255}) z.push_back((uint8_t)v);
    png_chunk(f, "IDAT", z);
    png_chunk(f, "IEND", {});
    fclose(f);
    printf("wrote %s\n", path.c_str());
}

// Exposure, then tone curve, then sRGB encoding, then 8 bits per channel.
inline void save(const Image &img, const std::string &path, float exposure = 1, ToneMap tm = CLAMP) {
    std::vector<uint8_t> rgb;
    rgb.reserve(img.px.size() * 3);
    for (Vec3 c : img.px) {
        c = tone_map(c * exposure, tm);
        for (int i = 0; i < 3; i++) rgb.push_back((uint8_t)(255 * srgb_encode(c[i]) + 0.5f));
    }
    write_png_bytes(path, img.w, img.h, rgb);
}

// Paste images next to each other with a thin white gap.
inline Image side_by_side(const std::vector<Image> &imgs, int gap = 4) {
    int w = -gap, h = 0;
    for (auto &i : imgs) { w += i.w + gap; h = std::max(h, i.h); }
    Image out(w, h);
    for (auto &p : out.px) p = Vec3(1e6f);
    int x0 = 0;
    for (auto &i : imgs) {
        for (int y = 0; y < i.h; y++) for (int x = 0; x < i.w; x++) out.at(x0 + x, y) = i.at(x, y);
        x0 += i.w + gap;
    }
    return out;
}

inline Image crop(const Image &s, int x0, int y0, int w, int h, int zoom = 1) {
    Image out(w * zoom, h * zoom);
    for (int y = 0; y < out.h; y++) for (int x = 0; x < out.w; x++) out.at(x, y) = s.at(x0 + x / zoom, y0 + y / zoom);
    return out;
}

// Relative mean squared error against a reference: the usual noise measure.
inline double rel_mse(const Image &a, const Image &ref) {
    double e = 0;
    for (size_t i = 0; i < a.px.size(); i++)
        for (int c = 0; c < 3; c++) e += sqr(a.px[i][c] - ref.px[i][c]) / (sqr(ref.px[i][c]) + 1e-2);
    return e / (3.0 * a.px.size());
}
inline Vec3 mean(const Image &a) {
    double s[3] = {};
    for (auto &p : a.px) for (int c = 0; c < 3; c++) s[c] += p[c];
    double n = (double)a.px.size();
    return {float(s[0] / n), float(s[1] / n), float(s[2] / n)};
}

// --- Radiance .hdr ---------------------------------------------------------
// Reads the files sites such as Poly Haven offer for environment lighting.
inline bool load_hdr(const std::string &path, Image &img) {
    FILE *f = fopen(path.c_str(), "rb");
    if (!f) return false;
    char line[256];
    int w = 0, h = 0;
    bool ok = fgets(line, sizeof line, f) && line[0] == '#';
    while (ok && fgets(line, sizeof line, f) && line[0] != '\n') {}
    ok = ok && fgets(line, sizeof line, f) && sscanf(line, "-Y %d +X %d", &h, &w) == 2 && w >= 8 && w < 32768 && h > 0 && h < 32768;
    if (!ok) { fclose(f); return false; }
    img = Image(w, h);
    std::vector<uint8_t> row((size_t)w * 4);
    for (int y = 0; y < h && ok; y++) {
        uint8_t head[4];
        if (fread(head, 1, 4, f) != 4) { ok = false; break; }
        if (head[0] == 2 && head[1] == 2 && head[2] < 128) {       // run-length encoded, plane by plane
            for (int c = 0; c < 4 && ok; c++)
                for (int x = 0; x < w;) {
                    int n = fgetc(f);
                    if (n == EOF || n == 0) { ok = false; break; }
                    bool run = n > 128;
                    if (run) n -= 128;
                    if (x + n > w) { ok = false; break; }
                    int v = run ? fgetc(f) : 0;
                    for (int k = 0; k < n; k++, x++) row[(size_t)x * 4 + c] = (uint8_t)(run ? v : fgetc(f));
                }
        } else {                                                    // flat pixels
            std::copy(head, head + 4, row.begin());
            ok = fread(&row[4], 1, (size_t)(w - 1) * 4, f) == (size_t)(w - 1) * 4;
        }
        for (int x = 0; x < w; x++) {
            const uint8_t *p = &row[(size_t)x * 4];
            img.at(x, y) = p[3] ? Vec3(p[0], p[1], p[2]) * std::ldexp(1.0f, p[3] - 136) : Vec3(0);
        }
    }
    fclose(f);
    return ok;
}
