// EPINOX ATMOS - moduladores: ENVELOPE (ADSR), LFO, EVOLUTION ENGINE e INFINITE MOTION.
#pragma once

#include <array>

#include "Dsp.h"

namespace atmos {

// ------------------------------------------------------------------ ADSR com duracoes exatas
// Cada estagio dura exatamente o tempo pedido (o progresso anda 1/(tempo*sr) por amostra).
// Curva Linear ou Exponencial (ataque rapido no inicio; decay/release caem rapido e deixam cauda).
struct Envelope {
    enum Stage : int { Idle = 0, Attack, Decay, Sustain, Release };
    int stage = Idle;
    float value = 0.0f, from = 0.0f;
    double prog = 0.0;   // double: duracoes longas (60 s / 120 s) continuam exatas
    float a = 0.5f, d = 1.0f, s = 0.8f, r = 2.0f;
    bool expo = true, loop = false;

    void setParams(float att, float dec, float sus, float rel, bool exponential, bool looping) {
        a = std::max(att, 0.0f); d = std::max(dec, 0.0005f); s = clampv(sus, 0.0f, 1.0f); r = std::max(rel, 0.0005f);
        expo = exponential; loop = looping;
    }
    void gate(bool on) {
        if (on) { stage = Attack; from = value; prog = 0.0; }
        else if (stage != Idle) { stage = Release; from = value; prog = 0.0; }
    }
    void kill() { stage = Idle; value = 0.0f; }
    bool active() const { return stage != Idle; }
    static float easeOut(float p) { const float q = 1.0f - p; return 1.0f - q * q; }          // ataque "exp"
    static float easeFall(float p) { const float q = 1.0f - p; return 1.0f - q * q * q * q; }  // queda "exp"

    float tick(float sr) {
        switch (stage) {
            case Attack: {
                if (a <= 0.0f) { prog = 1.0; }
                else prog += 1.0 / (double(a) * double(sr));
                if (prog >= 1.0) { value = 1.0f; stage = Decay; from = 1.0f; prog = 0.0; break; }
                const float p = expo ? easeOut(float(prog)) : float(prog);
                value = from + (1.0f - from) * p;
                break;
            }
            case Decay: {
                prog += 1.0 / (double(d) * double(sr));
                if (prog >= 1.0) {
                    value = s;
                    if (loop) { stage = Attack; from = value; prog = 0.0; }
                    else stage = Sustain;
                    break;
                }
                const float p = expo ? easeFall(float(prog)) : float(prog);
                value = from + (s - from) * p;
                break;
            }
            case Sustain: value = s; break;
            case Release: {
                prog += 1.0 / (double(r) * double(sr));
                if (prog >= 1.0) { value = 0.0f; stage = Idle; break; }
                const float p = expo ? easeFall(float(prog)) : float(prog);
                value = from * (1.0f - p);
                break;
            }
            default: value = 0.0f; break;
        }
        return value;
    }
    // avanca n amostras de uma vez (taxa de controle)
    float tickN(float sr, int n) { float v = value; for (int i = 0; i < n; ++i) v = tick(sr); return v; }
};

// ------------------------------------------------------------------ LFO global
enum LfoShape : int { lSine = 0, lTriangle, lSquare, lSawUp, lSawDown, lRandom, lSmoothRandom, lSampleHold, lSlowDrift };

inline double lfoDivBeats(int div) {
    static constexpr double k[12] = {0.25, 1.0 / 3.0, 0.5, 2.0 / 3.0, 1.0, 2.0, 4.0, 8.0, 16.0, 32.0, 64.0, 128.0};
    return k[clampv(div, 0, 11)];
}

struct Lfo {
    double phase = 0.0;     // ciclos (cresce sem parar; a fracao e a fase)
    double age = 0.0;       // segundos desde o (re)disparo, para DELAY e FADE IN
    float out = 0.0f, smooth = 0.0f;
    uint32_t seed = 11;

    void retrigger(float startPhase) { phase = startPhase; age = 0.0; }

    // valor bruto -1..1 em funcao da fase total
    float shapeAt(int shape, double ph) const {
        const double fl = std::floor(ph);
        const float f = float(ph - fl);
        const auto cyc = uint32_t(int64_t(fl));
        switch (shape) {
            case lSine: return std::sin(kTwoPiF * f);
            case lTriangle: return f < 0.5f ? 4.0f * f - 1.0f : 3.0f - 4.0f * f;
            case lSquare: return f < 0.5f ? 1.0f : -1.0f;
            case lSawUp: return 2.0f * f - 1.0f;
            case lSawDown: return 1.0f - 2.0f * f;
            case lRandom: { const float a = hashBi(cyc, seed), b = hashBi(cyc + 1, seed); return a + (b - a) * f; }
            case lSmoothRandom: return valueNoise(ph, seed);
            case lSampleHold: return hashBi(cyc, seed);
            case lSlowDrift: {
                const double t = ph;
                return float(0.55 * std::sin(6.283185307 * t) + 0.30 * std::sin(6.283185307 * t * 1.618 + 1.3) +
                             0.15 * std::sin(6.283185307 * t * 2.414 + 2.1)) ;
            }
            default: return 0.0f;
        }
    }

