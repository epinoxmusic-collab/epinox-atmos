// EPINOX ATMOS - FX ENGINE (Drive -> Chorus -> Delay -> Reverb), STEREO e protecao de saida.
// Toda memoria e reservada no prepare(); nada aloca na thread de audio.
#pragma once

#include <array>
#include <vector>

#include "Dsp.h"

namespace atmos {

// ------------------------------------------------------------------ DRIVE
enum DriveType : int { dAnalog = 0, dTube, dTape, dSoftClip, dHarmonic };

struct Drive {
    std::array<OnePole, 2> tone, tapeLp, dcBlock;
    void reset() { for (int c = 0; c < 2; ++c) { tone[size_t(c)].reset(); tapeLp[size_t(c)].reset(); dcBlock[size_t(c)].reset(); } }
    static float shape(int t, float x) {
        switch (t) {
            case dTube: { const float y = x + 0.25f * x * x; return fastTanh(y) ; }   // assimetrico: pares
            case dTape: return fastTanh(x * 0.9f) * 1.05f;
            case dSoftClip: { const float a = clampv(x, -1.5f, 1.5f); return a - a * a * a / 6.75f; }
            case dHarmonic: {   // saturacao + 2o e 3o harmonicos (Chebyshev); o DC sai no filtro seguinte
                const float t = fastTanh(x);
                return t + 0.25f * (2.0f * t * t - 1.0f) + 0.15f * (4.0f * t * t * t - 3.0f * t);
            }
            default: return fastTanh(x);
        }
    }
    void process(float* l, float* r, int n, int type, float amount, float toneAmt, float mix, float sr) {
        const float g = 1.0f + 14.0f * amount * amount;
        // compensacao de saida: um sinal de -12 dBFS sai com o mesmo nivel
        const float comp = 0.25f / std::max(0.05f, std::fabs(shape(type, 0.25f * g) - shape(type, 0.0f)));
        for (int c = 0; c < 2; ++c) {
            tone[size_t(c)].setCutoff(800.0f * std::exp2(4.6f * toneAmt), sr);
            tapeLp[size_t(c)].setCutoff(9000.0f, sr);
            dcBlock[size_t(c)].setCutoff(15.0f, sr);
        }
        for (int i = 0; i < n; ++i) {
            float* x[2] = {l + i, r + i};
            for (int c = 0; c < 2; ++c) {
                const float dry = *x[c];
                float y = shape(type, dry * g);
                if (type == dTape) y = tapeLp[size_t(c)].lp(y);
                y = dcBlock[size_t(c)].hp(y);
                y = tone[size_t(c)].lp(y) * comp;
                *x[c] = dry + (y - dry) * mix;
            }
        }
    }
};

// ------------------------------------------------------------------ CHORUS (3 vozes moduladas por lado)
struct Chorus {
    std::vector<float> mem;
    std::array<DelayLine, 2> dl;
    double ph = 0.0;
    std::array<float, 2> fbState{};
    void prepare(float sr) {
        const int size = nextPow2(int(0.06f * sr) + 8);
        mem.assign(size_t(size) * 2, 0.0f);
        dl[0].attach(mem.data(), size);
        dl[1].attach(mem.data() + size, size);
        ph = 0.0; fbState = {};
    }
    void reset() { dl[0].clear(); dl[1].clear(); fbState = {}; }
    void process(float* l, float* r, int n, float rate, float depth, float fb, float stereo, float mix, float sr) {
        const float base = 0.012f * sr, dep = (0.0015f + 0.006f * depth) * sr;
        for (int i = 0; i < n; ++i) {
            ph += rate / sr;
            if (ph >= 1.0) ph -= 1.0;
            float in[2] = {l[i], r[i]};
            float out[2];
            for (int c = 0; c < 2; ++c) {
                dl[size_t(c)].push(in[c] + fbState[size_t(c)] * fb);
                float acc = 0.0f;
                for (int v = 0; v < 3; ++v) {
                    const float off = float(v) / 3.0f + (c == 1 ? 0.25f * stereo : 0.0f);
                    const float m = std::sin(kTwoPiF * float(ph + off));
                    acc += dl[size_t(c)].tapf(base * (0.8f + 0.25f * float(v)) + dep * m);
                }
                acc *= 0.42f;
                fbState[size_t(c)] = flushDenormal(acc);
                out[c] = acc;
            }
            l[i] = in[0] * (1.0f - 0.35f * mix) + out[0] * mix;
            r[i] = in[1] * (1.0f - 0.35f * mix) + out[1] * mix;
        }
    }
};

// ------------------------------------------------------------------ DELAY
enum DelayType : int { dlStereo = 0, dlPingPong, dlAnalog, dlTape, dlDiffuse, dlReverse };

inline double delayDivBeats(int d) {
    static constexpr double k[12] = {0.125, 0.25, 0.375, 1.0 / 3.0, 0.5, 0.75, 2.0 / 3.0, 1.0, 1.5, 2.0, 3.0, 4.0};
    return k[clampv(d, 0, 11)];
}

struct Delay {
    std::vector<float> mem;
    std::array<DelayLine, 2> dl;
    std::array<OnePole, 2> lc, hc;
    std::array<std::array<float, 2>, 2> apState{};   // difusao (2 allpass por lado)
    std::vector<float> apMem;
    std::array<std::array<DelayLine, 2>, 2> ap;
    std::array<float, 2> fbSig{};
    Smoother timeSm;
    double wow = 0.0;
    int maxDelay = 0;
    // reverse: janela que le ao contrario
    int revCounter = 0;

