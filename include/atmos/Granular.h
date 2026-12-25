// EPINOX ATMOS - SAMPLE (reproducao), GRANULAR (graos por camada) e PARTICLE ENGINE (nuvem global).
// Graos pre-alocados e limitados pela qualidade (ECO/HIGH/ULTRA). Nada aloca no audio.
#pragma once

#include <array>
#include <atomic>
#include <vector>

#include "Dsp.h"
#include "Sample.h"

namespace atmos {

enum GrainEnv : int { geHann = 0, geTukey, geTriangle, geDecay };
inline constexpr const char* kGrainEnvs = "Hann|Tukey|Triangle|Decay";

inline float grainWindow(int shape, float t) {   // t 0..1
    switch (shape) {
        case geTukey: { const float a = 0.25f; if (t < a) return 0.5f - 0.5f * std::cos(kPiF * t / a); if (t > 1.0f - a) return 0.5f - 0.5f * std::cos(kPiF * (1.0f - t) / a); return 1.0f; }
        case geTriangle: return 1.0f - std::fabs(2.0f * t - 1.0f);
        case geDecay: return std::min(1.0f, t * 40.0f) * std::exp(-4.0f * t);
        default: return 0.5f - 0.5f * std::cos(kTwoPiF * t);
    }
}

inline int qualityGrains(int q) { return q == 0 ? 16 : (q == 1 ? 32 : 64); }

struct Grain {
    bool active = false;
    double pos = 0.0, inc = 1.0;    // posicao/avanco em amostras da fonte
    float t = 0.0f, dt = 0.0f;      // fase da janela
    float gl = 1.0f, gr = 1.0f;     // pan
};

// ------------------------------------------------------------------ SAMPLE (uma camada de uma voz)
struct SampleControls {
    float start = 0, end = 1, xfade = 0.1f;
    bool loop = true, reverse = false;
    double ratio = 1.0;   // velocidade de leitura (altura e taxa da fonte ja incluidas)
};

struct SamplePlayer {
    double pos = 0.0;
    bool done = false;
    void reset(const SampleData* s, const SampleControls& c) {
        done = false;
        if (!s) { pos = 0; return; }
        const double len = double(s->length());
        pos = c.reverse ? clampv(double(c.end), 0.0, 1.0) * len - 2.0 : clampv(double(c.start), 0.0, 1.0) * len + 1.0;
    }
    void tick(const SampleData* s, const SampleControls& c, float& l, float& r) {
        l = r = 0.0f;
        if (!s || done || s->length() < 8) return;
        const double len = double(s->length());
        double a = clampv(double(c.start), 0.0, 0.99) * len + 1.0, b = clampv(double(c.end), 0.01, 1.0) * len - 3.0;
        if (b < a + 64.0) b = std::min(len - 3.0, a + 64.0);
        const double span = b - a;
        const double xf = clampv(double(c.xfade), 0.0, 0.5) * span;
        l = readSample(s->l, pos);
        r = readSample(s->r, pos);
        // CROSSFADE LOOP: perto do fim do loop mistura com o trecho antes do inicio do loop
        if (c.loop && xf > 1.0) {
            const double toEnd = c.reverse ? pos - a : b - pos;
            if (toEnd < xf) {
                const float w = float(toEnd / xf);   // 1 -> 0
                const double other = c.reverse ? pos + span : pos - span;
                l = l * w + readSample(s->l, other) * (1.0f - w);
                r = r * w + readSample(s->r, other) * (1.0f - w);
            }
        }
        pos += c.reverse ? -c.ratio : c.ratio;
        if (!c.reverse && pos >= b) { if (c.loop) pos -= span; else done = true; }
        if (c.reverse && pos <= a) { if (c.loop) pos += span; else done = true; }
    }
};

// ------------------------------------------------------------------ GRANULAR (uma camada de uma voz)
struct GranularControls {
    float sizeMs = 120, density = 20, position = 0.3f, scan = 0.0f, spread = 0.5f, posRand = 0.1f, pitchRand = 0.0f, reverse = 0.0f;
    int env = geHann;
    bool freeze = false;
    double ratio = 1.0;    // altura (nota/root e taxa da fonte)
    float posMod = 0.0f;   // modulacao de posicao (matriz / LFO da camada)
    int maxGrains = 32;
};

struct GranularVoice {
    static constexpr int kMax = 64;
    std::array<Grain, kMax> g{};
    double scanPos = 0.0, spawnAcc = 0.0;
    Rng rng{1};
    int active = 0;

