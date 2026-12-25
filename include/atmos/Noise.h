// EPINOX ATMOS - COSMIC NOISE ENGINE (fonte de ruido de qualquer camada).
// Tipos basicos (White, Pink, Brown, Blue, Violet) e tipos processados, que combinam de verdade filtros,
// modulacao, ressonadores, envelopes e rajadas (nao sao so nomes diferentes para o mesmo ruido).
#pragma once

#include <array>

#include "Dsp.h"

namespace atmos {

enum NoiseType : int {
    nWhite = 0, nPink, nBrown, nBlue, nViolet,
    nCosmic, nStellarWind, nDeepSpace, nOrganicAir, nMetallic, nIndustrial, nBreathing, nOceanic, nElectrical, nAlien, nAnalogDust
};

struct NoiseControls {
    int type = nCosmic;
    float color = 0.0f;      // -1 escuro .. +1 claro (inclinacao)
    float density = 0.5f;    // rajadas / estalos / quantidade de camadas internas
    float movement = 0.4f;   // velocidade e profundidade da modulacao interna
    float reso = 0.3f;       // ressonancia dos filtros internos
    float random = 0.3f;     // quanto a modulacao interna e aleatoria
    float texture = 0.5f;    // caracteristica secundaria de cada tipo
    float spread = 0.6f;     // descorrelacao estereo
};

// um canal de ruido "colorido"
struct ColorNoise {
    Rng rng{1};
    float b0 = 0, b1 = 0, b2 = 0, b3 = 0, b4 = 0, b5 = 0, b6 = 0;   // pink (Paul Kellet)
    float brown = 0, lastPink = 0, lastWhite = 0;
    void seed(uint32_t s) { rng.setSeed(s); b0 = b1 = b2 = b3 = b4 = b5 = b6 = brown = lastPink = lastWhite = 0; }
    float white() { return rng.bi(); }
    float pink(float w) {
        b0 = 0.99886f * b0 + w * 0.0555179f; b1 = 0.99332f * b1 + w * 0.0750759f; b2 = 0.96900f * b2 + w * 0.1538520f;
        b3 = 0.86650f * b3 + w * 0.3104856f; b4 = 0.55000f * b4 + w * 0.5329522f; b5 = -0.7616f * b5 - w * 0.0168980f;
        const float p = b0 + b1 + b2 + b3 + b4 + b5 + b6 + w * 0.5362f;
        b6 = w * 0.115926f;
        return p * 0.11f;
    }
    float brownN(float w) { brown = 0.996f * brown + w * 0.06f; return brown * 2.2f; }
};

struct CosmicNoise {
    std::array<ColorNoise, 2> src;
    std::array<Svf, 2> bpA, bpB, bpC, lp, hp;
    std::array<OnePole, 2> tiltLp;
    std::array<std::array<float, 4>, 2> comb{};   // posicao de escrita dos ressonadores metalicos
    static constexpr int kCombSize = 2048;
    std::array<std::array<std::array<float, kCombSize>, 4>, 2> combBuf{};
    std::array<std::array<float, 4>, 2> combDamp{};
    int combW = 0;
    Rng ev{3};
    double t = 0.0;            // tempo interno em segundos
    uint32_t seed = 1;
    float crackleEnv[2] = {0, 0};
    float shHold[2] = {0, 0};
    int shCount = 0;
    float ringPhase = 0.0f;
    float gust = 0.0f;
    int ctl = 0;
    // valores de controle (taxa de controle)
    float cA = 800, cB = 1800, cLp = 8000, cHp = 40, q = 1.0f, amp = 1.0f, cRing = 300;

    void reset(uint32_t s) {
        seed = s;
        src[0].seed(s * 3u + 11u);
        src[1].seed(s * 7u + 101u);
        for (int c = 0; c < 2; ++c) {
            bpA[size_t(c)].reset(); bpB[size_t(c)].reset(); bpC[size_t(c)].reset(); lp[size_t(c)].reset(); hp[size_t(c)].reset();
            tiltLp[size_t(c)].reset();
            for (auto& b : combBuf[size_t(c)]) b.fill(0.0f);
            combDamp[size_t(c)].fill(0.0f);
            crackleEnv[c] = shHold[c] = 0.0f;
        }
        combW = 0;
        ev.setSeed(s + 999u);
        t = double(s % 1000u) * 0.37;   // cada nota comeca num ponto diferente da modulacao
        shCount = 0; ringPhase = 0; gust = 0; ctl = 0;
    }

