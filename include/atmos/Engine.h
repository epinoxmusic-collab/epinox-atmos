// EPINOX ATMOS - motor do instrumento (nucleo C++20 sem JUCE).
// Fluxo: MIDI -> vozes (4 camadas SYNTH/NOISE, filtro e envelope por camada) -> soma -> EQ do modo
//        -> filtro global -> DRIVE -> CHORUS -> DELAY -> REVERB -> STEREO -> volume -> protecao -> medidores.
// Taxa de controle: 16 amostras, contadas no relogio absoluto (o resultado nao depende do tamanho do bloco).
// Toda a memoria e reservada no prepare(). Nada aloca, trava ou le arquivo no processBlock().
#pragma once

#include <array>
#include <atomic>
#include <memory>
#include <vector>

#include "Dsp.h"
#include "Filter.h"
#include "Fx.h"
#include "Mod.h"
#include "Modes.h"
#include "Noise.h"
#include "Osc.h"
#include "Params.h"

namespace atmos {

inline constexpr int kCtl = 16;            // amostras por passo de controle
inline constexpr int kMaxVoices = 16;      // vozes que soam ao mesmo tempo (limite do ULTRA)
inline constexpr int kVoicePool = 24;      // vozes fisicas (sobra para as que estao sumindo depois de roubadas)
inline constexpr int kMaxUnison = 7;

struct MidiEvent { int pos; uint8_t status, d1, d2; };

struct Transport {
    double bpm = 120.0;
    bool playing = false;
    bool hasPpq = false;
    double ppq = 0.0;            // posicao (em tempos) no inicio do bloco
    double beatsPerBar = 4.0;
};

// valores para a interface (escritos pelo audio, lidos pelo visualizador; so atomicos)
struct VisData {
    std::atomic<float> rms{0}, peakL{0}, peakR{0}, low{0}, mid{0}, high{0}, evolution{0}, motion{0}, env{0}, correlation{1};
    std::array<std::atomic<float>, 4> layer{};
    std::atomic<int> voices{0};
    std::atomic<bool> clipped{false};
    std::atomic<float> lfo1{0}, lfo2{0};
    std::atomic<float> evoPos{0};                 // posicao na curva (0..1)
    std::array<std::atomic<float>, 4> motionLayer{};  // movimento de cada camada (-1..1), para o painel INFINITE MOTION
};

inline int qualityVoices(int q) { return q == 0 ? 8 : (q == 1 ? 12 : 16); }
inline int qualityUnison(int q) { return q == 0 ? 3 : (q == 1 ? 5 : 7); }

// ------------------------------------------------------------------ dados derivados a cada passo de controle
struct GlobalMods {
    // macros e modo ja combinados
    float cutoffOct = 0, harmonic = 0, attackScale = 1, detuneScale = 1, motionScale = 1, lfoScale = 1, modScale = 1, evoScale = 1;
    std::array<float, 4> layerDb{};
    float noiseDb = 0, dissonance = 0, octUp = 0, octDown = 0, vibratoCents = 0, autopan = 0, morph = 0;
    int unisonExtra = 0;
    float breathGain = 1.0f;
    float widthAdd = 0, reverbMixAdd = 0, reverbDecayMul = 1, reverbSizeAdd = 0, delayMixAdd = 0, chorusMixAdd = 0, shimmer = 0,
          lowShelfDb = 0;
    // evolution (global ou da voz mais nova)
    float evo = 0;       // 0..1 (ja com amount); 0 se desligado
    float evoC = 0;      // evolution centrado: o meio da curva = sem mudanca (-0.5..+0.5 com amount 100%)
    bool evoOn = false;
    float morphX = 0.5f, morphY = 0.5f;
};

// fontes globais da matriz (indices de kModSources)
enum ModSrc : int { msEnv1 = 0, msEnv2, msLfo1, msLfo2, msEvolution, msMotion, msRandom, msVelocity, msAftertouch, msModWheel, msKey,
                    msMDepth, msMEvolution, msMEmotion, msMDensity, msMMotion, msMSpace };
enum ModDst : int { mdVolume = 0, mdVolA, mdVolB, mdVolC, mdVolD, mdPan, mdPitch, mdCutoff, mdReso, mdHarmonic, mdNoise, mdXfade, mdWidth,
                    mdDrive, mdChorus, mdDelayMix, mdDelayFb, mdReverbMix, mdEvoAmount, mdMotionAmount, mdGlobalCutoff };

// ------------------------------------------------------------------ uma camada dentro de uma voz
struct LayerVoice {
    std::array<Osc, kMaxUnison> osc;
    std::array<Osc, 3> partner;          // intervalo dissonante, oitava acima, oitava abaixo
    std::array<float, kMaxUnison> uDetune{}, uRatio{}, uGL{}, uGR{}, uDriftSeed{};
    int unison = 1;
    CosmicNoise noise;
    NoiseControls nc;
    LayerFilter filter;
    Envelope env;
    bool gated = false;                  // a nota esta dentro do KEY/VELOCITY RANGE desta camada
    // valores de controle e rampas
    float hz = 220.0f, harmonic = 0.5f;
    float gain = 0.0f, gainTarget = 0.0f, gainStep = 0.0f;
    float panL = 1.0f, panR = 1.0f, panLt = 1.0f, panRt = 1.0f, panStepL = 0.0f, panStepR = 0.0f;
    float partnerLvl[3] = {0, 0, 0};
    float partnerHz[3] = {0, 0, 0};
    int engine = 0, wave = 2;
    float level = 0.0f;                  // nivel de saida medido (visualizador)
};

struct Voice {
    bool active = false, gate = false, killing = false, sustained = false;
    int note = -1;
    float vel = 0.8f;
    uint64_t age = 0;
    float pitch = 60.0f, pitchTarget = 60.0f;   // notas (com glide)
    Envelope env1, env2;
    float killGain = 1.0f;
    float swell = 1.0f;
    double timeOn = 0.0;
    EvolutionState evo;
    std::array<LayerVoice, kNumLayers> layer;
    float srcEnv1 = 0, srcEnv2 = 0;
    uint32_t seed = 1;
};

class Engine {
public:
    Engine() = default;

    void prepare(double sampleRate, int maxBlock) {
        sr = float(sampleRate);
        (void) waveTables();   // garante as tabelas fora da thread de audio
        maxBlockSize = std::max(1, maxBlock);
        for (auto& b : bus) b.assign(size_t(maxBlockSize) + kCtl, 0.0f);
        voices = std::make_unique<std::array<Voice, kVoicePool>>();
        chorus.prepare(sr);
        delay.prepare(sr);
        reverb.prepare(sr);
        reset();
    }