    void reset(uint32_t seed, float position) {
        for (auto& x : g) x.active = false;
        rng.setSeed(seed);
        scanPos = position;
        spawnAcc = 1.0;   // o primeiro grao sai logo
        active = 0;
    }

    void spawn(const SampleData* s, const GranularControls& c, float sr) {
        const int cap = std::min(kMax, c.maxGrains);
        if (active >= cap) return;
        for (auto& x : g) {
            if (x.active) continue;
            const double len = double(s->length());
            const float jitter = (rng.uni() * 2.0f - 1.0f) * c.posRand;
            const double p = clampv(scanPos + double(c.posMod) + double(jitter) * 0.5, 0.0, 1.0);
            const bool rev = rng.uni() < c.reverse;
            const float st = (rng.uni() * 2.0f - 1.0f) * c.pitchRand * 12.0f;
            const double inc = c.ratio * std::exp2(double(st) / 12.0) * (rev ? -1.0 : 1.0);
            const float durS = clampv(c.sizeMs, 5.0f, 2000.0f) * 0.001f * (0.85f + 0.3f * rng.uni());
            x.pos = clampv(p * len, 2.0, len - 3.0);
            x.inc = inc * double(s->sampleRate / sr);
            x.t = 0.0f;
            x.dt = 1.0f / (durS * sr);
            const float pan = clampv((rng.uni() * 2.0f - 1.0f) * c.spread, -1.0f, 1.0f);
            const float a = (pan + 1.0f) * 0.25f * kPiF;
            x.gl = std::cos(a) * 1.41421356f;
            x.gr = std::sin(a) * 1.41421356f;
            x.active = true;
            ++active;
            return;
        }
    }

    void tick(const SampleData* s, const GranularControls& c, float sr, float& l, float& r) {
        l = r = 0.0f;
        if (!s || s->length() < 8) return;
        // SCAN: velocidade da cabeca de leitura (1 = tempo real; 0 ou FREEZE = parada)
        if (!c.freeze) {
            scanPos += double(c.scan) * double(s->sampleRate) / double(sr) / double(s->length());
            if (scanPos > 1.0) scanPos -= 1.0;
            if (scanPos < 0.0) scanPos += 1.0;
        }
        spawnAcc += double(clampv(c.density, 0.5f, 400.0f)) / double(sr);
        while (spawnAcc >= 1.0) { spawnAcc -= 1.0; spawn(s, c, sr); }
        const double len = double(s->length());
        for (auto& x : g) {
            if (!x.active) continue;
            const float w = grainWindow(c.env, x.t);
            l += readSample(s->l, x.pos) * w * x.gl;
            r += readSample(s->r, x.pos) * w * x.gr;
            x.pos += x.inc;
            x.t += x.dt;
            if (x.t >= 1.0f || x.pos < 2.0 || x.pos > len - 3.0) { x.active = false; --active; }
        }
        // normaliza pela sobreposicao media (densidade x tamanho)
        const float overlap = std::max(1.0f, std::min(c.density * c.sizeMs * 0.001f, float(std::min(kMax, c.maxGrains))));
        const float norm = 2.2f / std::sqrt(overlap);
        l *= norm;
        r *= norm;
    }
};

// ------------------------------------------------------------------ PARTICLE ENGINE (nuvem global a partir do proprio som)
enum ParticleMode : int { pmCosmicDust = 0, pmNebulaCloud, pmDarkParticles, pmFrozenMatter, pmHarmonicDust, pmReverseCloud, pmOrganicFlow, pmStellarWind };
inline constexpr const char* kParticleModes = "Cosmic Dust|Nebula Cloud|Dark Particles|Frozen Matter|Harmonic Dust|Reverse Cloud|Organic Flow|Stellar Wind";

struct ParticleControls {
    int mode = pmCosmicDust;
    float grainMs = 280, spread = 0.72f, mix = 0.46f;
    float density = 0.5f, pitch = 0.0f, pitchRand = 0.0f, posRand = 0.5f, reverse = 0.0f, feedback = 0.0f;
    bool freeze = false;
    int maxGrains = 64;
};

struct ParticleEngine {
    static constexpr int kMax = 128;
    std::vector<float> bufL, bufR;
    int size = 0, w = 0;
    std::array<Grain, kMax> g{};
    int active = 0;
    double spawnAcc = 0.0;
    Rng rng{99};
    double t = 0.0;
    std::array<Svf, 2> colour;   // filtro de caracter do modo
    std::array<OnePole, 2> fbHp;
    float fbL = 0, fbR = 0;
    float level = 0.0f;           // energia das particulas (fonte "Particle Engine" da matriz)
    float sr = 48000.0f;
    std::atomic<int> grainCount{0};

