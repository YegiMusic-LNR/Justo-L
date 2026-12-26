// DSP puro, sin JUCE: correlacion cruzada y linea de retardo.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

namespace jl {
struct Result { int delay = 0; float confidence = 0; bool valid = false; };

// Correlacion normalizada entre ref[n] y tgt[n-d]
inline float score(const float* r, const float* t, int n, int D, int d) {
    double c = 0, er = 0, et = 0;
    for (int i = D; i < n - D; ++i) {
        const float a = r[i], b = t[i - d];
        c += a * b; er += a * a; et += b * b;
    }
    return (er > 0 && et > 0) ? float(c / std::sqrt(er * et)) : 0.0f;
}

// delay = muestras que hay que RETRASAR la voz desfasada (negativo = adelantar)
inline Result findDelay(const float* r, const float* t, int n, int D, int step,
                        float gateDb, float minConfidence) {
    Result res;
    if (n <= 4 * D || D < 1) return res;
    double er = 0, et = 0;
    for (int i = 0; i < n; ++i) { er += r[i] * r[i]; et += t[i] * t[i]; }
    const double gate = std::pow(10.0, gateDb / 10.0) * n;
    if (er < gate || et < gate) return res;          // silencio

    // 1) busqueda gruesa sobre senales diezmadas
    std::vector<float> a(n / step), b(n / step);
    for (int i = 0; i < n / step; ++i) {
        float x = 0, y = 0;
        for (int k = 0; k < step; ++k) { x += r[i * step + k]; y += t[i * step + k]; }
        a[i] = x / step; b[i] = y / step;
    }
    const int Ds = D / step;
    int coarse = 0; float best = -2;
    for (int d = -Ds; d <= Ds; ++d) {
        const float s = score(a.data(), b.data(), (int) a.size(), Ds, d);
        if (s > best) { best = s; coarse = d * step; }
    }
    // 2) ajuste a resolucion de muestra
    best = -2;
    for (int d = std::max(-D, coarse - step); d <= std::min(D, coarse + step); ++d) {
        const float s = score(r, t, n, D, d);
        if (s > best) { best = s; res.delay = d; }
    }
    res.confidence = best;
    res.valid = best >= minConfidence;
    return res;
}

// Retardo entero (no altera timbre ni tono). Los cambios se funden sin "clicks".
struct Delay {
    std::vector<float> buf; int w = 0, cur = 0, next = 0, fade = 0, len = 1;
    void prepare(int maxDelay, int fadeLen) {
        int s = 1; while (s <= maxDelay + 1) s <<= 1;
        buf.assign(s, 0.0f); w = cur = next = fade = 0; len = std::max(1, fadeLen);
    }
    float process(float x, int target) {
        const int m = (int) buf.size() - 1;
        buf[w] = x;
        if (fade == 0 && target != cur) { next = target; fade = len; }
        float y = buf[(w - cur) & m];
        if (fade > 0) {
            const float g = 1.0f - float(fade) / len;
            y += g * (buf[(w - next) & m] - y);
            if (--fade == 0) cur = next;
        }
        w = (w + 1) & m;
        return y;
    }
};
}