    void reset() {
        if (voices)
            for (auto& v : *voices) { v.active = false; v.gate = false; for (auto& l : v.layer) { l.env.kill(); l.filter.reset(); } }
        noteStackN = 0;
        heldKeys.fill(false);
        physicalHeld = 0;
        sustainPedal = false;
        absSample = 0;
        lfo[0] = Lfo{}; lfo[1] = Lfo{};
        lfo[1].seed = 23;
        globalEvo.restart();
        motion.reset();
        drive.reset(); chorus.reset(); delay.reset(); reverb.reset(); stereo.reset(); protect.reset();
        for (auto& f : modeEq) f.reset();
        globalFilter.reset();
        volSm.reset(dbToGain(params[P::msVolume]));
        volSm.setTime(0.05f, sr);
        fxFade = {0, 0, 0, 0};
        bend = 0.0f; modWheel = 0.0f; aftertouch = 0.0f;
        lastNoteHz = 0.0f;
        noteCounter = 0;
        eqKey = -1.0e9f;
    }

    // ---------------------------------------------------------------- interface com o plugin
    ParamValues params;                       // o plugin copia os valores aqui antes de cada bloco
    VisData vis;

    // curva do EVOLUTION: a interface escreve no buffer livre e troca o indice (sem trava)
    void setEvolutionCurve(const EvoCurveData& c) {
        const int w = 1 - curveRead.load(std::memory_order_acquire);
        curveBuf[size_t(w)] = c;
        curveBuf[size_t(w)].sanitize();
        curveRead.store(w, std::memory_order_release);
    }
    EvoCurveData evolutionCurve() const { return curveBuf[size_t(curveRead.load(std::memory_order_acquire))]; }

    void requestPanic() { panicReq.store(true); }
    void requestStop() { stopReq.store(true); }
    int activeVoices() const {
        int n = 0;
        if (voices) for (auto& v : *voices) n += (v.active && !v.killing) ? 1 : 0;
        return n;
    }
    float sampleRate() const { return sr; }

    // ---------------------------------------------------------------- audio
    void process(float* outL, float* outR, int n, const MidiEvent* ev, int numEv, const Transport& tr) {
        if (!voices || n <= 0) return;
        transport = tr;
        if (panicReq.exchange(false)) doPanic();
        if (stopReq.exchange(false)) doStop();
        // DRONE HOLD desligado: solta o que estava preso
        if (!params.b(P::vHold) && holdWasOn) releaseLatched();
        holdWasOn = params.b(P::vHold);

        int s = 0, ei = 0;
        while (s < n) {
            while (ei < numEv && ev[ei].pos <= s) handleMidi(ev[ei++]);
            if ((absSample % kCtl) == 0) controlTick(s, n);
            int end = std::min(n, s + int(kCtl - (absSample % kCtl)));
            if (ei < numEv && ev[ei].pos < end) end = std::max(s + 1, ev[ei].pos);
            renderSegment(outL + s, outR + s, s, end - s);
            absSample += uint64_t(end - s);
            s = end;
        }
        while (ei < numEv) handleMidi(ev[ei++]);
        updateMeters(outL, outR, n);
    }

private:
    float sr = 48000.0f;
    int maxBlockSize = 512;
    std::array<std::vector<float>, 4> bus;    // 0/1 = principal L/R, 2/3 = envio L/R (delay/reverb)
    std::unique_ptr<std::array<Voice, kVoicePool>> voices;
    Transport transport;
    uint64_t absSample = 0, ageCounter = 0;
    uint32_t noteCounter = 0;

    std::array<int, 32> noteStack{};
    int noteStackN = 0;
    std::array<bool, 128> heldKeys{};
    int physicalHeld = 0;
    bool sustainPedal = false, holdWasOn = false;
    float bend = 0.0f, modWheel = 0.0f, aftertouch = 0.0f, lastNoteHz = 0.0f;

    std::array<Lfo, 2> lfo;
    float lfoVal[2] = {0, 0};
    EvolutionState globalEvo;
    InfiniteMotion motion;
    float randomSmooth = 0.0f;
    double clock = 0.0;     // segundos desde o prepare
    GlobalMods gm;
    std::array<EvoCurveData, 2> curveBuf{};
    std::atomic<int> curveRead{0};
    EvoCurveData curve;     // copia local da curva (lida no passo de controle)
    std::atomic<bool> panicReq{false}, stopReq{false};

    // matriz: valores por destino (parte global)
    std::array<float, kNumModDests> modGlobal{};
    std::array<float, kNumModSources> srcGlobal{};

    // saida
    std::array<Biquad, 10> modeEq;  // por canal: lowcut(2 estagios), tilt baixo, tilt alto, presenca, ar, corpo, graves(DEPTH)... (5 x 2)
    std::array<Svf, 2> modeLowCut;
    float eqKey = -1.0e9f;
    LayerFilter globalFilter;
    Drive drive;
    Chorus chorus;
    Delay delay;
    Reverb reverb;
    StereoStage stereo;
    OutputProtect protect;
    Smoother volSm;
    std::array<float, 4> fxFade{};  // drive, chorus, delay, reverb (liga/desliga sem estalo e sem cortar cauda)
    // valores de FX deste passo
    float fxDrive = 0, fxChorus = 0, fxDelayMix = 0, fxDelayFb = 0, fxReverbMix = 0, fxWidth = 1, fxGlobalCut = 20000;
    OnePole meterLow[2], meterHigh[2];
    float corr = 1.0f;

    // ================================================================ MIDI e vozes
    void handleMidi(const MidiEvent& e) {
        const int type = e.status & 0xF0;
        if (type == 0x90 && e.d2 > 0) noteOn(e.d1 & 127, float(e.d2) / 127.0f);
        else if (type == 0x80 || (type == 0x90 && e.d2 == 0)) noteOff(e.d1 & 127);
        else if (type == 0xE0) {
            const int v = (int(e.d2) << 7) | int(e.d1);
            bend = float(v - 8192) / 8192.0f;
        } else if (type == 0xB0) {
            if (e.d1 == 1) modWheel = float(e.d2) / 127.0f;
            else if (e.d1 == 64) {
                const bool down = e.d2 >= 64;
                if (sustainPedal && !down) releaseSustained();
                sustainPedal = down;
            } else if (e.d1 == 120) doPanic();
            else if (e.d1 == 123) doStop();
        } else if (type == 0xD0) aftertouch = float(e.d1) / 127.0f;
    }

    int voiceMode() const { return params.i(P::vMode); }
    int quality() const { return clampv(params.i(P::vQuality), 0, 2); }
    int voiceLimit() const { return std::min(qualityVoices(quality()), clampv(params.i(P::vLimit), 1, kMaxVoices)); }