    // avanca dt segundos; hz = ciclos por segundo; se ppqPhase >= 0 a fase vem do transporte
    float advance(int shape, double hz, double dt, float depth, float delaySec, float fadeSec, float smoothAmt, bool bipolar,
                  double ppqPhase) {
        if (ppqPhase >= 0.0) phase = ppqPhase;
        else phase += hz * dt;
        age += dt;
        float v = shapeAt(shape, phase);
        if (!bipolar) v = 0.5f + 0.5f * v;
        float env = 1.0f;
        if (age < delaySec) env = 0.0f;
        else if (fadeSec > 0.0f) env = clampv(float((age - delaySec) / fadeSec), 0.0f, 1.0f);
        const float target = v * depth * env;
        // SMOOTH: 0 = sem suavizacao, 1 = ~0.5 s
        const float tc = smoothAmt * smoothAmt * 0.5f;
        const float k = tc <= 0.0f ? 1.0f : 1.0f - std::exp(-float(dt) / tc);
        smooth += (target - smooth) * k;
        out = smooth;
        return out;
    }
};

// ------------------------------------------------------------------ EVOLUTION ENGINE
// Curva de ate 16 pontos (x 0..1, y 0..1) com interpolacao escolhida pelo CURVE. A fase anda pelo TIME
// (100 ms a 300 s ou compassos do BPM) e o PLAY define como: uma vez, em loop, ida e volta ou posicoes aleatorias.
enum EvoCurve : int { ecLinear = 0, ecExp, ecLog, ecSCurve, ecRandomSmooth, ecCustom };
enum EvoPlay : int { epOneShot = 0, epLoop, epPingPong, epRandom };
enum EvoTrig : int { etContinuous = 0, etPerNote, etTransport };

struct EvoPoint { float x, y, tension; };

struct EvoCurveData {
    static constexpr int kMax = 16;
    std::array<EvoPoint, kMax> pts{};
    int n = 0;
    EvoCurveData() { setDefault(); }
    // forma do mockup: sobe, pequeno vale, segundo pico, volta ao inicio
    void setDefault() {
        n = 5;
        pts[0] = {0.0f, 0.05f, 0.0f}; pts[1] = {0.2f, 0.85f, 0.0f}; pts[2] = {0.48f, 0.55f, 0.0f};
        pts[3] = {0.78f, 0.62f, 0.0f}; pts[4] = {1.0f, 0.05f, 0.0f};
    }
    void sanitize() {
        n = clampv(n, 2, kMax);
        for (int i = 0; i < n; ++i) {
            pts[size_t(i)].x = clampv(finiteOr0(pts[size_t(i)].x), 0.0f, 1.0f);
            pts[size_t(i)].y = clampv(finiteOr0(pts[size_t(i)].y), 0.0f, 1.0f);
            pts[size_t(i)].tension = clampv(finiteOr0(pts[size_t(i)].tension), -1.0f, 1.0f);
        }
        std::sort(pts.begin(), pts.begin() + n, [](const EvoPoint& a, const EvoPoint& b) { return a.x < b.x; });
        pts[0].x = 0.0f;
        pts[size_t(n - 1)].x = 1.0f;
    }
    static float shape(int curve, float t, float tension) {
        switch (curve) {
            case ecExp: return t * t * t;
            case ecLog: { const float q = 1.0f - t; return 1.0f - q * q * q; }
            case ecSCurve: return t * t * (3.0f - 2.0f * t);
            case ecCustom: {
                if (std::fabs(tension) < 1.0e-4f) return t;
                const float e = std::exp2(-tension * 3.0f);   // tension > 0: curva para cima
                return std::pow(t, e);
            }
            default: return t;
        }
    }
    float eval(int curve, float x) const {
        if (n <= 0) return 0.0f;
        x = clampv(x, 0.0f, 1.0f);
        int i = 0;
        while (i < n - 2 && x > pts[size_t(i + 1)].x) ++i;
        const auto& a = pts[size_t(i)];
        const auto& b = pts[size_t(i + 1)];
        const float w = b.x - a.x;
        const float t = w <= 1.0e-6f ? 1.0f : (x - a.x) / w;
        return a.y + (b.y - a.y) * shape(curve, clampv(t, 0.0f, 1.0f), a.tension);
    }
};

struct EvolutionState {
    double pos = 0.0;          // 0..1 dentro do ciclo
    double travel = 0.0;       // tempo acumulado (ciclos) - ping pong / random
    bool done = false;
    float value = 0.0f;
    float randFrom = 0.0f, randTo = 0.5f;
    uint32_t randIndex = 0;