    // modulacao interna suave: mistura de senoide lenta e ruido de valor (RANDOMNESS)
    float modv(double rate, uint32_t k, float random) const {
        const float s = std::sin(float(std::fmod(t * rate * 6.283185307 + double(k) * 1.7, 6.283185307)));
        const float r = valueNoise(t * rate * 1.3, seed + k * 131u);
        return s * (1.0f - random) + r * random;
    }

    void control(const NoiseControls& c, float sr) {
        const float mv = 0.05f + 1.6f * c.movement;   // Hz de base da modulacao interna
        const float qq = 0.6f + 12.0f * c.reso * c.reso;
        q = qq;
        amp = 1.0f;
        switch (c.type) {
            case nCosmic:
                cA = 350.0f * std::exp2(1.8f * modv(mv * 0.11, 1, c.random) + 2.0f * c.texture);
                cB = 900.0f * std::exp2(1.4f * modv(mv * 0.07, 2, c.random) + 1.5f * c.texture);
                cLp = 9000.0f; cHp = 60.0f;
                break;
            case nStellarWind: {
                gust = 0.5f + 0.5f * fbmNoise(t * mv * 0.25, seed + 7u, 3);
                cA = 300.0f + 2600.0f * gust * (0.4f + c.texture);
                cB = cA * (1.6f + 0.6f * c.texture);
                amp = 0.25f + 0.95f * std::pow(gust, 1.0f + 2.0f * c.density);
                cLp = 7000.0f; cHp = 120.0f;
                break;
            }
            case nDeepSpace:
                cLp = 90.0f + 320.0f * (0.5f + 0.5f * modv(mv * 0.05, 3, c.random)) * (0.5f + c.texture);
                cA = 2500.0f + 2000.0f * modv(mv * 0.03, 4, c.random);   // assobio distante
                amp = 0.75f + 0.25f * modv(mv * 0.09, 5, c.random);
                cHp = 20.0f;
                break;
            case nOrganicAir: {
                const double br = 0.12 + 0.25 * c.movement;   // respiracao
                const float ph = float(std::fmod(t * br, 1.0));
                const float breath = ph < 0.4f ? std::sin(ph / 0.4f * kPiF * 0.5f) : std::pow(1.0f - (ph - 0.4f) / 0.6f, 1.6f);
                amp = 0.15f + 0.85f * breath * (0.7f + 0.3f * modv(0.3, 6, c.random));
                cHp = 900.0f + 2200.0f * c.texture; cLp = 6000.0f + 7000.0f * breath;
                cA = 3000.0f;
                break;
            }
            case nMetallic: {
                const float base = 90.0f * std::exp2(4.0f * c.texture) * (0.9f + 0.1f * modv(mv * 0.2, 7, c.random));
                cA = base;
                cLp = 12000.0f; cHp = 80.0f;
                for (int ch = 0; ch < 2; ++ch)
                    for (int i = 0; i < 4; ++i) combDamp[size_t(ch)][size_t(i)] = 0.0f;
                break;
            }
            case nIndustrial:
                cLp = 300.0f + 2500.0f * c.texture; cHp = 40.0f;
                cA = 1200.0f * std::exp2(modv(mv * 0.4, 8, c.random));
                break;
            case nBreathing: {
                const double br = 0.08 + 0.2 * c.movement;
                const float ph = float(std::fmod(t * br, 1.0));
                const float breath = 0.5f - 0.5f * std::cos(kTwoPiF * ph);
                amp = 0.1f + 0.9f * breath;
                // formantes "ah" -> "oo" conforme a respiracao
                const float vow = clampv(breath * (0.4f + c.texture), 0.0f, 1.0f);
                cA = 730.0f + (300.0f - 730.0f) * vow;
                cB = 1090.0f + (870.0f - 1090.0f) * vow;
                cLp = 5000.0f; cHp = 100.0f;
                break;
            }
            case nOceanic: {
                const float wave = 0.5f + 0.5f * std::sin(float(std::fmod(t * (0.05 + 0.15 * c.movement), 1.0)) * kTwoPiF);
                const float wave2 = 0.5f + 0.5f * modv(0.11, 9, c.random);
                const float sw = clampv(0.7f * wave + 0.3f * wave2, 0.0f, 1.0f);
                amp = 0.2f + 0.8f * sw * sw;
                cLp = 250.0f + 6000.0f * sw * (0.4f + c.texture);
                cHp = 30.0f;
                break;
            }
            case nElectrical:
                cA = 2400.0f * std::exp2(modv(mv * 0.8, 10, c.random));
                cHp = 600.0f; cLp = 11000.0f;
                cRing = 50.0f + 70.0f * c.texture;
                break;
            case nAlien:
                cA = 600.0f * std::exp2(2.5f * modv(mv * 0.6, 11, 0.6f + 0.4f * c.random) + 1.5f * c.texture);
                cRing = 80.0f * std::exp2(3.0f * (0.5f + 0.5f * modv(mv * 0.3, 12, c.random)));
                cLp = 9000.0f; cHp = 100.0f;
                break;
            case nAnalogDust:
                cLp = 3000.0f + 6000.0f * c.texture; cHp = 300.0f;
                break;
            default:
                cLp = 18000.0f; cHp = 20.0f;
                break;
        }
        for (int ch = 0; ch < 2; ++ch) {
            const float detune = ch == 0 ? 1.0f : (1.0f + 0.06f * c.spread);
            bpA[size_t(ch)].set(cA * detune, q, sr);
            bpB[size_t(ch)].set(cB / detune, q * 0.8f, sr);
            bpC[size_t(ch)].set(cA * 2.7f * detune, q * 0.7f, sr);
            lp[size_t(ch)].set(cLp, 0.707f, sr);
            hp[size_t(ch)].set(cHp, 0.707f, sr);
            // COLOR: -1 = escuro (corte em 600 Hz), +1 = claro (corte alto)
            // COLOR < 0: passa-baixas que desce ate 600 Hz; COLOR > 0: realce acima de 3 kHz
            tiltLp[size_t(ch)].setCutoff(c.color >= 0.0f ? 3000.0f : 600.0f * std::exp2(5.0f * (c.color + 1.0f)), sr);
        }
    }