    void noteOn(int note, float vel) {
        const bool hold = params.b(P::vHold);
        if (hold && physicalHeld == 0) releaseLatched();   // DRONE HOLD: novo acorde substitui o anterior
        if (!heldKeys[size_t(note)]) { heldKeys[size_t(note)] = true; ++physicalHeld; }
        if (voiceMode() != 0) { monoNoteOn(note, vel); return; }
        // POLY: a mesma nota tocada de novo reaproveita a voz (sem empilhar)
        for (auto& v : *voices)
            if (v.active && !v.killing && v.note == note) { startVoice(v, note, vel, true); return; }
        Voice* slot = nullptr;
        if (activeVoices() >= voiceLimit()) stealOne();
        for (auto& v : *voices) if (!v.active) { slot = &v; break; }
        if (!slot) {   // todas as fisicas ocupadas: reaproveita a que ja estava sumindo
            uint64_t best = ~0ull;
            for (auto& v : *voices) if (v.killing && v.age < best) { best = v.age; slot = &v; }
            if (!slot) slot = &(*voices)[0];
        }
        startVoice(*slot, note, vel, false);
    }

    void stealOne() {
        Voice* victim = nullptr;
        float bestScore = 1.0e30f;
        for (auto& v : *voices) {
            if (!v.active || v.killing) continue;
            // prefere as soltas e mais baixas; depois as mais antigas
            const float score = (v.gate ? 1.0e6f : 0.0f) + v.layer[0].env.value * 1000.0f + float(v.age % 100000ull) * 0.001f;
            if (score < bestScore) { bestScore = score; victim = &v; }
        }
        if (victim) victim->killing = true;
    }

    void monoNoteOn(int note, float vel) {
        // pilha de notas (ultima tem prioridade)
        removeFromStack(note);
        if (noteStackN < int(noteStack.size())) noteStack[size_t(noteStackN++)] = note;
        Voice& v = (*voices)[0];
        for (size_t i = 1; i < voices->size(); ++i) if ((*voices)[i].active) (*voices)[i].killing = true;
        const bool legato = voiceMode() == 2 && v.active && v.gate && !v.killing;
        if (legato) {
            v.note = note;
            v.pitchTarget = float(note);
            v.vel = vel;
            return;
        }
        const bool wasActive = v.active && !v.killing;
        startVoice(v, note, vel, wasActive);
    }

    void removeFromStack(int note) {
        int w = 0;
        for (int i = 0; i < noteStackN; ++i) if (noteStack[size_t(i)] != note) noteStack[size_t(w++)] = noteStack[size_t(i)];
        noteStackN = w;
    }

    void noteOff(int note) {
        if (heldKeys[size_t(note)]) { heldKeys[size_t(note)] = false; --physicalHeld; }
        if (params.b(P::vHold)) return;   // DRONE HOLD: continua soando
        if (voiceMode() != 0) {
            removeFromStack(note);
            Voice& v = (*voices)[0];
            if (!v.active || v.note != note) return;
            if (noteStackN > 0) {   // volta para a nota ainda segurada
                const int back = noteStack[size_t(noteStackN - 1)];
                v.note = back;
                v.pitchTarget = float(back);
                return;
            }
            if (sustainPedal) { v.sustained = true; return; }
            releaseVoice(v);
            return;
        }
        for (auto& v : *voices)
            if (v.active && v.gate && v.note == note && !v.killing) {
                if (sustainPedal) v.sustained = true;
                else releaseVoice(v);
            }
    }

    void releaseSustained() {
        for (auto& v : *voices)
            if (v.active && v.sustained && !heldKeys[size_t(std::max(0, v.note))]) { v.sustained = false; releaseVoice(v); }
    }
    void releaseLatched() {
        for (auto& v : *voices) if (v.active && v.gate && !heldKeys[size_t(std::max(0, v.note))]) releaseVoice(v);
        noteStackN = 0;
    }
    void releaseVoice(Voice& v) {
        v.gate = false;
        v.sustained = false;
        v.env1.gate(false);
        v.env2.gate(false);
        for (auto& l : v.layer) l.env.gate(false);
    }
    void doStop() {
        for (auto& v : *voices) if (v.active) releaseVoice(v);
        noteStackN = 0;
    }
    void doPanic() {
        for (auto& v : *voices) if (v.active) { v.killing = true; v.gate = false; }
        noteStackN = 0;
        delay.reset(); reverb.reset(); chorus.reset();
        fxFade = {0, 0, 0, 0};
    }

    void layerEnvParams(const Voice&, int l, Envelope& e, const ModeProfile& mp) const {
        const float sc = params.lay(l, L::envScale);
        float a = params[P::e1A] * sc * mp.attackScale * gm.attackScale;
        float d = params[P::e1D] * sc;
        float s = params[P::e1S];
        float r = params[P::e1R] * sc * mp.releaseScale;
        if (mp.forceSustain) { s = 1.0f; r = std::max(r, mp.minRelease); }
        e.setParams(std::min(a, 60.0f), d, s, std::min(r, 120.0f), params.i(P::e1Curve) == 1, false);
    }