    void restart() { pos = 0.0; travel = 0.0; done = false; randIndex = 0; randFrom = 0.0f; randTo = 0.5f; }

    // cycles = quanto andar (em ciclos). ppqCycles >= 0: fase vinda do transporte (Transport Sync).
    float advance(const EvoCurveData& cd, int curve, int play, double cycles, double ppqCycles, uint32_t seed) {
        double x = 0.0;
        if (ppqCycles >= 0.0) travel = ppqCycles;
        else if (!done) travel += cycles;
        switch (play) {
            case epOneShot:
                if (travel >= 1.0) { travel = 1.0; done = true; }
                x = travel;
                break;
            case epLoop: x = travel - std::floor(travel); break;
            case epPingPong: {
                const double t = travel - 2.0 * std::floor(travel * 0.5);
                x = t < 1.0 ? t : 2.0 - t;
                break;
            }
            case epRandom: {
                // vai de uma posicao aleatoria para outra a cada ciclo, com transicao suave
                const auto idx = uint32_t(int64_t(std::floor(travel)));
                const float f = float(travel - std::floor(travel));
                const float a = 0.5f + 0.5f * hashBi(idx, seed), b = 0.5f + 0.5f * hashBi(idx + 1, seed);
                const float s = f * f * (3.0f - 2.0f * f);
                x = a + (b - a) * s;
                break;
            }
            default: break;
        }
        pos = x;
        if (curve == ecRandomSmooth) value = 0.5f + 0.5f * fbmNoise(travel * 4.0, seed + 77u, 2);
        else value = cd.eval(curve, float(x));
        value = clampv(value, 0.0f, 1.0f);
        return value;
    }
};

// ------------------------------------------------------------------ INFINITE MOTION
// Varios moduladores lentos por camada, cada um com velocidade propria (razoes irracionais entre si),
// para a atmosfera nunca repetir em ciclos curtos. Resultado reproduzivel pela semente (RANDOM SEED).
struct MotionOut { float pitchCents = 0, cutoffOct = 0, pan = 0, harmonic = 0, levelDb = 0, width = 0; };

struct InfiniteMotion {
    static constexpr double kRatios[6] = {1.0, 1.3247, 0.7549, 1.6180, 0.5698, 2.2361};
    double t = 0.0;   // "segundos de movimento" (ou compassos * fator, quando sincronizado)
    std::array<MotionOut, 4> layer{};
    float global = 0.0f;   // fonte "Motion" da matriz (-1..1)

    void reset() { t = 0.0; layer = {}; global = 0.0f; }
    void setTime(double tt) { t = tt; }
    void advance(double dt) { t += dt; }

    // amount 0..1; complexity 1..4; drift = escala do modo para afinacao; irregular 0..1 (modo ORGANIC)
    void compute(float amount, int complexity, uint32_t seed, float driftScale, float irregular) {
        const int oct = clampv(complexity, 1, 4);
        for (int l = 0; l < 4; ++l) {
            const double lr = 1.0 + 0.137 * double(l);   // camadas com velocidades diferentes
            auto ch = [&](int k) {
                const double rate = kRatios[k] * lr;
                const uint32_t sd = seed * 31u + uint32_t(l) * 977u + uint32_t(k) * 131u;
                const float smoothPart = std::sin(float(std::fmod(t * rate * 0.37 * 6.283185307 + double(sd % 628u) * 0.01, 6.283185307)));
                const float noisePart = fbmNoise(t * rate, sd, oct);
                return smoothPart * (1.0f - irregular) * 0.4f + noisePart * (0.6f + 0.4f * irregular);
            };
            auto& o = layer[size_t(l)];
            o.pitchCents = ch(0) * 14.0f * amount * driftScale;
            o.cutoffOct = ch(1) * 1.1f * amount;
            o.pan = ch(2) * 0.55f * amount;
            o.harmonic = ch(3) * 0.3f * amount;
            o.levelDb = ch(4) * 3.0f * amount;
            o.width = ch(5) * 0.3f * amount;
        }
        global = clampv(fbmNoise(t * 0.9, seed * 17u + 5u, oct) * 1.2f, -1.0f, 1.0f);
    }
};

}  // namespace atmos