    void prepare(float rate) {
        sr = rate;
        size = nextPow2(int(4.5f * rate));
        bufL.assign(size_t(size), 0.0f);
        bufR.assign(size_t(size), 0.0f);
        reset();
    }
    void reset() {
        std::fill(bufL.begin(), bufL.end(), 0.0f);
        std::fill(bufR.begin(), bufR.end(), 0.0f);
        for (auto& x : g) x.active = false;
        active = 0; spawnAcc = 0; fbL = fbR = 0; level = 0; w = 0;
        for (auto& f : colour) f.reset();
        for (auto& f : fbHp) f.reset();
    }

    // assinatura de cada modo: tamanho x, densidade (graos/s), altura base, variacao, reverso, filtro, posicao
    struct Sig { float sizeMul, dens, pitchSt, pitchRand, reverse, filtHz, filtQ; int filtType; float delayS; };
    static Sig sig(int m) {
        switch (m) {
            case pmNebulaCloud: return {2.2f, 18, 0, 0.05f, 0.1f, 3500, 0.6f, 0, 0.8f};
            case pmDarkParticles: return {1.0f, 45, -12, 0.15f, 0.2f, 900, 0.8f, 0, 0.5f};
            case pmFrozenMatter: return {1.6f, 30, 0, 0.02f, 0.3f, 6000, 0.6f, 0, 1.2f};
            case pmHarmonicDust: return {0.5f, 55, 12, 0.0f, 0.0f, 9000, 0.6f, 0, 0.4f};
            case pmReverseCloud: return {1.4f, 22, 0, 0.05f, 1.0f, 7000, 0.6f, 0, 1.5f};
            case pmOrganicFlow: return {1.0f, 25, 0, 0.25f, 0.25f, 4500, 0.7f, 2, 0.9f};
            case pmStellarWind: return {2.8f, 16, 7, 0.1f, 0.15f, 2600, 1.4f, 2, 1.0f};
            default: return {0.25f, 70, 12, 0.35f, 0.15f, 11000, 0.6f, 1, 0.3f};   // Cosmic Dust: graos pequenos, esparsos, agudos
        }
    }