    void startVoice(Voice& v, int note, float vel, bool retrigger) {
        const ModeProfile& mp = modeProfile(params.i(P::mode));
        const bool wasActive = v.active && !v.killing;
        const float prevPitch = v.pitch;
        v.active = true;
        v.gate = true;
        v.killing = false;
        v.sustained = false;
        v.killGain = 1.0f;
        v.note = note;
        v.vel = vel;
        v.age = ++ageCounter;
        v.pitchTarget = float(note);
        const bool glide = voiceMode() != 0 && params[P::vGlide] > 0.0005f && (wasActive || lastNoteHz > 0.0f);
        v.pitch = glide ? (wasActive ? prevPitch : 12.0f * std::log2(std::max(lastNoteHz, 1.0f) / 440.0f) + 69.0f) : float(note);
        lastNoteHz = noteToHz(float(note));
        v.seed = uint32_t(params.i(P::moSeed)) * 7919u + (++noteCounter) * 104729u;
        Rng rng(v.seed);
        v.timeOn = clock;
        v.swell = 1.0f - mp.swell * 0.6f;
        const bool anyGated = [&] { for (auto& o : *voices) if (&o != &v && o.active && o.gate && !o.killing) return true; return false; }();
        // ENV 1 / ENV 2 (fontes da matriz)
        v.env1.setParams(params[P::e1A], params[P::e1D], params[P::e1S], params[P::e1R], params.i(P::e1Curve) == 1, false);
        v.env2.setParams(params[P::e2A], params[P::e2D], params[P::e2S], params[P::e2R], params.i(P::e2Curve) == 1, params.b(P::e2Loop));
        if (!retrigger) { v.env1.kill(); v.env2.kill(); }
        v.env1.gate(true);
        v.env2.gate(true);
        if (params.i(P::evoTrig) == etPerNote) v.evo.restart();
        // LFOs com RETRIGGER recomecam quando nao havia nota segurada
        if (!anyGated)
            for (int k = 0; k < 2; ++k)
                if (params.b(k == 0 ? P::l1Retrig : P::l2Retrig)) lfo[size_t(k)].retrigger(params[k == 0 ? P::l1Phase : P::l2Phase]);
        const int uCap = qualityUnison(quality());
        const int vel127 = int(std::lround(vel * 127.0f));
        for (int l = 0; l < kNumLayers; ++l) {
            auto& L = v.layer[size_t(l)];
            const bool inRange = note >= params.ilay(l, L::keyLo) && note <= params.ilay(l, L::keyHi) &&
                                 vel127 >= params.ilay(l, L::velLo) && vel127 <= params.ilay(l, L::velHi);
            L.engine = params.ilay(l, L::engine);
            L.wave = params.ilay(l, L::wave);
            L.unison = clampv(params.ilay(l, L::unison) + gm.unisonExtra, 1, uCap);
            const float startPh = params.lay(l, L::phase);
            const bool rnd = params.lay(l, L::randPhase) > 0.5f;
            const bool resetOsc = !retrigger || !wasActive;
            const int u = L.unison;
            for (int i = 0; i < u; ++i) {
                const float c = u == 1 ? 0.0f : float(i) / float(u - 1) * 2.0f - 1.0f;
                L.uDetune[size_t(i)] = c;
                L.uDriftSeed[size_t(i)] = float(rng.next() % 10000u);
                if (resetOsc) L.osc[size_t(i)].reset(startPh + (rnd ? rng.uni() : 0.0f), v.seed + uint32_t(i) * 17u + uint32_t(l) * 1013u);
            }
            if (resetOsc) {
                for (int k = 0; k < 3; ++k) L.partner[size_t(k)].reset(rng.uni(), v.seed + 555u + uint32_t(k) * 7u + uint32_t(l) * 31u);
                L.noise.reset(v.seed + uint32_t(l) * 7777u);
                L.filter.reset();
                L.gain = 0.0f;
            }
            layerEnvParams(v, l, L.env, mp);
            L.gated = inRange;
            if (!retrigger) L.env.kill();
            if (inRange) L.env.gate(true);
            else if (L.env.active()) L.env.gate(false);
        }
        voiceControl(v, mp, true);
    }

    // ================================================================ passo de controle (a cada 16 amostras)
    double ppqAt(int s) const { return transport.ppq + double(s) / double(sr) * transport.bpm / 60.0; }

    float modSource(int src, const Voice* v) const {
        switch (src) {
            case msEnv1: return v ? v->srcEnv1 : 0.0f;
            case msEnv2: return v ? v->srcEnv2 : 0.0f;
            case msVelocity: return v ? v->vel : 0.0f;
            case msKey: return v ? clampv((float(v->note) - 60.0f) / 60.0f, -1.0f, 1.0f) : 0.0f;
            case msEvolution:
                if (v && params.i(P::evoTrig) == etPerNote) return params.b(P::evoOn) ? v->evo.value * params[P::evoAmount] : 0.0f;
                return srcGlobal[size_t(msEvolution)];
            default: return srcGlobal[size_t(clampv(src, 0, kNumModSources - 1))];
        }
    }

    // soma da matriz para um destino (com fontes da voz, se houver)
    float modSum(int dst, const Voice* v) const {
        float sum = 0.0f;
        for (int k = 0; k < kMatrixSlots; ++k) {
            const int base = P::mx1On + k * 4;
            if (!params.b(base)) continue;
            if (params.i(base + 2) != dst) continue;
            sum += params[base + 3] * modSource(params.i(base + 1), v);
        }
        return clampv(sum * gm.modScale, -2.0f, 2.0f);
    }

    const Voice* newestVoice() const {
        const Voice* best = nullptr;
        for (auto& v : *voices) if (v.active && !v.killing && (!best || v.age > best->age)) best = &v;
        return best;
    }

