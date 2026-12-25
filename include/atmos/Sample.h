// EPINOX ATMOS - fontes de audio do SAMPLE e do GRANULAR.
// 8 fontes proprias, sintetizadas pelo proprio plugin (nenhuma gravacao de terceiros) + amostra do usuario (WAV/AIFF).
// Todas as fontes proprias estao em C4 (261,63 Hz), entao ROOT = 60 por padrao.
#pragma once

#include <memory>
#include <string>
#include <vector>

#include "Dsp.h"

namespace atmos {

inline constexpr const char* kSampleSources = "User Sample|Glass Bell|Soft Choir|Wind Breath|Metal Scrape|Plucked String|Singing Bowl|Vinyl Air|Deep Pad";
inline constexpr int kNumBuiltinSamples = 8;

struct SampleData {
    std::vector<float> l, r;
    float sampleRate = 48000.0f;
    std::string name;
    int length() const { return int(l.size()); }
};

inline SampleData makeBuiltinSample(int idx) {
    SampleData s;
    const float sr = 48000.0f;
    const int n = int(4.0f * sr);
    s.sampleRate = sr;
    s.l.assign(size_t(n), 0.0f);
    s.r.assign(size_t(n), 0.0f);
    Rng rng(uint32_t(idx) * 7919u + 13u);
    const float f0 = 261.6256f;
    auto add = [&](int i, float l, float r) { s.l[size_t(i)] += l; s.r[size_t(i)] += r; };
    switch (idx) {
        case 0: {   // Glass Bell: parciais inarmonicos com decaimento exponencial
            const float ratio[6] = {1.0f, 2.756f, 5.404f, 8.933f, 13.34f, 18.64f};
            const float amp[6] = {1.0f, 0.55f, 0.35f, 0.2f, 0.12f, 0.06f};
            for (int p = 0; p < 6; ++p) {
                const float tau = 2.6f / (1.0f + float(p) * 0.8f);
                for (int i = 0; i < n; ++i) {
                    const float t = float(i) / sr;
                    const float e = std::exp(-t / tau) * std::min(1.0f, t * 400.0f);
                    const float v = amp[p] * e * std::sin(kTwoPiF * f0 * ratio[p] * t + float(p));
                    add(i, v * (1.0f - 0.1f * float(p)), v * (0.9f + 0.1f * float(p)));
                }
            }
            break;
        }
        case 1: {   // Soft Choir: pulso glotal com vibrato filtrado por formantes "ah"
            Svf fa[2], fb[2], fc[2];
            for (int c = 0; c < 2; ++c) { fa[c].set(730, 8, sr); fb[c].set(1090, 9, sr); fc[c].set(2440, 10, sr); }
            double ph[3] = {0, 0.33, 0.71};
            for (int i = 0; i < n; ++i) {
                const float t = float(i) / sr;
                float sum = 0;
                for (int v = 0; v < 3; ++v) {   // 3 vozes levemente desafinadas
                    const float hz = f0 * (1.0f + 0.004f * float(v - 1)) * (1.0f + 0.006f * std::sin(kTwoPiF * (5.1f + 0.3f * float(v)) * t));
                    ph[v] += hz / sr;
                    ph[v] -= std::floor(ph[v]);
                    sum += float(ph[v] < 0.5 ? std::sin(kPi * ph[v] * 2.0) : 0.0) - 0.32f;
                }
                const float env = std::min(1.0f, t * 2.5f) * (t > 3.4f ? std::max(0.0f, 1.0f - (t - 3.4f) / 0.6f) : 1.0f);
                const float br = rng.bi() * 0.04f;
                for (int c = 0; c < 2; ++c) {
                    const float x = sum + br;
                    const float y = fa[c].bpNorm(x) + 0.6f * fb[c].bpNorm(x) + 0.25f * fc[c].bpNorm(x);
                    (c == 0 ? s.l : s.r)[size_t(i)] = y * env * 0.5f;
                }
            }
            break;
        }
        case 2: {   // Wind Breath: ruido rosa em banda que respira
            Svf bp[2];
            float b0 = 0, b1 = 0, b2 = 0;
            for (int i = 0; i < n; ++i) {
                const float t = float(i) / sr;
                const float w = rng.bi();
                b0 = 0.99765f * b0 + w * 0.099046f; b1 = 0.963f * b1 + w * 0.2965164f; b2 = 0.57f * b2 + w * 1.0526913f;
                const float pk = (b0 + b1 + b2 + w * 0.1848f) * 0.12f;
                const float breath = 0.5f - 0.5f * std::cos(kTwoPiF * t / 4.0f);
                const float c = 500.0f + 2200.0f * breath;
                for (int ch = 0; ch < 2; ++ch) {
                    bp[ch].set(c * (ch ? 1.07f : 1.0f), 1.5f, sr);
                    (ch == 0 ? s.l : s.r)[size_t(i)] = bp[ch].bpNorm(pk) * (0.25f + breath) * 1.6f;
                }
            }
            break;
        }
        case 3: {   // Metal Scrape: rajadas de ruido em ressonadores inarmonicos
            const float ratio[4] = {1.0f, 1.47f, 2.09f, 2.83f};
            Svf res[2][4];
            for (int c = 0; c < 2; ++c) for (int k = 0; k < 4; ++k) res[c][k].set(f0 * 2.0f * ratio[k] * (c ? 1.004f : 1.0f), 60.0f, sr);
            float env = 0;
            for (int i = 0; i < n; ++i) {
                if (rng.uni() < 0.0012f) env = 0.5f + 0.5f * rng.uni();
                env *= 0.9992f;
                const float x = rng.bi() * env;
                for (int c = 0; c < 2; ++c) {
                    float y = 0;
                    for (int k = 0; k < 4; ++k) y += res[c][k].bpNorm(x) * (1.0f - 0.18f * float(k));
                    (c == 0 ? s.l : s.r)[size_t(i)] = y * 1.2f;
                }
            }
            break;
        }
        case 4: {   // Plucked String: Karplus-Strong
            const int P = int(sr / f0);
            std::vector<float> lineL(static_cast<size_t>(P)), lineR(static_cast<size_t>(P));
            for (int i = 0; i < P; ++i) { lineL[size_t(i)] = rng.bi(); lineR[size_t(i)] = rng.bi(); }
            float prevL = 0, prevR = 0;
            for (int i = 0; i < n; ++i) {
                const int k = i % P;
                const float yl = lineL[size_t(k)], yr = lineR[size_t(k)];
                lineL[size_t(k)] = 0.4985f * (yl + prevL);
                lineR[size_t(k)] = 0.4985f * (yr + prevR);
                prevL = yl; prevR = yr;
                s.l[size_t(i)] = yl * 0.6f;
                s.r[size_t(i)] = yr * 0.6f;
            }
            break;
        }
        case 5: {   // Singing Bowl: pares de parciais com batimento, decaimento longo
            const float ratio[4] = {1.0f, 2.71f, 5.15f, 8.43f};
            for (int p = 0; p < 4; ++p)
                for (int i = 0; i < n; ++i) {
                    const float t = float(i) / sr;
                    const float e = std::exp(-t / (4.0f / (1.0f + float(p)))) * std::min(1.0f, t * 30.0f);
                    const float hz = f0 * 0.5f * ratio[p];
                    const float v = e * (0.7f / (1.0f + float(p))) * (std::sin(kTwoPiF * hz * t) + std::sin(kTwoPiF * hz * 1.003f * t));
                    add(i, v * 0.5f, v * 0.5f * std::cos(kTwoPiF * 0.7f * t));
                }
            break;
        }
        case 6: {   // Vinyl Air: chiado + estalos
            OnePole lp[2];
            lp[0].setCutoff(5000, sr); lp[1].setCutoff(5200, sr);
            float click[2] = {0, 0};
            for (int i = 0; i < n; ++i)
                for (int c = 0; c < 2; ++c) {
                    if (rng.uni() < 0.0004f) click[c] = rng.bi();
                    const float y = lp[c].lp(rng.bi()) * 0.25f + click[c];
                    click[c] *= 0.6f;
                    (c == 0 ? s.l : s.r)[size_t(i)] = y * 0.8f;
                }
            break;
        }
        default: {   // Deep Pad: acorde (C, G, Eb) de serras suaves desafinadas, filtrado e sustentado
            const float notes[4] = {1.0f, 1.4983f, 1.1892f, 2.0f};
            double ph[8] = {0};
            OnePole lp[2];
            lp[0].setCutoff(1400, sr); lp[1].setCutoff(1500, sr);
            for (int i = 0; i < n; ++i) {
                const float t = float(i) / sr;
                float sum[2] = {0, 0};
                for (int v = 0; v < 8; ++v) {
                    const float hz = f0 * 0.5f * notes[v % 4] * (1.0f + (v < 4 ? -0.004f : 0.005f));
                    ph[v] += hz / sr;
                    ph[v] -= std::floor(ph[v]);
                    sum[v % 2] += float(2.0 * ph[v] - 1.0) * 0.2f;
                }
                const float env = std::min(1.0f, t * 1.5f) * (t > 3.5f ? std::max(0.0f, 1.0f - (t - 3.5f) / 0.5f) : 1.0f);
                s.l[size_t(i)] = lp[0].lp(sum[0]) * env;
                s.r[size_t(i)] = lp[1].lp(sum[1]) * env;
            }
            break;
        }
    }
    // normaliza o pico em 0.8
    float pk = 1.0e-6f;
    for (int i = 0; i < n; ++i) pk = std::max(pk, std::max(std::fabs(s.l[size_t(i)]), std::fabs(s.r[size_t(i)])));
    for (int i = 0; i < n; ++i) { s.l[size_t(i)] *= 0.8f / pk; s.r[size_t(i)] *= 0.8f / pk; }
    static const char* names[kNumBuiltinSamples] = {"Glass Bell", "Soft Choir", "Wind Breath", "Metal Scrape", "Plucked String", "Singing Bowl", "Vinyl Air", "Deep Pad"};
    s.name = names[idx];
    return s;
}

inline const std::vector<SampleData>& builtinSamples() {
    static const std::vector<SampleData> v = [] {
        std::vector<SampleData> o;
        for (int i = 0; i < kNumBuiltinSamples; ++i) o.push_back(makeBuiltinSample(i));
        return o;
    }();
    return v;
}

// leitura com interpolacao cubica (Hermite), sem sair do buffer
inline float readSample(const std::vector<float>& d, double pos) {
    const int n = int(d.size());
    if (n < 4) return 0.0f;
    if (pos < 1.0) pos = 1.0;
    if (pos > double(n - 3)) pos = double(n - 3);
    const int i = int(pos);
    const float f = float(pos - double(i));
    const float xm1 = d[size_t(i - 1)], x0 = d[size_t(i)], x1 = d[size_t(i + 1)], x2 = d[size_t(i + 2)];
    const float c1 = 0.5f * (x1 - xm1), c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2, c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
    return ((c3 * f + c2) * f + c1) * f + x0;
}

}  // namespace atmos
