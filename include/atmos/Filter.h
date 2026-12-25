// EPINOX ATMOS - FILTER ENGINE (filtro de cada camada e filtro global).
// Tipos: LP 12/24, HP 12/24, Band Pass, Notch (SVF TPT), Ladder (4 polos com saturacao), Formant (3 formantes,
// o CUTOFF percorre as vogais A-E-I-O-U) e Resonator (pente afinado). Os coeficientes mudam na taxa de controle.
#pragma once

#include <array>

#include "Dsp.h"

namespace atmos {

enum FilterType : int { fOff = 0, fLp12, fLp24, fHp12, fHp24, fBp, fNotch, fLadder, fFormant, fResonator };

struct LadderCh {
    std::array<float, 4> s{};
    float y3 = 0.0f;
    void reset() { s.fill(0.0f); y3 = 0.0f; }
};

struct LayerFilter {
    static constexpr int kResSize = 4096;
    int type = fOff;
    float sr = 48000.0f;
    std::array<Svf, 2> a, b;               // estagio 1 e 2 (24 dB) por canal
    std::array<std::array<Svf, 3>, 2> fm;  // formantes
    std::array<LadderCh, 2> lad;
    float ladG = 0.0f, ladK = 0.0f;
    std::array<std::array<float, kResSize>, 2> res{};
    std::array<float, 2> resDamp{};
    int resW = 0;
    float resDelay = 100.0f, resFb = 0.8f;
    float drive = 0.0f;

    void reset() {
        for (int c = 0; c < 2; ++c) {
            a[size_t(c)].reset(); b[size_t(c)].reset(); lad[size_t(c)].reset();
            for (auto& f : fm[size_t(c)]) f.reset();
            res[size_t(c)].fill(0.0f);
            resDamp[size_t(c)] = 0.0f;
        }
        resW = 0;
    }

    // cutoff em Hz, reso 0..1; noteHz usado pelo Resonator
    void set(int t, float cutoff, float reso, float drv, float rate) {
        sr = rate;
        if (t != type) { type = t; reset(); }
        drive = drv;
        cutoff = clampv(cutoff, 20.0f, 0.45f * sr);
        switch (type) {
            case fLp12: case fHp12: case fBp: case fNotch:
                for (auto& f : a) f.set(cutoff, type == fBp || type == fNotch ? 0.6f + 8.0f * reso : 0.5f + 0.207f + 11.0f * reso * reso, sr);
                break;
            case fLp24: case fHp24:
                for (auto& f : a) f.set(cutoff, 0.54f, sr);
                for (auto& f : b) f.set(cutoff, 1.31f * (1.0f + 8.0f * reso * reso), sr);
                break;
            case fLadder: {
                const float w = std::tan(kPiF * std::min(cutoff, 0.42f * sr) / sr);
                ladG = w / (1.0f + w);
                ladK = 3.9f * reso;
                break;
            }
            case fFormant: {
                // vogais (F1, F2, F3) em Hz; o cutoff (log) escolhe a posicao A..U
                static constexpr float V[5][3] = {{800, 1150, 2900}, {400, 1600, 2700}, {350, 1950, 2700}, {450, 800, 2830}, {325, 700, 2530}};
                const float pos = clampv(std::log2(cutoff / 20.0f) / std::log2(1000.0f), 0.0f, 1.0f) * 4.0f;
                const int i0 = std::min(int(pos), 3);
                const float f = pos - float(i0);
                for (int c = 0; c < 2; ++c)
                    for (int k = 0; k < 3; ++k) {
                        const float hz = V[i0][k] + f * (V[i0 + 1][k] - V[i0][k]);
                        fm[size_t(c)][size_t(k)].set(hz * (c == 0 ? 1.0f : 1.01f), 4.0f + 14.0f * reso, sr);
                    }
                break;
            }
            case fResonator:
                resDelay = clampv(sr / cutoff, 2.0f, float(kResSize - 4));
                resFb = 0.80f + 0.195f * reso;
                break;
            default: break;
        }
    }

    float ladder(LadderCh& c, float x) {
        // 4 polos TPT com realimentacao (amostra anterior) e saturacao: grave e quente, estavel ate reso maxima
        const float in = fastTanh(x - ladK * c.y3) ;
        float v = in;
        for (int i = 0; i < 4; ++i) {
            const float t = (v - c.s[size_t(i)]) * ladG;
            const float y = t + c.s[size_t(i)];
            c.s[size_t(i)] = flushDenormal(y + t);
            v = y;
        }
        c.y3 = v;
        return v * (1.0f + 0.6f * ladK);
    }

    void process(float& l, float& r) {
        if (type == fOff) return;
        float x[2] = {l, r};
        if (drive > 0.001f) {
            const float g = 1.0f + 6.0f * drive;
            for (float& v : x) v = fastTanh(v * g) / std::sqrt(g);
        }
        for (int c = 0; c < 2; ++c) {
            float v = x[c];
            switch (type) {
                case fLp12: v = a[size_t(c)].lp(v); break;
                case fHp12: v = a[size_t(c)].hp(v); break;
                case fBp: v = a[size_t(c)].bpNorm(v); break;
                case fNotch: { const auto o = a[size_t(c)].tick(v); v = o.lp + o.hp; break; }
                case fLp24: v = b[size_t(c)].lp(a[size_t(c)].lp(v)); break;
                case fHp24: v = b[size_t(c)].hp(a[size_t(c)].hp(v)); break;
                case fLadder: v = ladder(lad[size_t(c)], v); break;
                case fFormant: {
                    auto& f = fm[size_t(c)];
                    v = (f[0].bpNorm(v) + 0.7f * f[1].bpNorm(v) + 0.35f * f[2].bpNorm(v)) * 3.2f;   // bandas estreitas: compensa o nivel
                    break;
                }
                case fResonator: {
                    auto& buf = res[size_t(c)];
                    const float rp = float(resW) - resDelay * (c == 0 ? 1.0f : 1.002f);
                    const float flr = std::floor(rp);
                    const int i0 = (int(flr) % kResSize + kResSize) % kResSize;
                    const float fr = rp - flr;
                    const float rd = buf[size_t(i0)] + fr * (buf[size_t((i0 + 1) % kResSize)] - buf[size_t(i0)]);
                    resDamp[size_t(c)] = flushDenormal(resDamp[size_t(c)] + 0.6f * (rd - resDamp[size_t(c)]));
                    buf[size_t(resW)] = fastTanh(v * 0.5f + resDamp[size_t(c)] * resFb);
                    v = 0.4f * v + rd * 0.9f;
                    break;
                }
                default: break;
            }
            x[c] = v;
        }
        if (type == fResonator) resW = (resW + 1) % kResSize;
        l = x[0];
        r = x[1];
    }
};

}  // namespace atmos