    void controlTick(int s, int /*n*/) {
        const float dt = float(kCtl) / sr;
        clock += double(dt);
        curve = curveBuf[size_t(curveRead.load(std::memory_order_acquire))];
        const int modeIdx = params.i(P::mode);
        const ModeProfile& mp = modeProfile(modeIdx);
        const double bpm = std::max(20.0, transport.bpm);
        const bool syncedTransport = transport.playing && transport.hasPpq;
        const double ppq = ppqAt(s);

        // ---------------- macros (0.5 = neutro)
        const float mD = (params[P::mDepth] - 0.5f) * mp.wDepth, mE = (params[P::mEvolution] - 0.5f) * mp.wEvolution;
        const float mEm = (params[P::mEmotion] - 0.5f) * mp.wEmotion, mDn = (params[P::mDensity] - 0.5f) * mp.wDensity;
        const float mM = (params[P::mMotion] - 0.5f) * mp.wMotion, mS = (params[P::mSpace] - 0.5f) * mp.wSpace;
        GlobalMods g;
        g.cutoffOct = -0.9f * mD + 1.8f * mEm;
        g.harmonic = 0.45f * mEm + 0.2f * mDn;
        g.attackScale = std::exp2(mEm * 1.2f);
        g.layerDb = {3.0f * mD, -2.0f * mD + 2.0f * mDn, -2.0f * mD + 5.0f * mDn, -2.0f * mD + 5.0f * mDn};
        g.noiseDb = 8.0f * mDn;
        g.unisonExtra = int(std::lround(mDn * 4.0f));
        g.detuneScale = clampv(1.0f + 1.4f * mDn, 0.2f, 2.0f);
        g.dissonance = mp.dissonance * clampv(1.0f + 2.0f * mEm, 0.0f, 2.5f);
        g.octUp = mp.octaveUp * clampv(1.0f + 1.5f * mEm, 0.0f, 2.0f);
        g.octDown = mp.octaveDown * clampv(1.0f + 1.2f * mD, 0.0f, 2.0f);   // mais DEPTH = mais oitava de baixo
        g.shimmer = clampv(mp.shimmer + std::max(0.0f, mEm) * 0.8f, 0.0f, 1.0f);
        g.vibratoCents = std::max(0.0f, mEm) * 10.0f;
        g.motionScale = clampv(1.0f + 2.2f * mM, 0.0f, 2.5f) * mp.motionScale;
        g.lfoScale = clampv(1.0f + 2.0f * mM, 0.0f, 2.0f);
        g.autopan = std::max(0.0f, mM) * 0.9f;
        g.evoScale = clampv(1.0f + 2.0f * mE, 0.0f, 2.0f);
        g.modScale = clampv(1.0f + 1.2f * mE, 0.2f, 1.8f);
        g.morph = clampv(mp.layerMorph + 0.9f * mE * (mp.layerMorph > 0.0f ? 1.0f : 0.35f), 0.0f, 1.0f);
        g.widthAdd = mp.widthAdd + 0.35f * mD + 0.45f * mS;
        g.reverbMixAdd = 0.6f * mS;
        g.reverbDecayMul = std::exp2(1.8f * mS) * mp.reverbDecayScale;
        g.reverbSizeAdd = mp.reverbSizeAdd + 0.4f * mD;
        g.delayMixAdd = 0.4f * mS;
        g.chorusMixAdd = 0.5f * mDn;
        g.lowShelfDb = 5.0f * mD;
        srcGlobal[size_t(msMDepth)] = params[P::mDepth];
        srcGlobal[size_t(msMEvolution)] = params[P::mEvolution];
        srcGlobal[size_t(msMEmotion)] = params[P::mEmotion];
        srcGlobal[size_t(msMDensity)] = params[P::mDensity];
        srcGlobal[size_t(msMMotion)] = params[P::mMotion];
        srcGlobal[size_t(msMSpace)] = params[P::mSpace];
        srcGlobal[size_t(msModWheel)] = modWheel;
        srcGlobal[size_t(msAftertouch)] = aftertouch;

        // ---------------- LFOs
        for (int k = 0; k < 2; ++k) {
            const int b = k == 0 ? P::l1Shape : P::l2Shape;
            const bool sync = params.b(b + 1);
            const double hz = sync ? (bpm / 60.0) / lfoDivBeats(params.i(b + 3)) : double(params[b + 2]);
            const double ph = (sync && syncedTransport) ? ppq / lfoDivBeats(params.i(b + 3)) + double(params[b + 5]) : -1.0;
            lfoVal[k] = lfo[size_t(k)].advance(params.i(b), hz, dt, params[b + 4] * g.lfoScale, params[b + 7], params[b + 6], params[b + 8],
                                               params.b(b + 10), ph);
            srcGlobal[size_t(msLfo1 + k)] = lfoVal[k];
        }
        // ---------------- random smooth (fonte propria)
        randomSmooth = fbmNoise(clock * 0.35, uint32_t(params.i(P::moSeed)) * 13u + 3u, 2);
        srcGlobal[size_t(msRandom)] = randomSmooth;

        // ---------------- INFINITE MOTION
        {
            const double bars = double(1 << clampv(params.i(P::moBars), 0, 5)) * transport.beatsPerBar;
            if (params.b(P::moSync)) {
                if (syncedTransport) motion.setTime(ppq / bars * 4.0);
                else motion.advance(double(dt) * (bpm / 60.0) / bars * 4.0);
            } else motion.advance(double(dt) * double(params[P::moSpeed]) * 4.0);
            const float amt = clampv(params[P::moAmount] * g.motionScale + modSum(mdMotionAmount, nullptr), 0.0f, 2.0f);
            motion.compute(amt, params.i(P::moComplex), uint32_t(params.i(P::moSeed)), mp.driftScale, mp.irregular);
            srcGlobal[size_t(msMotion)] = motion.global;
            for (int l = 0; l < 4; ++l)
                vis.motionLayer[size_t(l)].store(clampv(motion.layer[size_t(l)].cutoffOct / 1.1f, -1.0f, 1.0f), std::memory_order_relaxed);
        }

        // ---------------- EVOLUTION (global)
        g.evoOn = params.b(P::evoOn);
        {
            const int trig = params.i(P::evoTrig);
            const double cycSec = params.b(P::evoSync) ? double(1 << clampv(params.i(P::evoBars), 0, 6)) * transport.beatsPerBar * 60.0 / bpm
                                                        : double(params[P::evoTime]);
            const double cycles = double(dt) / std::max(0.05, cycSec);
            double ppqCycles = -1.0;
            if (trig == etTransport && syncedTransport) {
                const double beats = cycSec * bpm / 60.0;
                ppqCycles = ppq / std::max(0.01, beats);
            }
            if (trig != etPerNote) globalEvo.advance(curve, params.i(P::evoCurve), params.i(P::evoPlay), cycles, ppqCycles,
                                                     uint32_t(params.i(P::moSeed)) + 9u);
            for (auto& v : *voices)
                if (v.active && trig == etPerNote)
                    v.evo.advance(curve, params.i(P::evoCurve), params.i(P::evoPlay), cycles, -1.0, v.seed);
            const Voice* nv = newestVoice();
            const float raw = trig == etPerNote ? (nv ? nv->evo.value : 0.0f) : globalEvo.value;
            vis.evoPos.store(float(trig == etPerNote ? (nv ? nv->evo.pos : 0.0) : globalEvo.pos), std::memory_order_relaxed);
            srcGlobal[size_t(msEvolution)] = g.evoOn ? raw * params[P::evoAmount] : 0.0f;
        }
        // amount do evolution pela matriz (destino "Evolution Amount")
        const Voice* nv = newestVoice();
        const float evoAmt = clampv((params[P::evoAmount] + modSum(mdEvoAmount, nv)) * g.evoScale, 0.0f, 2.0f);
        g.evo = g.evoOn ? srcGlobal[size_t(msEvolution)] / std::max(params[P::evoAmount], 1.0e-4f) * evoAmt : 0.0f;
        if (!g.evoOn) g.evo = 0.0f;
        g.evoC = g.evoOn ? g.evo - 0.5f * evoAmt : 0.0f;

        // ---------------- respiracao e troca de camadas (modos)
        if (mp.breath > 0.0f) {
            const double bt = clock * double(mp.breathRate) * (0.7 + 0.6 * double(params[P::mMotion]));
            const float ph = float(bt - std::floor(bt));
            const float shape = ph < 0.42f ? std::sin(ph / 0.42f * kPiF * 0.5f) : std::pow(1.0f - (ph - 0.42f) / 0.58f, 1.4f);
            const float irr = 0.5f + 0.5f * valueNoise(clock * 0.21, 4242u);
            g.breathGain = 1.0f - mp.breath * 0.55f * (1.0f - shape) * (0.6f + 0.4f * irr);
        }
        {
            const double t = clock * double(mp.morphRate > 0.0f ? mp.morphRate : 0.03f);
            const float evoShift = g.evoOn ? (g.evo - 0.5f) * mp.evoMorph : 0.0f;
            g.morphX = clampv(0.5f + 0.5f * std::sin(float(std::fmod(t, 1.0)) * kTwoPiF) + evoShift + 0.5f * modSum(mdXfade, nv), 0.0f, 1.0f);
            g.morphY = clampv(0.5f + 0.5f * std::cos(float(std::fmod(t * 0.77, 1.0)) * kTwoPiF) + evoShift + 0.5f * modSum(mdXfade, nv), 0.0f, 1.0f);
        }
        gm = g;

        // ---------------- vozes
        for (auto& v : *voices) if (v.active) voiceControl(v, mp, false);

        // ---------------- FX e saida
        const float e = g.evoC;
        fxDrive = clampv(params[P::drAmount] + modSum(mdDrive, nv), 0.0f, 1.0f);
        fxChorus = clampv(params[P::chMix] + g.chorusMixAdd + modSum(mdChorus, nv), 0.0f, 1.0f);
        fxDelayMix = clampv(params[P::dlMix] + g.delayMixAdd + modSum(mdDelayMix, nv), 0.0f, 1.0f);
        fxDelayFb = clampv(params[P::dlFb] + 0.5f * modSum(mdDelayFb, nv), 0.0f, 0.95f);
        fxReverbMix = clampv(params[P::rvMix] + g.reverbMixAdd + e * mp.evoReverb * 2.0f + modSum(mdReverbMix, nv), 0.0f, 1.0f);
        // modo, macros e evolution multiplicam a largura escolhida (largura 0 continua mono)
        fxWidth = clampv(params[P::stWidth] * (1.0f + g.widthAdd + e * mp.evoWidth * 2.0f + modSum(mdWidth, nv)), 0.0f, 2.0f);
        fxGlobalCut = params[P::gfCutoff] * std::exp2(5.0f * modSum(mdGlobalCutoff, nv));
        gm.shimmer = clampv(g.shimmer + e * mp.evoShimmer * 2.0f, 0.0f, 1.0f);
        updateOutputEq(mp, g);
        // FX liga/desliga com rampa de 30 ms (sem estalo); desligado depois da rampa = nao processa
        {
            const bool fxOn[4] = {params.b(P::drOn), params.b(P::chOn), params.b(P::dlOn), params.b(P::rvOn)};
            const float step = float(kCtl) / (0.03f * sr);
            for (int k = 0; k < 4; ++k) fxFade[size_t(k)] = clampv(fxFade[size_t(k)] + (fxOn[k] ? step : -step), 0.0f, 1.0f);
        }
        globalFilter.set(params.i(P::gfType), fxGlobalCut, params[P::gfReso], 0.0f, sr);

        vis.evolution.store(g.evoOn ? clampv(g.evo, 0.0f, 1.0f) : 0.0f, std::memory_order_relaxed);
        vis.motion.store(motion.global, std::memory_order_relaxed);
        vis.lfo1.store(lfoVal[0], std::memory_order_relaxed);
        vis.lfo2.store(lfoVal[1], std::memory_order_relaxed);
    }

