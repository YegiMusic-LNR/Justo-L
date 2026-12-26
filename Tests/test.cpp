#include "../Source/DSP/Align.h"
#include <cstdio>
#include <cstdlib>
int main() {
    int fails = 0;
    for (int sr : {44100, 48000, 88200, 96000}) {
        const int n = sr / 2, D = sr / 20, off = sr / 10;
        std::vector<float> s(n + 2 * off), r(n), t(n);
        float lp = 0; std::srand(7);
        for (size_t i = 0; i < s.size(); ++i) {       // ruido con envolvente silabica
            lp += 0.2f * ((std::rand() / (float) RAND_MAX - 0.5f) - lp);
            s[i] = lp * (0.6f + 0.4f * std::sin(i * 25.0f / sr));
        }
        for (float ms : {-37.0f, -3.3f, 0.0f, 0.5f, 12.0f, 45.0f}) {
            const int late = int(ms * sr / 1000);     // >0: la voz llega tarde
            for (int i = 0; i < n; ++i) { r[i] = s[off + i]; t[i] = 0.7f * s[off + i - late]; }
            auto x = jl::findDelay(r.data(), t.data(), n, D, sr / 8000, -60, 0.4f);
            const bool ok = x.valid && x.delay == -late;
            fails += !ok;
            std::printf("%d Hz %6.1f ms -> %6d (%.2f) %s\n", sr, ms, x.delay, x.confidence, ok ? "OK" : "FALLA");
        }
    }
    jl::Delay d; d.prepare(100, 1); float out = 0;
    for (int i = 0; i < 20; ++i) out = d.process((float) i, 5);
    fails += out != 14.0f;
    std::printf("fallas: %d\n", fails);
    return fails != 0;
}