    void prepare(float sr) {
        maxDelay = int(4.2f * sr);
        const int size = nextPow2(maxDelay + 8);
        mem.assign(size_t(size) * 2, 0.0f);
        dl[0].attach(mem.data(), size);
        dl[1].attach(mem.data() + size, size);
        const int apSize = nextPow2(int(0.05f * sr) + 4);
        apMem.assign(size_t(apSize) * 4, 0.0f);
        for (int c = 0; c < 2; ++c)
            for (int k = 0; k < 2; ++k) ap[size_t(c)][size_t(k)].attach(apMem.data() + size_t(apSize) * size_t(c * 2 + k), apSize);
        timeSm.setTime(0.15f, sr);
        timeSm.reset(0.25f * sr);
        reset();
    }
    void reset() {
        dl[0].clear(); dl[1].clear();
        for (auto& a : ap) for (auto& d : a) d.clear();
        for (auto& f : lc) f.reset();
        for (auto& f : hc) f.reset();
        fbSig = {};
        revCounter = 0;
    }
    void process(float* l, float* r, const float* sendL, const float* sendR, int n, int type, float timeSec, float fb, float lowCut,
                 float highCut, float mod, float mix, float sr) {
        fb = clampv(fb, 0.0f, 0.95f);
        for (int c = 0; c < 2; ++c) {
            lc[size_t(c)].setCutoff(lowCut, sr);
            hc[size_t(c)].setCutoff(type == dlAnalog ? std::min(highCut, 4500.0f) : (type == dlTape ? std::min(highCut, 6500.0f) : highCut), sr);
        }
        const float target = clampv(timeSec * sr, 8.0f, float(maxDelay));
        const int apLen[2] = {int(0.0113f * sr), int(0.0171f * sr)};
        for (int i = 0; i < n; ++i) {
            const float dS = timeSm.process(target);
            wow += (0.5 + 1.1 * double(mod)) / double(sr);
            if (wow >= 1.0) wow -= 1.0;
            const float wobble = std::sin(kTwoPiF * float(wow)) * mod * (type == dlTape ? 0.004f : 0.0015f) * sr;
            const float in[2] = {sendL[i], sendR[i]};
            float wet[2];
            for (int c = 0; c < 2; ++c) {
                float rd;
                if (type == dlReverse) {
                    // le a janela anterior de tras para frente, com janela de Hann para nao estalar
                    // duas leituras ao contrario defasadas de meia janela (janelas de Hann somam 1: ganho unitario)
                    const int len = std::max(16, std::min(int(dS), maxDelay / 2 - 2));
                    const int p1 = revCounter % len, p2 = (revCounter + len / 2) % len;
                    const float w1 = 0.5f - 0.5f * std::cos(kTwoPiF * float(p1) / float(len));
                    rd = dl[size_t(c)].tap(2 * p1 + 1) * w1 + dl[size_t(c)].tap(2 * p2 + 1) * (1.0f - w1);
                } else {
                    rd = dl[size_t(c)].tapf(dS + wobble * (c == 0 ? 1.0f : -1.0f));
                }
                rd = hc[size_t(c)].lp(lc[size_t(c)].hp(rd));
                if (type == dlDiffuse)
                    for (int k = 0; k < 2; ++k) {
                        auto& a = ap[size_t(c)][size_t(k)];
                        const float delayed = a.tap(apLen[k] + c * 7);
                        const float v = rd + 0.6f * delayed;
                        a.push(v);
                        rd = delayed - 0.6f * v;
                    }
                if (type == dlTape || type == dlAnalog) rd = fastTanh(rd * 1.2f) / 1.2f;
                wet[c] = rd;
            }
            if (type == dlPingPong) {
                // a entrada vai so para a esquerda (mono) e as repeticoes cruzam de lado
                const float mono = 0.5f * (in[0] + in[1]);
                dl[0].push(flushDenormal(mono + wet[1] * fb));
                dl[1].push(flushDenormal(wet[0] * fb));
            } else {
                for (int c = 0; c < 2; ++c) dl[size_t(c)].push(flushDenormal(in[c] + wet[c] * fb));
            }
            ++revCounter;
            l[i] += wet[0] * mix;
            r[i] += wet[1] * mix;
        }
    }
};

// ------------------------------------------------------------------ REVERB (FDN de 8 linhas, modulada)
enum ReverbType : int { rvDark = 0, rvWarm, rvCosmic, rvCinematic, rvShimmer, rvInfinite };

struct Reverb {
    static constexpr int kN = 8;
    std::vector<float> mem;
    std::array<DelayLine, kN> line;
    std::array<int, kN> baseLen{};
    std::array<float, kN> damp{};
    std::array<OnePole, 2> lc, hc;
    std::array<DelayLine, 4> diff;
    std::vector<float> diffMem;
    DelayLine pre[2];
    std::vector<float> preMem;
    // shimmer: deslocador de altura de 2 cabecas (+12 st) dentro da realimentacao
    std::vector<float> shMem;
    DelayLine shBuf;
    double shPh = 0.0;
    double modPh = 0.0;
    float sr = 48000.0f;