    void updateOutputEq(const ModeProfile& mp, const GlobalMods& g) {
        const float key = mp.tiltDb * 3.1f + mp.lowCutHz * 0.7f + mp.presenceDb * 5.3f + mp.airDb * 7.9f + mp.lowMidDb * 11.3f + g.lowShelfDb * 13.7f;
        if (std::fabs(key - eqKey) < 1.0e-4f) return;
        eqKey = key;
        for (int c = 0; c < 2; ++c) {
            modeLowCut[size_t(c)].set(mp.lowCutHz, 0.707f, sr);
            modeEq[size_t(c * 5 + 0)].setLowShelf(1200.0f, -0.5f * mp.tiltDb, sr);
            modeEq[size_t(c * 5 + 1)].setHighShelf(1200.0f, 0.5f * mp.tiltDb, sr);
            modeEq[size_t(c * 5 + 2)].setPeak(2800.0f, 0.8f, mp.presenceDb, sr);
            modeEq[size_t(c * 5 + 3)].setHighShelf(9000.0f, mp.airDb, sr);
            modeEq[size_t(c * 5 + 4)].setPeak(300.0f, 0.7f, mp.lowMidDb + g.lowShelfDb, sr);
        }
    }

    void voiceControl(Voice& v, const ModeProfile& mp, bool first) {
        const float dt = float(kCtl) / sr;
        if (!first) {
            v.srcEnv1 = v.env1.tickN(sr, kCtl);
            v.srcEnv2 = v.env2.tickN(sr, kCtl);
        }
        // glide
        const float glide = params[P::vGlide];
        if (glide > 0.0005f && voiceMode() != 0) v.pitch += (v.pitchTarget - v.pitch) * (1.0f - std::exp(-dt / (glide * 0.35f)));
        else v.pitch = v.pitchTarget;
        // CINEMATIC: crescimento lento depois do ataque
        if (mp.swell > 0.0f) {
            const float tSwell = params[P::e1A] * 3.0f + 5.0f;
            v.swell = std::min(1.0f, v.swell + dt / tSwell * mp.swell * 0.6f);
        } else v.swell = 1.0f;
        const float vibrato = gm.vibratoCents > 0.0f ? gm.vibratoCents * std::sin(float(std::fmod(clock * 4.7, 1.0)) * kTwoPiF) : 0.0f;
        const float pitchMod = 12.0f * modSum(mdPitch, &v) + bend * float(params.i(P::vBend)) + params[P::msTune] / 100.0f + vibrato / 100.0f;
        const float cutMod = modSum(mdCutoff, &v), resMod = modSum(mdReso, &v), harmMod = modSum(mdHarmonic, &v);
        const float panMod = modSum(mdPan, &v);
        const float volAll = 24.0f * modSum(mdVolume, &v), noiseMod = 24.0f * modSum(mdNoise, &v);
        const bool anySolo = params.lay(0, L::solo) > 0.5f || params.lay(1, L::solo) > 0.5f || params.lay(2, L::solo) > 0.5f ||
                             params.lay(3, L::solo) > 0.5f;
        const float e = gm.evoC;   // -0.5 .. +0.5 com amount 100% (0 = desligado ou meio da curva)
        const float evoAmt = 1.0f;
        bool anyActive = false;
        for (int l = 0; l < kNumLayers; ++l) {
            auto& L = v.layer[size_t(l)];
            if (!first) layerEnvParams(v, l, L.env, mp);
            const auto& mo = motion.layer[size_t(l)];
            const int eng = params.ilay(l, L::engine);
            if (eng != L.engine) { L.engine = eng; L.noise.reset(v.seed + uint32_t(l) * 7777u); }
            L.wave = params.ilay(l, L::wave);
            const float note = v.pitch + 12.0f * float(params.ilay(l, L::oct)) + float(params.ilay(l, L::semi)) + params.lay(l, L::fine) / 100.0f +
                               pitchMod + mo.pitchCents / 100.0f;
            L.hz = noteToHz(note);
            // harmonico
            L.harmonic = clampv(params.lay(l, L::harmonic) + mo.harmonic + gm.harmonic + harmMod + e * evoAmt * mp.evoHarmonic * 2.0f, 0.0f, 1.0f);
            // filtro
            const float keyOct = params.lay(l, L::keyTrack) * (v.pitch - 60.0f) / 12.0f;
            const float oct = params.lay(l, L::fEnv) * v.srcEnv2 * 5.0f + keyOct + params.lay(l, L::fVel) * (v.vel - 0.6f) * 3.0f + mo.cutoffOct +
                              gm.cutoffOct + 5.0f * cutMod + e * evoAmt * mp.evoCutoffOct * 2.0f;
            const float cut = clampv(params.lay(l, L::cutoff) * std::exp2(oct), 20.0f, 0.45f * sr);
            L.filter.set(params.ilay(l, L::fType), cut, clampv(params.lay(l, L::reso) + resMod, 0.0f, 1.0f), params.lay(l, L::fDrive), sr);
            // nivel
            const bool on = params.lay(l, L::on) > 0.5f && params.lay(l, L::mute) < 0.5f && (!anySolo || params.lay(l, L::solo) > 0.5f);
            float db = mo.levelDb + gm.layerDb[size_t(l)] + volAll + 24.0f * modSum(mdVolA + l, &v) + e * evoAmt * mp.evoLevelDb * 2.0f;
            if (eng == 1) db += gm.noiseDb + noiseMod + e * evoAmt * mp.evoNoiseDb * 2.0f;
            const float lv = params.lay(l, L::level);
            float gain = on ? lv * lv * dbToGain(clampv(db, -60.0f, 18.0f)) : 0.0f;
            // EVOLVING (e "Layer Crossfade"): A <-> C e B <-> D
            if (gm.morph > 0.0f) {
                const float x = (l == 0 || l == 2) ? gm.morphX : gm.morphY;
                const float w = (l < 2) ? (1.0f - x) : x;
                gain *= 1.0f - gm.morph + gm.morph * std::sqrt(clampv(w * 2.0f, 0.0f, 1.0f));
            }
            gain *= gm.breathGain * v.swell * (0.45f + 0.55f * v.vel) * v.killGain;
            L.gainTarget = gain;
            L.gainStep = (L.gainTarget - L.gain) / float(kCtl);
            if (first) { L.gain = 0.0f; L.gainStep = L.gainTarget / float(kCtl); }
            // pan da camada (constante de potencia)
            const float autopan = gm.autopan * std::sin(float(std::fmod(clock * (0.05 + 0.017 * l), 1.0)) * kTwoPiF + float(l) * 1.7f);
            const float pan = clampv(params.lay(l, L::pan) + mo.pan + panMod + autopan, -1.0f, 1.0f);
            const float ang = (pan + 1.0f) * 0.25f * kPiF;
            L.panLt = std::cos(ang) * 1.41421356f;
            L.panRt = std::sin(ang) * 1.41421356f;
            if (first) { L.panL = L.panLt; L.panR = L.panRt; }
            L.panStepL = (L.panLt - L.panL) / float(kCtl);
            L.panStepR = (L.panRt - L.panR) / float(kCtl);
            // unison
            const float width = clampv(params.lay(l, L::width) + mo.width, 0.0f, 1.0f);
            const float detCents = params.lay(l, L::detune) * 38.0f * gm.detuneScale;
            const float drift = params.lay(l, L::drift);
            for (int i = 0; i < L.unison; ++i) {
                const float c = L.uDetune[size_t(i)];
                const float dr = drift > 0.0f ? drift * 9.0f * valueNoise(clock * 0.45 + double(L.uDriftSeed[size_t(i)]), v.seed + uint32_t(i)) : 0.0f;
                L.uRatio[size_t(i)] = std::exp2((c * detCents + dr) / 1200.0f);
                const float pa = (clampv(c * width, -1.0f, 1.0f) + 1.0f) * 0.25f * kPiF;
                const float ug = 1.41421356f / std::sqrt(float(L.unison));
                L.uGL[size_t(i)] = std::cos(pa) * ug;
                L.uGR[size_t(i)] = std::sin(pa) * ug;
            }
            // parceiros do SYNTH (intervalo, oitavas)
            L.partnerLvl[0] = gm.dissonance;
            L.partnerLvl[1] = gm.octUp;
            L.partnerLvl[2] = gm.octDown;
            L.partnerHz[0] = L.hz * std::exp2(mp.dissInterval / 12.0f);
            L.partnerHz[1] = L.hz * 2.0f;
            L.partnerHz[2] = L.hz * 0.5f;
            // ruido
            L.nc.type = params.ilay(l, L::nType);
            L.nc.color = params.lay(l, L::nColor);
            L.nc.density = params.lay(l, L::nDensity);
            L.nc.movement = clampv(params.lay(l, L::nMove) * (0.6f + 0.4f * gm.motionScale), 0.0f, 1.0f);
            L.nc.reso = params.lay(l, L::nReso);
            L.nc.random = clampv(params.lay(l, L::nRandom) + mp.irregular * 0.5f, 0.0f, 1.0f);
            L.nc.texture = params.lay(l, L::nTexture);
            L.nc.spread = width;
            if (L.env.active()) anyActive = true;
        }
        if (v.killing) {
            v.killGain -= float(kCtl) / (0.004f * sr);
            if (v.killGain <= 0.0f) { v.active = false; v.killing = false; for (auto& L : v.layer) L.env.kill(); return; }
        }
        if (!first && !anyActive && !v.gate) { v.active = false; }
    }

