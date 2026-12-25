// EPINOX ATMOS - osciladores do motor SYNTH (com reducao de aliasing).
//  - Saw / Square / Pulse / Super Saw: PolyBLEP.
//  - Triangle: integracao da quadrada PolyBLEP (mesma amplitude em qualquer frequencia).
//  - Harmonic Wave / Spectral Wave: tabelas aditivas com "mipmaps" por quantidade de harmonicos
//    (nunca passa de Nyquist) e 8 quadros que o HARMONIC AMOUNT percorre.
//  - Noise Wave: ruido com ressonancia na altura da nota.
#pragma once

#include <array>
#include <vector>

#include "Dsp.h"

namespace atmos {

enum Wave : int { wSine = 0, wTriangle, wSaw, wSquare, wPulse, wSuperSaw, wHarmonic, wSpectral, wNoiseWave };

inline float polyBlep(float t, float dt) {
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

// ------------------------------------------------------------------ tabelas aditivas
struct WaveTables {
    static constexpr int kSize = 2048;
    static constexpr int kFrames = 8;
    static constexpr int kMips = 10;   // harmonicos: 512, 256, ..., 1
    // [wave(0 = harmonic, 1 = spectral)][frame][mip][kSize + 1]
    std::vector<float> data;

    WaveTables() { build(); }
    static int harmonicsOfMip(int m) { return 512 >> m; }
    float* table(int w, int f, int m) { return data.data() + ((size_t(w) * kFrames + size_t(f)) * kMips + size_t(m)) * (kSize + 1); }
    const float* table(int w, int f, int m) const {
        return data.data() + ((size_t(w) * kFrames + size_t(f)) * kMips + size_t(m)) * (kSize + 1);
    }

    static float partialAmp(int w, int frame, int k) {
        const float fr = float(frame) / float(kFrames - 1);
        if (w == 0) {
            // Harmonic Wave: de quase seno (frame 0) a rica (frame 7); pares um pouco mais fracos (calor)
            const float p = 2.6f - 1.75f * fr;
            float a = 1.0f / std::pow(float(k), p);
            if (k % 2 == 0) a *= 0.55f + 0.35f * fr;
            return a;
        }
        // Spectral Wave: pico de ressonancia (formante) que anda pelos harmonicos + fundamental
        const float centre = 1.0f + std::pow(fr, 1.5f) * 28.0f;
        const float lk = std::log2(float(k)), lc = std::log2(centre);
        const float peak = std::exp(-(lk - lc) * (lk - lc) / (2.0f * 0.35f * 0.35f));
        return 0.35f / float(k) + peak * (0.9f / std::sqrt(float(k)));
    }

    void build() {
        data.assign(size_t(2) * kFrames * kMips * (kSize + 1), 0.0f);
        std::vector<float> s(kSize), sinTab(kSize);
        for (int i = 0; i < kSize; ++i) sinTab[size_t(i)] = float(std::sin(2.0 * kPi * double(i) / double(kSize)));
        for (int w = 0; w < 2; ++w)
            for (int f = 0; f < kFrames; ++f) {
                // normaliza pelo quadro completo (512 harmonicos): todos os mips ficam com o mesmo ganho de base
                float normPeak = 0.0f;
                for (int m = 0; m < kMips; ++m) {
                    const int H = harmonicsOfMip(m);
                    std::fill(s.begin(), s.end(), 0.0f);
                    for (int k = 1; k <= H; ++k) {
                        const float a = partialAmp(w, f, k);
                        if (a < 1.0e-5f) continue;
                        // fase alternada evita picos muito altos (forma mais "redonda")
                        const int off = (k % 4 == 0) ? kSize / 4 : 0;
                        for (int i = 0; i < kSize; ++i)
                            s[size_t(i)] += a * sinTab[size_t((k * i + off) & (kSize - 1))];
                    }
                    if (m == 0) {
                        for (float v : s) normPeak = std::max(normPeak, std::fabs(v));
                        if (normPeak < 1.0e-6f) normPeak = 1.0f;
                    }
                    float* t = table(w, f, m);
                    for (int i = 0; i < kSize; ++i) t[i] = s[size_t(i)] / normPeak * 0.9f;
                    t[kSize] = t[0];
                }
            }
    }

    // le com interpolacao linear entre amostras, quadros e mips adequados a frequencia
    float read(int w, float morph, float phase, float hz, float sr) const {
        const float maxH = 0.45f * sr / std::max(hz, 1.0f);
        int m = 0;
        while (m < kMips - 1 && float(harmonicsOfMip(m)) > maxH) ++m;
        const float fpos = clampv(morph, 0.0f, 1.0f) * float(kFrames - 1);
        const int f0 = std::min(int(fpos), kFrames - 2);
        const float ff = fpos - float(f0);
        const float pos = phase * float(kSize);
        const int i = std::min(int(pos), kSize - 1);
        const float fi = pos - float(i);
        const float* a = table(w, f0, m);
        const float* b = table(w, f0 + 1, m);
        const float va = a[i] + fi * (a[i + 1] - a[i]);
        const float vb = b[i] + fi * (b[i + 1] - b[i]);
        return va + ff * (vb - va);
    }
};

inline const WaveTables& waveTables() {
    static const WaveTables t;   // construida uma vez, fora da thread de audio (o plugin chama no prepare)
    return t;
}

// ------------------------------------------------------------------ um oscilador (uma voz de unison)
struct Osc {
    float phase = 0.0f;
    float triState = 0.0f;
    std::array<float, 7> ssPhase{};   // Super Saw interno
    Svf noiseRes;
    Rng rng{7};

    void reset(float ph, uint32_t seed) {
        phase = ph - std::floor(ph);
        triState = 0.0f;
        rng.setSeed(seed);
        for (size_t i = 0; i < ssPhase.size(); ++i) ssPhase[i] = rng.uni();
        noiseRes.reset();
    }

    // harmonic = HARMONIC AMOUNT (significado por forma de onda; ver README)
    float tick(int wave, float hz, float sr, float harmonic) {
        const float dt = clampv(hz / sr, 1.0e-7f, 0.45f);
        float y = 0.0f;
        switch (wave) {
            case wSine: y = std::sin(kTwoPiF * phase); break;
            case wTriangle: {
                float sq = phase < 0.5f ? 1.0f : -1.0f;
                sq += polyBlep(phase, dt);
                float t2 = phase + 0.5f; t2 -= std::floor(t2);
                sq -= polyBlep(t2, dt);
                triState = (1.0f - 0.0015f) * triState + 4.0f * dt * sq;
                y = triState;
                break;
            }
            case wSaw: {
                const float raw = 2.0f * phase - 1.0f - polyBlep(phase, dt);
                // HARMONIC: mistura seno -> serra (brilho)
                y = std::sin(kTwoPiF * phase) * (1.0f - harmonic) + raw * harmonic;
                break;
            }
            case wSquare: {
                float sq = phase < 0.5f ? 1.0f : -1.0f;
                sq += polyBlep(phase, dt);
                float t2 = phase + 0.5f; t2 -= std::floor(t2);
                sq -= polyBlep(t2, dt);
                y = (std::sin(kTwoPiF * phase) * (1.0f - harmonic) + sq * harmonic) * 0.8f;
                break;
            }
            case wPulse: {
                const float pw = 0.5f - 0.44f * harmonic;   // HARMONIC: largura do pulso 50% -> 6%
                float sq = phase < pw ? 1.0f : -1.0f;
                sq += polyBlep(phase, dt);
                float t2 = phase + (1.0f - pw); t2 -= std::floor(t2);
                sq -= polyBlep(t2, dt);
                y = (sq + (2.0f * pw - 1.0f)) * 0.75f;   // tira o DC do pulso estreito
                break;
            }
            case wSuperSaw: {
                static constexpr float kDet[7] = {-1.0f, -0.62f, -0.31f, 0.0f, 0.29f, 0.6f, 0.97f};
                const float spread = 0.004f + 0.05f * harmonic;   // HARMONIC: abertura do super saw
                float s = 0.0f;
                for (size_t v = 0; v < 7; ++v) {
                    const float r = 1.0f + kDet[v] * spread;
                    const float d = clampv(dt * r, 1.0e-7f, 0.45f);
                    float& p = ssPhase[v];
                    s += 2.0f * p - 1.0f - polyBlep(p, d);
                    p += d;
                    if (p >= 1.0f) p -= 1.0f;
                }
                y = s * 0.36f;
                break;
            }
            case wHarmonic: y = waveTables().read(0, harmonic, phase, hz, sr); break;
            case wSpectral: y = waveTables().read(1, harmonic, phase, hz, sr); break;
            case wNoiseWave: {
                // HARMONIC: de ruido largo (0) a quase tom (1)
                const float q = 0.7f + 40.0f * harmonic * harmonic;
                noiseRes.set(hz, q, sr);
                y = noiseRes.bpNorm(rng.bi()) * 1.1f * std::sqrt(q);   // mesmo nivel com qualquer largura de banda
                break;
            }
            default: break;
        }
        phase += dt;
        if (phase >= 1.0f) phase -= 1.0f;
        return y;
    }
};

}  // namespace atmos