    // gera 1 amostra estereo
    void tick(const NoiseControls& c, float sr, float& outL, float& outR) {
        if ((ctl++ & 31) == 0) control(c, sr);
        t += 1.0 / double(sr);
        float o[2];
        const float w0 = src[0].white();
        const float wIndep = src[1].white();
        for (int ch = 0; ch < 2; ++ch) {
            // SPREAD: 0 = mono (mesmo ruido nos dois lados), 1 = ruidos independentes
            const float w = ch == 0 ? w0 : (w0 * (1.0f - c.spread) + wIndep * c.spread);
            auto& s = src[size_t(ch)];
            const float pk = s.pink(w);
            float y = 0.0f;
            switch (c.type) {
                case nWhite: y = w * 0.5f; break;
                case nPink: y = pk * 1.4f; break;
                case nBrown: y = s.brownN(w); break;
                case nBlue: y = (pk - s.lastPink) * 2.5f; break;
                case nViolet: y = (w - s.lastWhite) * 0.35f; break;
                case nCosmic: {
                    const float a = bpA[size_t(ch)].bpNorm(pk), b = bpB[size_t(ch)].bpNorm(pk);
                    y = (a * 1.2f + b * (0.4f + 0.8f * c.density)) * 1.4f + w * 0.05f * (1.0f - c.density);
                    break;
                }
                case nStellarWind: {
                    const float a = bpA[size_t(ch)].bpNorm(pk), b = bpB[size_t(ch)].bpNorm(pk);
                    y = (a + 0.6f * b) * 1.6f * amp;
                    break;
                }
                case nDeepSpace: {
                    const float rumble = lp[size_t(ch)].lp(s.brownN(w));
                    const float whistle = bpA[size_t(ch)].bpNorm(pk) * 0.25f * c.density;
                    y = (rumble * 1.3f + whistle) * amp;
                    break;
                }
                case nOrganicAir: y = hp[size_t(ch)].hp(lp[size_t(ch)].lp(w)) * 0.8f * amp; break;
                case nMetallic: {
                    // 4 ressonadores (pente) inarmonicos excitados por ruido em rajadas (DENSITY)
                    static constexpr float kRatio[4] = {1.0f, 1.4687f, 2.0941f, 2.8273f};
                    const float exc = w * (0.15f + 0.85f * c.density) * 0.3f;
                    float sum = 0.0f;
                    const float fb = 0.90f + 0.095f * c.reso;
                    for (int i = 0; i < 4; ++i) {
                        const float f = cA * kRatio[i] * (ch == 0 ? 1.0f : 1.0f + 0.004f * c.spread);
                        const float d = clampv(sr / f, 2.0f, float(kCombSize - 2));
                        auto& buf = combBuf[size_t(ch)][size_t(i)];
                        const float rp = float(combW) - d;
                        const int i0 = (int(std::floor(rp)) + kCombSize * 4) % kCombSize;
                        const float fr = rp - std::floor(rp);
                        const float r = buf[size_t(i0)] + fr * (buf[size_t((i0 + 1) % kCombSize)] - buf[size_t(i0)]);
                        float& dmp = combDamp[size_t(ch)][size_t(i)];
                        dmp = flushDenormal(dmp + 0.45f * (r - dmp));
                        buf[size_t(combW)] = exc + dmp * fb;
                        sum += r;
                    }
                    y = hp[size_t(ch)].hp(sum) * 0.5f;
                    break;
                }
                case nIndustrial: {
                    const float rumble = lp[size_t(ch)].lp(s.brownN(w)) * 0.8f;
                    // sample & hold em rajadas: textura de maquina (taxa pela DENSITY)
                    if (ch == 0 && ++shCount >= int(sr / (300.0f + 6000.0f * c.density))) {
                        shCount = 0;
                        shHold[0] = ev.bi(); shHold[1] = ev.bi();
                    }
                    const float bursts = bpA[size_t(ch)].bpNorm(shHold[ch]) * 0.6f;
                    y = rumble + bursts;
                    break;
                }
                case nBreathing: {
                    const float a = bpA[size_t(ch)].bpNorm(pk), b = bpB[size_t(ch)].bpNorm(pk);
                    y = (a + 0.7f * b) * 1.5f * amp + hp[size_t(ch)].hp(w) * 0.05f * amp;
                    break;
                }
                case nOceanic: y = lp[size_t(ch)].lp(s.brownN(w) * 0.7f + pk * 0.8f) * 1.2f * amp; break;
                case nElectrical: {
                    // estalos esparsos (DENSITY) + zumbido filtrado
                    if (ev.uni() < (0.00005f + 0.004f * c.density * c.density) * (48000.0f / sr)) crackleEnv[ch] = 0.6f + 0.4f * ev.uni();
                    crackleEnv[ch] *= 0.985f;
                    if (ch == 0) { ringPhase += cRing / sr; if (ringPhase >= 1.0f) ringPhase -= 1.0f; }
                    const float buzz = (2.0f * ringPhase - 1.0f) * 0.06f * c.texture;
                    y = hp[size_t(ch)].hp(w * crackleEnv[ch] + bpA[size_t(ch)].bpNorm(w) * 0.08f + buzz);
                    break;
                }
                case nAlien: {
                    if (ch == 0) { ringPhase += cRing / sr; if (ringPhase >= 1.0f) ringPhase -= 1.0f; }
                    const float ring = std::sin(kTwoPiF * ringPhase + (ch == 1 ? 0.8f * c.spread : 0.0f));
                    const float res = bpA[size_t(ch)].bpNorm(pk);
                    y = (res * (0.4f + 0.6f * ring) + bpC[size_t(ch)].bpNorm(w) * 0.3f * c.density) * 1.5f;
                    break;
                }
                case nAnalogDust: {
                    const float hiss = lp[size_t(ch)].lp(w) * 0.12f;
                    if (ev.uni() < (0.0001f + 0.003f * c.density) * (48000.0f / sr)) crackleEnv[ch] = (ev.uni() < 0.5f ? -1.0f : 1.0f) * (0.4f + 0.6f * ev.uni());
                    const float click = crackleEnv[ch];
                    crackleEnv[ch] *= 0.55f;
                    y = hp[size_t(ch)].hp(hiss + click);
                    break;
                }
                default: break;
            }
            s.lastPink = pk;
            s.lastWhite = w;
            // COLOR: mistura entre a versao filtrada (escura) e a original (clara)
            const float dark = tiltLp[size_t(ch)].lp(y);
            o[ch] = finiteOr0(c.color >= 0.0f ? y + (y - dark) * c.color * 1.5f : dark);
        }
        if (c.type == nMetallic) combW = (combW + 1) % kCombSize;
        outL = o[0];
        outR = o[1];
    }
};

}  // namespace atmos