    // ================================================================ render
    void renderSegment(float* outL, float* outR, int /*off*/, int m) {
        float* bl = bus[0].data();
        float* br = bus[1].data();
        float* sl = bus[2].data();
        float* sr2 = bus[3].data();
        std::fill(bl, bl + m, 0.0f); std::fill(br, br + m, 0.0f);
        std::fill(sl, sl + m, 0.0f); std::fill(sr2, sr2 + m, 0.0f);
        const float headroom = 0.32f;
        std::array<float, 4> layerPeak{};
        for (auto& v : *voices) {
            if (!v.active) continue;
            for (int l = 0; l < kNumLayers; ++l) {
                auto& L = v.layer[size_t(l)];
                if (!L.env.active() && L.gain < 1.0e-6f) continue;
                const float send = params.lay(l, L::send);
                float pk = 0.0f;
                for (int i = 0; i < m; ++i) {
                    float yl = 0.0f, yr = 0.0f;
                    if (L.engine == 0) {
                        for (int u = 0; u < L.unison; ++u) {
                            const float y = L.osc[size_t(u)].tick(L.wave, L.hz * L.uRatio[size_t(u)], sr, L.harmonic);
                            yl += y * L.uGL[size_t(u)];
                            yr += y * L.uGR[size_t(u)];
                        }
                        for (int k = 0; k < 3; ++k) {
                            if (L.partnerLvl[k] < 0.001f) continue;
                            const float y = L.partner[size_t(k)].tick(L.wave, L.partnerHz[k], sr, L.harmonic) * L.partnerLvl[k];
                            yl += y; yr += y;
                        }
                    } else {
                        L.noise.tick(L.nc, sr, yl, yr);
                    }
                    L.filter.process(yl, yr);
                    const float a = L.env.tick(sr) * L.gain;
                    L.gain = std::max(0.0f, L.gain + L.gainStep);
                    L.panL += L.panStepL; L.panR += L.panStepR;
                    const float ol = yl * a * L.panL * headroom, orr = yr * a * L.panR * headroom;
                    bl[i] += ol; br[i] += orr;
                    sl[i] += ol * send; sr2[i] += orr * send;
                    pk = std::max(pk, std::fabs(ol) + std::fabs(orr));
                }
                L.level = pk;
                layerPeak[size_t(l)] = std::max(layerPeak[size_t(l)], pk);
            }
        }
        for (int l = 0; l < 4; ++l) {
            const float prev = vis.layer[size_t(l)].load(std::memory_order_relaxed);
            vis.layer[size_t(l)].store(std::max(layerPeak[size_t(l)], prev * 0.995f), std::memory_order_relaxed);
        }

        // EQ do modo + filtro global (no principal e no envio)
        for (int i = 0; i < m; ++i) {
            float L = bl[i], R = br[i];
            L = modeLowCut[0].hp(L); R = modeLowCut[1].hp(R);
            for (int k = 0; k < 5; ++k) { L = modeEq[size_t(k)].process(L); R = modeEq[size_t(5 + k)].process(R); }
            bl[i] = L; br[i] = R;
        }
        if (params.i(P::gfType) != fOff)
            for (int i = 0; i < m; ++i) { float L = bl[i], R = br[i]; globalFilter.process(L, R); bl[i] = L; br[i] = R; }

        // FX (a rampa de liga/desliga e calculada no passo de controle)
        if (fxFade[0] > 0.0f) drive.process(bl, br, m, params.i(P::drType), fxDrive, params[P::drTone], params[P::drMix] * fxFade[0], sr);
        if (fxFade[1] > 0.0f) chorus.process(bl, br, m, params[P::chRate], params[P::chDepth], params[P::chFb], params[P::chStereo], fxChorus * fxFade[1], sr);
        // delay e reverb recebem o ENVIO das camadas (FX SEND)
        float wl[kCtl], wr[kCtl];
        std::fill(wl, wl + m, 0.0f); std::fill(wr, wr + m, 0.0f);
        {
            const bool sync = params.b(P::dlSync);
            const float tSec = sync ? float(delayDivBeats(params.i(P::dlDiv)) * 60.0 / std::max(20.0, transport.bpm)) : params[P::dlTime] * 0.001f;
            float in2l[kCtl], in2r[kCtl];
            if (fxFade[2] > 0.0f) {
                delay.process(wl, wr, sl, sr2, m, params.i(P::dlType), tSec, fxDelayFb, params[P::dlLowCut], params[P::dlHighCut], params[P::dlMod],
                              1.0f, sr);
                const float g = fxDelayMix * fxFade[2];
                for (int i = 0; i < m; ++i) { wl[i] *= g; wr[i] *= g; bl[i] += wl[i]; br[i] += wr[i]; }
            }
            if (fxFade[3] > 0.0f) {
                // o reverb tambem recebe as repeticoes do delay (Delay -> Reverb)
                for (int i = 0; i < m; ++i) { in2l[i] = sl[i] + wl[i] * 0.6f; in2r[i] = sr2[i] + wr[i] * 0.6f; }
                float rl[kCtl], rr[kCtl];
                std::fill(rl, rl + m, 0.0f); std::fill(rr, rr + m, 0.0f);
                reverb.process(rl, rr, in2l, in2r, m, params.i(P::rvType), clampv(params[P::rvSize] + gm.reverbSizeAdd, 0.0f, 1.0f),
                               clampv(params[P::rvDecay] * gm.reverbDecayMul, 0.3f, 90.0f), params[P::rvPreDelay], params[P::rvDamp], params[P::rvDiff],
                               params[P::rvLowCut], params[P::rvHighCut], 1.0f, gm.shimmer);
                const float g = fxReverbMix * fxFade[3];
                for (int i = 0; i < m; ++i) { bl[i] += rl[i] * g; br[i] += rr[i] * g; }
            }
        }
        float c = 1.0f;
        stereo.process(bl, br, m, fxWidth, params.b(P::stLowMono), params[P::stLowFreq], sr, c);
        corr = c;
        const float vol = dbToGain(params[P::msVolume]);
        for (int i = 0; i < m; ++i) {
            const float g = volSm.process(params[P::msVolume] <= -59.9f ? 0.0f : vol);
            bl[i] *= g; br[i] *= g;
        }
        protect.process(bl, br, m, params.b(P::msProtect), sr);
        for (int i = 0; i < m; ++i) { outL[i] = bl[i]; outR[i] = br[i]; }
    }