    // entrada: o som seco (principal); saida: nuvem somada em outL/outR e no envio
    void process(const float* inL, const float* inR, float* outL, float* outR, float* sendL, float* sendR, int n, const ParticleControls& c, bool on,
                 float fade) {
        const Sig s = sig(c.mode);
        const bool frozen = c.freeze || c.mode == pmFrozenMatter;
        for (int ch = 0; ch < 2; ++ch) colour[size_t(ch)].set(s.filtHz * (ch ? 1.03f : 1.0f), s.filtQ, sr);
        for (auto& f : fbHp) f.setCutoff(120.0f, sr);
        const float fb = clampv(c.feedback, 0.0f, 0.7f);
        const float dens = s.dens * (0.15f + 1.7f * c.density);
        const float sizeS = clampv(c.grainMs * s.sizeMul, 5.0f, 2000.0f) * 0.001f;
        const int cap = std::min(kMax, c.maxGrains);
        for (int i = 0; i < n; ++i) {
            t += 1.0 / double(sr);
            // grava o som (com realimentacao controlada) no buffer circular; FREEZE para de gravar
            if (!frozen) {
                bufL[size_t(w)] = inL[i] + fbHp[0].hp(fbL) * fb;
                bufR[size_t(w)] = inR[i] + fbHp[1].hp(fbR) * fb;
                w = (w + 1) & (size - 1);
            }
            float yl = 0, yr = 0;
            if (on && fade > 0.0f) {
                float rate = dens;
                if (c.mode == pmOrganicFlow) rate *= 0.4f + 1.2f * (0.5f + 0.5f * valueNoise(t * 0.7, 321u));
                spawnAcc += double(rate) / double(sr);
                while (spawnAcc >= 1.0) {
                    spawnAcc -= 1.0;
                    if (active >= cap) break;
                    for (auto& x : g) {
                        if (x.active) continue;
                        // congelado: le so o trecho mais recente (o que foi gravado ate o FREEZE)
                        const float back = frozen ? s.delayS * 0.3f + c.posRand * 0.9f * rng.uni() + sizeS : s.delayS + c.posRand * 2.5f * rng.uni() + sizeS;
                        const double start = double(w) - double(back * sr);
                        float st = s.pitchSt + c.pitch + (rng.bi()) * (s.pitchRand + c.pitchRand) * 12.0f;
                        if (c.mode == pmHarmonicDust) { static constexpr float kH[4] = {0, 7, 12, 19}; st = c.pitch + kH[rng.next() % 4u]; }
                        const bool rev = rng.uni() < std::max(s.reverse, c.reverse);
                        x.inc = std::exp2(double(st) / 12.0) * (rev ? -1.0 : 1.0);
                        // le de tras para frente a partir do fim do trecho
                        x.pos = rev ? start + double(sizeS * sr) * std::fabs(x.inc) : start;
                        x.t = 0.0f;
                        x.dt = 1.0f / (sizeS * (0.8f + 0.4f * rng.uni()) * sr);
                        const float pan = rng.bi() * c.spread;
                        const float a = (pan + 1.0f) * 0.25f * kPiF;
                        x.gl = std::cos(a) * 1.41421356f;
                        x.gr = std::sin(a) * 1.41421356f;
                        x.active = true;
                        ++active;
                        break;
                    }
                }
                for (auto& x : g) {
                    if (!x.active) continue;
                    const float win = grainWindow(c.mode == pmCosmicDust ? geDecay : geHann, x.t);
                    const double p = x.pos;
                    const int i0 = int(std::floor(p));
                    const float fr = float(p - std::floor(p));
                    const int a0 = i0 & (size - 1), a1 = (i0 + 1) & (size - 1);
                    yl += (bufL[size_t(a0)] + fr * (bufL[size_t(a1)] - bufL[size_t(a0)])) * win * x.gl;
                    yr += (bufR[size_t(a0)] + fr * (bufR[size_t(a1)] - bufR[size_t(a0)])) * win * x.gr;
                    x.pos += x.inc;
                    x.t += x.dt;
                    if (x.t >= 1.0f) { x.active = false; --active; }
                }
                const float norm = 1.0f / std::sqrt(std::max(1.0f, rate * sizeS));
                yl *= norm;
                yr *= norm;
                if (s.filtType == 1) { yl = colour[0].hp(yl); yr = colour[1].hp(yr); }
                else if (s.filtType == 2) { yl = colour[0].bpNorm(yl) * 1.6f; yr = colour[1].bpNorm(yr) * 1.6f; }
                else { yl = colour[0].lp(yl); yr = colour[1].lp(yr); }
                yl = 0.9f * fastTanh(yl / 0.9f);
                yr = 0.9f * fastTanh(yr / 0.9f);
            } else if (active > 0) {
                for (auto& x : g) x.active = false;
                active = 0;
            }
            fbL = flushDenormal(yl);
            fbR = flushDenormal(yr);
            const float g2 = c.mix * fade;
            outL[i] += yl * g2;
            outR[i] += yr * g2;
            sendL[i] += yl * g2;
            sendR[i] += yr * g2;
            level = 0.9995f * level + 0.0005f * (std::fabs(yl) + std::fabs(yr));
        }
        grainCount.store(active, std::memory_order_relaxed);
    }
};

}  // namespace atmos
