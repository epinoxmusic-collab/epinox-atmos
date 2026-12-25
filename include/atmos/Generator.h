// EPINOX ATMOS - ATMOS GENERATOR: cria atmosferas novas com um clique, por regras de sound design (sem IA nem internet).
// Respeita faixas seguras (nivel, ressonancia, realimentacao, brilho, unison), as travas (preservar camadas/efeitos/altura,
// parametros travados) e, se pedido, a tonalidade. Depois mede o som e ajusta o MASTER VOLUME para -20 dBFS.
#pragma once

#include <memory>
#include <vector>

#include "Engine.h"

namespace atmos {

inline constexpr const char* kGenCategories = "Emotional|Dark|Cinematic|Organic|Cosmic|Deep|Ethereal|Tension|Experimental|Background Atmos";
inline constexpr int kNumGenCategories = 10;

struct GenRequest {
    int category = 0;
    uint32_t seed = 1;
    float variation = 1.0f;    // 0 = quase nada muda, 1 = atmosfera totalmente nova
    float complexity = 0.5f;   // camadas, modulacoes, motores avancados
    float intensity = 0.5f;    // brilho, densidade, drive, tensao
    bool tonality = false;     // respeita TONALITY (tom e escala atuais)
    bool preserveLayers = false, preserveEffects = false, preservePitch = false;
    std::vector<bool> locked;  // por indice de parametro (travado = nao muda)
};

// mede o nivel RMS (dBFS) de um acorde de 4 notas (entre 4 e 6 s: depois de ataques longos)
inline float measureLevelDb(const ParamValues& pv, const EvoCurveData& curve, double sr = 48000.0) {
    auto e = std::make_unique<Engine>();
    e->prepare(sr, 512);
    e->params = pv;
    e->setEvolutionCurve(curve);
    std::vector<float> l(512), r(512);
    Transport tr;
    double acc = 0;
    long cnt = 0;
    const int blocks = int(6.0 * sr / 512);
    for (int b = 0; b < blocks; ++b) {
        MidiEvent ev[4];
        int n = 0;
        if (b == 0) { const int notes[4] = {48, 55, 60, 63}; for (int k = 0; k < 4; ++k) ev[n++] = {0, 0x90, uint8_t(notes[k]), 100}; }
        e->process(l.data(), r.data(), 512, ev, n, tr);
        if (b * 512 > int(4.0 * sr)) for (int k = 0; k < 512; ++k) { acc += 0.5 * (double(l[size_t(k)]) * l[size_t(k)] + double(r[size_t(k)]) * r[size_t(k)]); ++cnt; }
    }
    return float(10.0 * std::log10(acc / double(std::max(1L, cnt)) + 1e-20));
}

struct GenResult { ParamValues params; EvoCurveData curve; float levelDb = 0; };

// limites de seguranca (nada agressivo, nada instavel): usados pelo gerador e pelo RANDOM
inline void applySafetyLimits(ParamValues& out) {
    for (int l = 0; l < kNumLayers; ++l) {
        const int b = layerBase(l);
        out[b + L::reso] = std::min(out[b + L::reso], 0.55f);
        out[b + L::cutoff] = std::min(out[b + L::cutoff], 12000.0f);
        out[b + L::level] = std::min(out[b + L::level], 0.95f);
        out[b + L::unison] = std::min(out[b + L::unison], 5.0f);
        out[b + L::fDrive] = std::min(out[b + L::fDrive], 0.4f);
    }
    out[P::dlFb] = std::min(out[P::dlFb], 0.65f);
    out[P::ptFeedback] = std::min(out[P::ptFeedback], 0.5f);
    out[P::chFb] = std::min(out[P::chFb], 0.5f);
    out[P::drAmount] = std::min(out[P::drAmount], 0.55f);
    out[P::gfReso] = std::min(out[P::gfReso], 0.5f);
    if (out.i(P::rvType) == rvInfinite) out[P::rvMix] = std::min(out[P::rvMix], 0.5f);
}

// mede e ajusta o MASTER VOLUME para -20 dBFS (ate 3 passadas por causa da protecao de saida); devolve o nivel final
inline float fitLevel(ParamValues& out, const EvoCurveData& curve, const std::vector<bool>& locked, bool preserveLayers) {
    for (int pass = 0; pass < 3; ++pass) {
        const float db = measureLevelDb(out, curve);
        if (db < -90.0f || std::fabs(db + 20.0f) < 0.75f) break;   // sem som, ou ja no alvo
        const float want = out[P::msVolume] + (-20.0f - db);
        out[P::msVolume] = clampv(want, -30.0f, 6.0f);
        // se o volume geral chegou no maximo, sobe as camadas (sem passar de 100%)
        if (want > 6.0f && !preserveLayers)
            for (int l = 0; l < kNumLayers; ++l) {
                const int pi = layerBase(l) + L::level;
                if (pi < int(locked.size()) && locked[size_t(pi)]) continue;
                out[pi] = std::min(1.0f, out[pi] * dbToGain(0.5f * (want - 6.0f)));
            }
    }
    return measureLevelDb(out, curve);
}

inline GenResult generateAtmos(const ParamValues& current, const EvoCurveData& currentCurve, const GenRequest& rq) {
    Rng rng(rq.seed * 2654435761u + uint32_t(rq.category) * 97u + 11u);
    ParamValues t = current;   // alvo
    auto uni = [&](float a, float b) { return a + (b - a) * rng.uni(); };
    auto pick = [&](std::initializer_list<int> v) { return *(v.begin() + int(rng.next() % uint32_t(v.size()))); };
    auto chance = [&](float p) { return rng.uni() < p; };
    const int cat = clampv(rq.category, 0, kNumGenCategories - 1);
    const float I = clampv(rq.intensity, 0.0f, 1.0f), C = clampv(rq.complexity, 0.0f, 1.0f);

    // ---------------- perfil da categoria: modo, motores, timbres, faixas
    struct Profile { std::initializer_list<int> modes, engines, waves, tables, noises, samples, reverbs; float cutLo, cutHi, attLo, attHi, relLo, relHi, space, dark; };
    static const Profile prof[kNumGenCategories] = {
        {{mEthereal, mAtmos, mCinematic}, {0, 2, 0, 4}, {wHarmonic, wSuperSaw, wTriangle, wSpectral}, {0, 7, 6}, {nOrganicAir, nCosmic, nBreathing}, {2, 8, 6}, {rvShimmer, rvWarm, rvCosmic},
         1500, 5000, 1.5f, 4.0f, 4, 9, 0.7f, 0.0f},
        {{mDark, mDrone, mAtmos}, {0, 1, 2, 3}, {wSaw, wSuperSaw, wPulse, wHarmonic}, {1, 4, 9}, {nDeepSpace, nIndustrial, nMetallic, nBrown}, {4, 8, 6}, {rvDark, rvCinematic},
         350, 1500, 2.0f, 6.0f, 5, 12, 0.6f, 1.0f},
        {{mCinematic, mEvolving, mDark}, {0, 2, 0, 1}, {wSuperSaw, wSaw, wHarmonic}, {6, 0, 2}, {nStellarWind, nDeepSpace, nCosmic}, {8, 2, 6}, {rvCinematic, rvCosmic, rvWarm},
         900, 4000, 2.0f, 6.0f, 5, 12, 0.75f, 0.3f},
        {{mOrganic, mAtmos, mGranular}, {1, 0, 3, 4}, {wTriangle, wSpectral, wSine}, {3, 5}, {nOrganicAir, nBreathing, nOceanic, nStellarWind}, {3, 5, 7}, {rvWarm, rvCosmic},
         1200, 4500, 1.0f, 3.5f, 3, 7, 0.55f, 0.1f},
        {{mAtmos, mGranular, mEvolving}, {2, 3, 1, 0}, {wSpectral, wHarmonic, wSuperSaw}, {2, 7, 9}, {nCosmic, nAlien, nStellarWind}, {1, 6, 2}, {rvCosmic, rvShimmer, rvInfinite},
         1500, 7000, 1.5f, 5.0f, 5, 12, 0.8f, 0.2f},
        {{mAtmos, mDrone, mDark}, {0, 1, 2}, {wSine, wTriangle, wHarmonic, wSaw}, {0, 1}, {nDeepSpace, nBrown, nPink}, {8, 6}, {rvDark, rvWarm},
         300, 1400, 2.0f, 5.0f, 5, 10, 0.55f, 0.6f},
        {{mEthereal, mGranular, mAtmos}, {0, 2, 3}, {wHarmonic, wSine, wTriangle}, {7, 5, 0}, {nOrganicAir, nCosmic}, {1, 2, 6}, {rvShimmer, rvInfinite, rvCosmic},
         2500, 8000, 3.0f, 6.0f, 6, 12, 0.8f, 0.0f},
        {{mDark, mCinematic, mEvolving}, {0, 1, 2}, {wSaw, wSuperSaw, wPulse}, {1, 4, 6}, {nIndustrial, nMetallic, nStellarWind}, {4, 8}, {rvCinematic, rvDark},
         600, 2500, 1.0f, 4.0f, 4, 9, 0.6f, 0.7f},
        {{mEvolving, mGranular, mOrganic, mDark}, {3, 2, 1, 4, 0}, {wNoiseWave, wSpectral, wPulse}, {9, 4, 3}, {nAlien, nElectrical, nMetallic, nAnalogDust}, {4, 7, 3}, {rvInfinite, rvCosmic, rvDark},
         500, 6000, 0.5f, 5.0f, 3, 10, 0.65f, 0.4f},
        {{mAtmos, mDrone}, {0, 1, 2}, {wSine, wTriangle, wHarmonic}, {0, 3}, {nPink, nOrganicAir, nCosmic}, {8, 2}, {rvWarm, rvCosmic},
         700, 2200, 2.0f, 5.0f, 4, 9, 0.6f, 0.3f},
    };
    const Profile& pf = prof[cat];
    t[P::mode] = float(pick(pf.modes));

    // ---------------- camadas
    const int nLayers = clampv(1 + int(std::lround(C * 3.0f + uni(-0.4f, 0.4f))), 1, 4);
    if (!rq.preserveLayers) {
        for (int l = 0; l < kNumLayers; ++l) {
            const int b = layerBase(l);
            t[b + L::on] = l < nLayers ? 1.0f : 0.0f;
            t[b + L::solo] = 0; t[b + L::mute] = 0;
            int eng = pick(pf.engines);
            if (l == 1 && chance(0.6f)) eng = 1;   // a camada B costuma ser textura (ruido)
            if (l == 0 && eng == 1) eng = pick({0, 2});   // a camada A (FOUNDATION) sempre tem altura definida
            if (C < 0.3f && eng == 3) eng = 0;
            t[b + L::engine] = float(eng);
            t[b + L::wave] = float(pick(pf.waves));
            t[b + L::wtTable] = float(pick(pf.tables));
            t[b + L::wtPos] = uni(0.1f, 0.8f);
            t[b + L::wtDrift] = uni(0.1f, 0.5f);
            t[b + L::wtStereo] = uni(0.1f, 0.5f);
            t[b + L::nType] = float(pick(pf.noises));
            t[b + L::nColor] = uni(-0.6f, 0.4f) - 0.3f * pf.dark;
            t[b + L::nMove] = uni(0.2f, 0.7f);
            t[b + L::nDensity] = uni(0.2f, 0.8f);
            t[b + L::nReso] = uni(0.1f, 0.5f);
            t[b + L::smpSrc] = float(pick(pf.samples));
            t[b + L::grSize] = uni(80.0f, 700.0f);
            t[b + L::grDensity] = uni(8.0f, 50.0f) * (0.6f + 0.8f * I);
            t[b + L::grPos] = uni(0.1f, 0.7f);
            t[b + L::grScan] = uni(-0.1f, 0.25f);
            t[b + L::grPosRand] = uni(0.05f, 0.4f);
            t[b + L::grSpread] = uni(0.4f, 1.0f);
            t[b + L::grReverse] = cat == 8 ? uni(0.2f, 0.7f) : uni(0.0f, 0.2f);
            t[b + L::harmonic] = clampv(uni(0.2f, 0.7f) + 0.3f * (I - 0.5f) - 0.2f * pf.dark, 0.0f, 1.0f);
            t[b + L::unison] = float(clampv(int(uni(1.0f, 4.0f + 2.0f * C)), 1, 5));
            t[b + L::detune] = uni(0.08f, 0.35f);
            t[b + L::drift] = uni(0.1f, 0.6f);
            t[b + L::width] = uni(0.5f, 1.0f);
            t[b + L::fType] = float(pick({fLp12, fLp24, fLp24, fLadder, fBp, fFormant}));
            t[b + L::cutoff] = std::exp(uni(std::log(pf.cutLo), std::log(pf.cutHi))) * std::exp2(0.8f * (I - 0.5f));
            t[b + L::reso] = uni(0.05f, 0.45f);
            t[b + L::keyTrack] = uni(0.2f, 0.6f);
            t[b + L::fEnv] = uni(-0.1f, 0.4f);
            t[b + L::level] = l == 0 ? uni(0.75f, 0.95f) : uni(0.35f, 0.75f);
            t[b + L::pan] = l == 0 ? 0.0f : uni(-0.4f, 0.4f);
            t[b + L::envScale] = uni(0.8f, 2.0f);
            t[b + L::send] = uni(0.6f, 1.0f);
            if (!rq.preservePitch) {
                t[b + L::oct] = float(l == 0 ? pick({0, 0, -1}) : pick({0, 1, -1, 0}));
                t[b + L::semi] = float(pick({0, 0, 0, 7, 12 - 12, 5}));
                t[b + L::fine] = 0.0f;
            }
        }
    }
    // ---------------- envelopes, macros, movimento, evolution
    t[P::e1A] = uni(pf.attLo, pf.attHi); t[P::e1D] = uni(2.0f, 6.0f); t[P::e1S] = uni(0.7f, 0.95f); t[P::e1R] = uni(pf.relLo, pf.relHi);
    t[P::e2A] = uni(1.0f, 8.0f); t[P::e2D] = uni(3.0f, 10.0f); t[P::e2S] = uni(0.3f, 0.8f); t[P::e2R] = uni(3.0f, 10.0f);
    t[P::mDepth] = uni(0.4f, 0.85f); t[P::mEvolution] = uni(0.35f, 0.75f); t[P::mEmotion] = uni(0.35f, 0.8f);
    t[P::mDensity] = clampv(0.35f + 0.4f * I + uni(-0.1f, 0.1f), 0.0f, 1.0f); t[P::mMotion] = uni(0.3f, 0.7f); t[P::mSpace] = uni(0.45f, 0.85f);
    t[P::moAmount] = uni(0.2f, 0.6f); t[P::moSpeed] = uni(0.03f, 0.2f); t[P::moComplex] = float(int(uni(1.0f, 4.0f)));
    t[P::moSeed] = float(rng.next() % 10000u);
    t[P::evoOn] = chance(0.3f + 0.6f * C) ? 1.0f : 0.0f;
    t[P::evoTime] = uni(6.0f, 40.0f); t[P::evoCurve] = float(pick({ecSCurve, ecLinear, ecRandomSmooth, ecSCurve}));
    t[P::evoAmount] = uni(0.4f, 0.8f); t[P::evoPlay] = float(pick({epLoop, epPingPong, epLoop}));
    t[P::l1Shape] = float(pick({lSlowDrift, lSmoothRandom, lSine})); t[P::l1Rate] = uni(0.03f, 0.3f); t[P::l1Depth] = uni(0.2f, 0.6f); t[P::l1Fade] = uni(0.0f, 5.0f);
    // matriz: 0 a 4 roteamentos com fontes e destinos seguros
    for (int k = 0; k < kMatrixSlots; ++k) { t[P::mx1On + 4 * k] = 0.0f; t[P::mx1Amt + 4 * k] = 0.0f; }
    const int nMods = int(std::lround(C * 4.0f));
    for (int k = 0; k < nMods; ++k) {
        t[P::mx1On + 4 * k] = 1.0f;
        t[P::mx1Src + 4 * k] = float(pick({msLfo1, msEnv2, msMotion, msRandom, msEvolution}));
        t[P::mx1Dst + 4 * k] = float(pick({mdCutoff, mdHarmonic, mdPan, mdWtPos, mdGrainPos, mdWidth}));
        t[P::mx1Amt + 4 * k] = uni(-0.4f, 0.5f);
    }
    // ---------------- efeitos e motores globais
    if (!rq.preserveEffects) {
        t[P::rvOn] = 1.0f; t[P::rvType] = float(pick(pf.reverbs)); t[P::rvMix] = clampv(pf.space + uni(-0.15f, 0.1f), 0.2f, 0.85f);
        t[P::rvDecay] = uni(5.0f, 14.0f); t[P::rvSize] = uni(0.55f, 0.9f); t[P::rvDamp] = uni(0.3f, 0.6f) + 0.2f * pf.dark;
        t[P::dlOn] = chance(0.6f) ? 1.0f : 0.0f; t[P::dlType] = float(pick({dlPingPong, dlDiffuse, dlAnalog, dlTape}));
        t[P::dlDiv] = float(pick({5, 7, 8, 9})); t[P::dlMix] = uni(0.12f, 0.32f); t[P::dlFb] = uni(0.3f, 0.6f);
        t[P::chOn] = chance(0.5f) ? 1.0f : 0.0f; t[P::chMix] = uni(0.15f, 0.4f);
        t[P::drOn] = chance(0.25f + 0.5f * I) ? 1.0f : 0.0f; t[P::drAmount] = uni(0.08f, 0.25f + 0.3f * I);
        t[P::ptOn] = chance(0.15f + 0.6f * C) ? 1.0f : 0.0f; t[P::ptMode] = float(int(rng.next() % 8u)); t[P::ptMix] = uni(0.2f, 0.5f);
        t[P::ptFeedback] = uni(0.0f, 0.4f);
        t[P::spOn] = chance(0.1f + 0.5f * C) ? 1.0f : 0.0f; t[P::spMorph] = uni(0.2f, 0.6f); t[P::spTone] = uni(0.35f, 0.65f); t[P::spBlur] = uni(0.0f, 0.6f);
        t[P::spEmph] = uni(0.0f, 0.5f);
    }
    t[P::tnOn] = (cat == 7 || (cat == 2 && chance(0.5f))) ? 1.0f : 0.0f;
    t[P::tnMode] = float(cat == 7 ? pick({1, 2, 4}) : 3);
    t[P::tnAmount] = uni(0.4f, 0.8f) * (0.5f + I);
    // ---------------- tonalidade: intervalos dentro da escala atual
    if (rq.tonality && !rq.preservePitch) {
        t[P::toOn] = 1.0f;
        t[P::toRoot] = current[P::toRoot];
        t[P::toScale] = current[P::toScale];
        t[P::toIntervals] = float(pick({0, 2, 3, 4, 5}));
        t[P::toOctaves] = float(pick({0, 0, 1}));
    }

    // ---------------- variacao, travas e preservacao
    auto isEffect = [](int i) {
        return (i >= P::drOn && i <= P::rvMix) || (i >= P::ptOn && i <= P::ptFeedback) || (i >= P::spOn && i <= P::spIsolate);
    };
    auto isPitch = [](int i) {
        if (i >= P::toOn && i <= P::toKeyTrack) return true;
        if (i == P::msTune || i == P::vBend) return true;
        if (i >= P::numGlobal) { const int lp = (i - P::numGlobal) % L::count; return lp == L::oct || lp == L::semi || lp == L::fine; }
        return false;
    };
    GenResult res;
    ParamValues& out = res.params;
    out = current;
    for (int i = 0; i < kNumParams; ++i) {
        if (i < int(rq.locked.size()) && rq.locked[size_t(i)]) continue;
        if (rq.preserveLayers && i >= P::numGlobal) continue;
        if (rq.preserveEffects && isEffect(i)) continue;
        if (rq.preservePitch && isPitch(i)) continue;
        // configuracoes do usuario (qualidade, vozes, saida) nunca mudam
        if (i == P::msVolume || i == P::msProtect || i == P::msTune || i == P::vQuality || i == P::vLimit || i == P::vMode || i == P::vHold ||
            i == P::vGlide || i == P::vBend || i == P::stLowMono)
            continue;
        if (spec(i).type == PType::Float) out[i] = current[i] + (t[i] - current[i]) * clampv(rq.variation, 0.0f, 1.0f);
        else if (rng.uni() < rq.variation) out[i] = t[i];
        out[i] = clampToSpec(i, out[i]);
    }
    applySafetyLimits(out);
    // ---------------- curva do EVOLUTION
    res.curve = currentCurve;
    if (rq.variation >= 0.5f && !(rq.locked.size() > size_t(P::evoCurve) && rq.locked[size_t(P::evoCurve)])) {
        EvoCurveData c;
        c.n = 3 + int(rng.next() % 4u);
        for (int i = 0; i < c.n; ++i) c.pts[size_t(i)] = {float(i) / float(c.n - 1), uni(0.05f, 0.95f), 0.0f};
        c.pts[0].y = uni(0.0f, 0.3f);
        c.pts[size_t(c.n - 1)].y = c.pts[0].y;   // volta suavemente ao estado inicial
        c.sanitize();
        res.curve = c;
    }
    res.levelDb = fitLevel(out, res.curve, rq.locked, rq.preserveLayers);
    return res;
}

// ================================================================== RANDOM por secao (v1.1)
// Sorteia so as secoes marcadas; o resto fica travado. amount: 0 = nada muda, 1 = valores totalmente novos.
enum RandomSection : unsigned {
    rsLayers = 1u << 0,     // osciladores, motores, filtros das camadas ligadas
    rsMod = 1u << 1,        // LFO 1/2, matriz, LFO das camadas
    rsEnv = 1u << 2,        // ENV 1/2, tempo do envelope de cada camada
    rsFx = 1u << 3,         // DRIVE, CHORUS, DELAY, REVERB, filtro global
    rsMotion = 1u << 4,     // EVOLUTION e INFINITE MOTION
    rsMacros = 1u << 5,     // os 6 macros
    rsAdvanced = 1u << 6,   // PARTICLE, SPECTRAL, TENSION
};
inline constexpr int kNumRandomSections = 7;
inline constexpr const char* kRandomSectionNames = "LAYERS|MOD|ENV|FX|MOTION|MACROS|ADVANCED";

inline unsigned randomSectionOf(int i) {
    if (i >= P::numGlobal) {
        const int p = (i - P::numGlobal) % L::count;
        switch (p) {
            case L::on: case L::solo: case L::mute: case L::level: case L::keyLo: case L::keyHi: case L::velLo: case L::velHi: return 0;
            case L::envScale: return rsEnv;
            case L::lfShape: case L::lfRate: case L::lfDepth: case L::lfDest: return rsMod;
            default: return rsLayers;
        }
    }
    if (i >= P::mDepth && i <= P::mSpace) return rsMacros;
    if (i >= P::e1A && i <= P::e2Loop) return rsEnv;
    if ((i >= P::l1Shape && i <= P::l2Bipolar) || (i >= P::mx1On && i <= P::mx8Amt) || i == P::l1Voice || i == P::l2Voice) return rsMod;
    if (i >= P::evoOn && i <= P::moBars) return rsMotion;
    if ((i >= P::drOn && i <= P::rvMix) || (i >= P::gfType && i <= P::gfReso)) return rsFx;
    if ((i >= P::ptOn && i <= P::ptFeedback) || (i >= P::spOn && i <= P::spIsolate) || (i >= P::tnOn && i <= P::tnMovement)) return rsAdvanced;
    return 0;   // modo, vozes, saida, tonalidade, mix fit, MPE, morph: nunca sorteados
}

inline GenResult randomizeSections(const ParamValues& current, const EvoCurveData& currentCurve, unsigned sections, uint32_t seed, float amount) {
    Rng rng(seed * 2246822519u + sections * 3266489917u + 7u);
    GenResult res;
    ParamValues out = current;
    amount = clampv(amount, 0.0f, 1.0f);
    if (amount <= 0.0f) { res.params = out; res.curve = currentCurve; res.levelDb = measureLevelDb(out, currentCurve); return res; }
    for (int i = 0; i < kNumParams; ++i) {
        const unsigned sec = randomSectionOf(i);
        if (!(sec & sections)) continue;
        if (i >= P::numGlobal && current[layerBase((i - P::numGlobal) / L::count) + L::on] < 0.5f) continue;   // so camadas ligadas
        const auto& sp = spec(i);
        float target = current[i];
        if (sp.type == PType::Float) {
            const float u = rng.uni();
            if (sp.skewCentre > 0.0f && sp.min > 0.0f && sp.max / sp.min >= 10.0f) target = std::exp(std::log(sp.min) + (std::log(sp.max) - std::log(sp.min)) * u);
            else target = sp.min + (sp.max - sp.min) * u;
            out[i] = current[i] + (target - current[i]) * amount;
        } else {
            if (rng.uni() >= amount) continue;
            if (sp.type == PType::Bool) target = rng.uni() < 0.55f ? 1.0f : 0.0f;
            else target = std::floor(sp.min + (sp.max - sp.min + 1.0f) * rng.uni());
            out[i] = target;
        }
        out[i] = clampToSpec(i, out[i]);
    }
    // escolhas que nao fazem sentido no sorteio
    for (int l = 0; l < kNumLayers; ++l) {
        const int b = layerBase(l);
        if (out.i(b + L::smpSrc) == 0 && current.i(b + L::smpSrc) != 0) out[b + L::smpSrc] = current[b + L::smpSrc] > 0.5f ? current[b + L::smpSrc] : 1.0f;   // amostra do usuario so se ja estava
        if (out.i(b + L::wtTable) == kNumBuiltinTables && current.i(b + L::wtTable) != kNumBuiltinTables) out[b + L::wtTable] = current[b + L::wtTable];
        if (l == 0 && out.i(b + L::engine) == 1 && current.i(b + L::engine) != 1) out[b + L::engine] = current[b + L::engine];   // camada A nao vira so ruido
        if ((sections & rsEnv) && out[b + L::envScale] != current[b + L::envScale]) out[b + L::envScale] = clampv(out[b + L::envScale], 0.5f, 2.0f);
    }
    if (sections & rsEnv) {   // envelopes de atmosfera: nada de ataque/release secos demais nem de 60 s
        out[P::e1A] = clampv(out[P::e1A], 0.05f, 12.0f);
        out[P::e1R] = clampv(out[P::e1R], 0.8f, 20.0f);
        out[P::e1S] = std::max(out[P::e1S], 0.4f);
    }
    if (sections & rsMod)
        for (int k = 0; k < kMatrixSlots; ++k) {
            const int b = P::mx1On + k * 4;
            const int src = out.i(b + 1);
            if (src == msAftertouch || src == msModWheel || src == msPressure || src == msSlide) out[b + 1] = float(msLfo1 + int(rng.next() % 2u));   // fontes que dependem do controlador
            out[b + 3] = clampv(out[b + 3], -0.6f, 0.6f);
        }
    {   // limites de seguranca so no que foi sorteado (o que estava travado fica exatamente igual)
        ParamValues safe = out;
        applySafetyLimits(safe);
        for (int i = 0; i < kNumParams; ++i) if (randomSectionOf(i) & sections) out[i] = safe[i];
    }
    res.curve = currentCurve;
    if ((sections & rsMotion) && amount >= 0.5f) {
        EvoCurveData c;
        c.n = 3 + int(rng.next() % 4u);
        for (int i = 0; i < c.n; ++i) c.pts[size_t(i)] = {float(i) / float(c.n - 1), 0.05f + 0.9f * rng.uni(), 0.0f};
        c.pts[size_t(c.n - 1)].y = c.pts[0].y;
        c.sanitize();
        res.curve = c;
    }
    std::vector<bool> locked(size_t(kNumParams), false);
    if (amount <= 0.0f) { res.params = out; res.levelDb = measureLevelDb(out, res.curve); return res; }
    res.levelDb = fitLevel(out, res.curve, locked, !(sections & rsLayers));
    res.params = out;
    return res;
}

}  // namespace atmos