    void updateMeters(const float* l, const float* r, int n) {
        double acc = 0.0;
        float pl = 0.0f, pr = 0.0f, lo = 0.0f, hi = 0.0f;
        meterLow[0].setCutoff(250.0f, sr);
        meterHigh[0].setCutoff(3000.0f, sr);
        for (int i = 0; i < n; ++i) {
            const float m = 0.5f * (l[i] + r[i]);
            acc += double(m) * m;
            pl = std::max(pl, std::fabs(l[i]));
            pr = std::max(pr, std::fabs(r[i]));
            const float a = meterLow[0].lp(m);
            const float b = m - meterHigh[0].lp(m);
            lo = std::max(lo, std::fabs(a));
            hi = std::max(hi, std::fabs(b));
        }
        const float rms = float(std::sqrt(acc / double(std::max(1, n))));
        auto decay = [](std::atomic<float>& a, float v, float k) { const float p = a.load(std::memory_order_relaxed); a.store(std::max(v, p * k), std::memory_order_relaxed); };
        decay(vis.rms, rms, 0.9f);
        decay(vis.peakL, pl, 0.92f);
        decay(vis.peakR, pr, 0.92f);
        decay(vis.low, lo, 0.9f);
        decay(vis.high, hi, 0.9f);
        vis.mid.store(rms, std::memory_order_relaxed);
        vis.correlation.store(corr, std::memory_order_relaxed);
        vis.voices.store(activeVoices(), std::memory_order_relaxed);
        if (protect.clipped) { vis.clipped.store(true, std::memory_order_relaxed); protect.clipped = false; }
        float env = 0.0f;
        for (auto& v : *voices) if (v.active) env = std::max(env, v.srcEnv1);
        vis.env.store(env, std::memory_order_relaxed);
    }
};

}  // namespace atmos