    void prepare(float rate) {
        sr = rate;
        static constexpr float kMs[kN] = {37.1f, 43.7f, 53.3f, 61.9f, 71.3f, 83.1f, 97.7f, 113.3f};
        const int maxLen = int(0.125f * 2.2f * sr) + 64;
        const int size = nextPow2(maxLen);
        mem.assign(size_t(size) * kN, 0.0f);
        for (int i = 0; i < kN; ++i) {
            line[size_t(i)].attach(mem.data() + size_t(size) * size_t(i), size);
            baseLen[size_t(i)] = int(kMs[i] * 0.001f * sr);
        }
        const int dsize = nextPow2(int(0.02f * sr) + 4);
        diffMem.assign(size_t(dsize) * 4, 0.0f);
        for (int i = 0; i < 4; ++i) diff[size_t(i)].attach(diffMem.data() + size_t(dsize) * size_t(i), dsize);
        const int psize = nextPow2(int(0.26f * sr) + 4);
        preMem.assign(size_t(psize) * 2, 0.0f);
        pre[0].attach(preMem.data(), psize);
        pre[1].attach(preMem.data() + psize, psize);
        const int ssize = nextPow2(int(0.1f * sr) + 4);
        shMem.assign(size_t(ssize), 0.0f);
        shBuf.attach(shMem.data(), ssize);
        reset();
    }
    void reset() {
        for (auto& l : line) l.clear();
        for (auto& d : diff) d.clear();
        pre[0].clear(); pre[1].clear();
        shBuf.clear();
        damp.fill(0.0f);
        for (auto& f : lc) f.reset();
        for (auto& f : hc) f.reset();
    }

    void process(float* l, float* r, const float* sendL, const float* sendR, int n, int type, float size, float decaySec,
                 float preDelayMs, float damping, float diffusion, float lowCut, float highCut, float mix, float shimmerExtra) {
        float sizeScale = 0.45f + 1.55f * size;
        float decay = decaySec, dampA = damping, shimmer = shimmerExtra, modDepth = 0.0012f;
        switch (type) {
            case rvDark: dampA = std::min(1.0f, damping + 0.3f); break;
            case rvWarm: sizeScale *= 0.85f; dampA = std::min(1.0f, damping + 0.12f); break;
            case rvCosmic: sizeScale *= 1.25f; modDepth = 0.0035f; break;
            case rvCinematic: sizeScale *= 1.15f; decay *= 1.2f; break;
            case rvShimmer: shimmer = std::max(shimmer, 0.45f); modDepth = 0.002f; break;
            case rvInfinite: decay = 1.0e4f; modDepth = 0.002f; dampA = std::min(dampA, 0.2f); break;
            default: break;
        }
        sizeScale = std::min(sizeScale, 2.2f);
        float g[kN];
        float len[kN];
        for (int i = 0; i < kN; ++i) {
            len[i] = float(baseLen[size_t(i)]) * sizeScale;
            // ganho por linha para o tempo de decaimento pedido (RT60)
            g[i] = std::pow(10.0f, -3.0f * len[i] / (sr * std::max(decay, 0.05f)));
            if (type == rvInfinite) g[i] = 0.9997f;
        }
        const float dampCoef = 0.05f + 0.85f * dampA * dampA;
        for (int c = 0; c < 2; ++c) { lc[size_t(c)].setCutoff(lowCut, sr); hc[size_t(c)].setCutoff(highCut, sr); }
        const int preD = int(preDelayMs * 0.001f * sr);
        const float dg = 0.4f + 0.35f * diffusion;
        static constexpr int kDiff[4] = {142, 107, 379, 277};
        for (int s = 0; s < n; ++s) {
            pre[0].push(sendL[s]);
            pre[1].push(sendR[s]);
            float inL = preD > 0 ? pre[0].tap(preD) : sendL[s];
            float inR = preD > 0 ? pre[1].tap(preD) : sendR[s];
            if (type == rvInfinite) { inL *= 0.35f; inR *= 0.35f; }
            // difusao de entrada (4 allpass em serie, 2 por lado)
            for (int k = 0; k < 4; ++k) {
                float& x = (k % 2 == 0) ? inL : inR;
                auto& d = diff[size_t(k)];
                const float delayed = d.tap(int(float(kDiff[k]) * sr / 48000.0f));
                const float v = x + dg * delayed;
                d.push(v);
                x = delayed - dg * v;
            }
            modPh += 0.21 / double(sr);
            if (modPh >= 1.0) modPh -= 1.0;
            float o[kN];
            for (int i = 0; i < kN; ++i) {
                const float m = std::sin(kTwoPiF * float(modPh + double(i) * 0.125)) * modDepth * sr;
                o[i] = line[size_t(i)].tapf(len[i] + m);
                damp[size_t(i)] = flushDenormal(damp[size_t(i)] + (1.0f - dampCoef) * (o[i] - damp[size_t(i)]));
                o[i] = damp[size_t(i)] * g[i];
            }
            // matriz de Householder (energia preservada)
            float sum = 0.0f;
            for (float v : o) sum += v;
            sum *= 2.0f / float(kN);
            float shOut = 0.0f;
            if (shimmer > 0.001f) {
                shBuf.push(0.5f * (o[0] + o[1]));
                // duas cabecas lendo em velocidade dupla (+12 st), com janelas cruzadas
                const float win = 0.09f * sr;
                shPh += 1.0 / double(win);
                if (shPh >= 1.0) shPh -= 1.0;
                for (int h = 0; h < 2; ++h) {
                    float p = float(shPh) + 0.5f * float(h);
                    p -= std::floor(p);
                    const float w = std::sin(kPiF * p);
                    shOut += shBuf.tapf(1.0f + (1.0f - p) * win) * w * w;
                }
            }
            for (int i = 0; i < kN; ++i) {
                float in = (i % 2 == 0 ? inL : inR) * 0.35f;
                float fbv = o[i] - sum;
                if (i < 2) {
                    const float sh = type == rvInfinite ? shimmer * 0.35f : shimmer;
                    fbv = fbv * (1.0f - 0.5f * sh) + shOut * sh * 0.5f;
                }
                line[size_t(i)].push(flushDenormal(clampv(fbv + in, -4.0f, 4.0f)));
            }
            float wl = (o[0] + o[2] + o[4] + o[6]) * 0.5f;
            float wr = (o[1] + o[3] + o[5] + o[7]) * 0.5f;
            wl = hc[0].lp(lc[0].hp(wl));
            wr = hc[1].lp(lc[1].hp(wr));
            l[s] += wl * mix;
            r[s] += wr * mix;
        }
    }
};

// ------------------------------------------------------------------ STEREO (largura M/S + graves em mono)
struct StereoStage {
    std::array<OnePole, 4> lp;   // 2 estagios por canal (12 dB) para separar os graves
    float corrNum = 0, corrL = 0, corrR = 0;
    void reset() { for (auto& f : lp) f.reset(); corrNum = corrL = corrR = 0; }
    void process(float* l, float* r, int n, float width, bool lowMono, float lowHz, float sr, float& correlation) {
        for (auto& f : lp) f.setCutoff(lowHz, sr);
        for (int i = 0; i < n; ++i) {
            float L = l[i], R = r[i];
            if (lowMono) {
                const float lowL = lp[1].lp(lp[0].lp(L)), lowR = lp[3].lp(lp[2].lp(R));
                const float m = 0.5f * (lowL + lowR);
                L = L - lowL + m;
                R = R - lowR + m;
            }
            const float mid = 0.5f * (L + R), side = 0.5f * (L - R) * width;
            L = mid + side;
            R = mid - side;
            l[i] = L;
            r[i] = R;
            corrNum = 0.9995f * corrNum + 0.0005f * L * R;
            corrL = 0.9995f * corrL + 0.0005f * L * L;
            corrR = 0.9995f * corrR + 0.0005f * R * R;
        }
        const float den = std::sqrt(corrL * corrR);
        correlation = den > 1.0e-9f ? clampv(corrNum / den, -1.0f, 1.0f) : 1.0f;
    }
};

// ------------------------------------------------------------------ protecao de saida (limitador suave + teto)
inline float softCeil(float x) {
    const float a = std::fabs(x);
    if (a <= 0.75f) return x;
    const float y = 0.75f + 0.23f * fastTanh((a - 0.75f) / 0.23f);
    return x < 0.0f ? -y : y;
}

struct OutputProtect {
    float env = 0.0f, gain = 1.0f;
    bool clipped = false;
    void reset() { env = 0.0f; gain = 1.0f; }
    void process(float* l, float* r, int n, bool on, float sr) {
        const float rel = std::exp(-1.0f / (0.25f * sr));
        const float thr = 0.89f;   // -1 dBFS
        for (int i = 0; i < n; ++i) {
            float L = finiteOr0(l[i]), R = finiteOr0(r[i]);
            const float pk = std::max(std::fabs(L), std::fabs(R));
            if (pk > 1.0f) clipped = true;
            if (on) {
                env = pk > env ? pk : env * rel + pk * (1.0f - rel);
                const float target = env > thr ? thr / env : 1.0f;
                gain = target < gain ? target : gain + (target - gain) * (1.0f - rel);
                L *= gain;
                R *= gain;
                // teto suave acima de 0.75: nada passa de 0.98 (~ -0.2 dBFS); abaixo disso o som nao muda
                L = softCeil(L);
                R = softCeil(R);
            }
            l[i] = L;
            r[i] = R;
        }
    }
};

}  // namespace atmos
