// EPINOX ATMOS - testes do nucleo (sem JUCE). Rode: ctest --test-dir build-core
#include <chrono>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "atmos/Engine.h"
#include "atmos/Presets.h"

using namespace atmos;

static int g_checks = 0, g_fail = 0;
#define CHECK(cond, msg)                                                   \
    do {                                                                   \
        ++g_checks;                                                        \
        if (!(cond)) { ++g_fail; std::printf("FALHOU: %s  (%s:%d)\n", msg, __FILE__, __LINE__); } \
    } while (0)

struct Out { std::vector<float> l, r; };
struct Ev { double t; uint8_t st, d1, d2; };

static std::unique_ptr<Engine> makeEngine(double sr = 48000.0, int block = 512) {
    auto e = std::make_unique<Engine>();
    e->prepare(sr, block);
    return e;
}

// renderiza `sec` segundos com eventos em tempos absolutos (segundos)
static Out render(Engine& e, double sec, std::vector<Ev> evs, int block = 512, Transport tr = {}, double startSec = 0.0) {
    const float sr = e.sampleRate();
    const long total = long(sec * sr);
    Out o;
    o.l.resize(size_t(total));
    o.r.resize(size_t(total));
    std::vector<MidiEvent> me;
    long done = 0;
    const long start = long(startSec * sr);
    while (done < total) {
        const int n = int(std::min<long>(block, total - done));
        me.clear();
        for (auto& ev : evs) {
            const long at = long(ev.t * sr) - start;
            if (at >= done && at < done + n) me.push_back({int(at - done), ev.st, ev.d1, ev.d2});
        }
        Transport t = tr;
        t.ppq = tr.ppq + double(done) / sr * tr.bpm / 60.0;
        e.process(o.l.data() + done, o.r.data() + done, n, me.data(), int(me.size()), t);
        done += n;
    }
    return o;
}

static double rms(const std::vector<float>& v, double a, double b, float sr) {
    const size_t i0 = size_t(a * sr), i1 = std::min(v.size(), size_t(b * sr));
    double acc = 0.0;
    for (size_t i = i0; i < i1; ++i) acc += double(v[i]) * v[i];
    return i1 > i0 ? std::sqrt(acc / double(i1 - i0)) : 0.0;
}
static float peak(const Out& o) {
    float p = 0.0f;
    for (size_t i = 0; i < o.l.size(); ++i) p = std::max(p, std::max(std::fabs(o.l[i]), std::fabs(o.r[i])));
    return p;
}
static bool finite(const Out& o) {
    for (size_t i = 0; i < o.l.size(); ++i) if (!std::isfinite(o.l[i]) || !std::isfinite(o.r[i])) return false;
    return true;
}
static Ev on(double t, int n, int v = 100) { return {t, 0x90, uint8_t(n), uint8_t(v)}; }
static Ev off(double t, int n) { return {t, 0x80, uint8_t(n), 0}; }

// frequencia por cruzamentos de zero (subindo) com interpolacao
static double zcFreq(const std::vector<float>& v, double a, double b, float sr) {
    const size_t i0 = size_t(a * sr), i1 = size_t(b * sr);
    double first = -1, last = -1;
    int count = 0;
    for (size_t i = i0 + 1; i < i1; ++i)
        if (v[i - 1] < 0.0f && v[i] >= 0.0f) {
            const double t = double(i - 1) + double(-v[i - 1]) / double(v[i] - v[i - 1]);
            if (first < 0) first = t; else ++count;
            last = t;
        }
    return count > 0 ? double(count) / ((last - first) / sr) : 0.0;
}

// energia em bandas (DFT grosseira por Goertzel)
static double goertzel(const std::vector<float>& v, double a, double b, double hz, float sr) {
    const size_t i0 = size_t(a * sr), i1 = size_t(b * sr);
    const double w = 2.0 * kPi * hz / sr;
    double re = 0, im = 0;
    for (size_t i = i0; i < i1; ++i) { re += v[i] * std::cos(w * double(i)); im += v[i] * std::sin(w * double(i)); }
    return 2.0 * std::sqrt(re * re + im * im) / double(i1 - i0);
}
static std::vector<double> spectrumBands(const std::vector<float>& v, double a, double b, float sr) {
    std::vector<double> bands;
    for (double hz = 60; hz < 16000; hz *= 1.26) {
        double acc = 0;
        for (int k = 0; k < 3; ++k) acc += goertzel(v, a, b, hz * (1.0 + 0.07 * k), sr);
        bands.push_back(20.0 * std::log10(acc + 1e-9));
    }
    return bands;
}
static double spectralDistance(const std::vector<double>& x, const std::vector<double>& y) {
    double mx = 0, my = 0;
    for (size_t i = 0; i < x.size(); ++i) { mx += x[i]; my += y[i]; }
    mx /= double(x.size()); my /= double(y.size());
    double d = 0;
    for (size_t i = 0; i < x.size(); ++i) d += std::fabs((x[i] - mx) - (y[i] - my));
    return d / double(x.size());
}

// configuracao simples de teste: so a camada A, seno puro, sem filtro, sem movimento
static void pureSine(Engine& e) {
    e.params.reset();
    const int a = layerBase(0);
    e.params[a + L::wave] = wSine;
    e.params[a + L::unison] = 1;
    e.params[a + L::drift] = 0;
    e.params[a + L::fType] = fOff;
    e.params[a + L::randPhase] = 0;
    e.params[P::moAmount] = 0;
    e.params[P::e1A] = 0.01f;
    e.params[P::e1R] = 0.05f;
    e.params[P::e1S] = 1.0f;
    e.params[P::stLowMono] = 0;
}

int main() {
    const float SR = 48000.0f;
    auto t0 = std::chrono::steady_clock::now();

    // ---------------------------------------------------------------- tabela de parametros
    {
        std::set<std::string> ids;
        bool okDef = true;
        for (int i = 0; i < kNumParams; ++i) {
            ids.insert(paramId(i).s);
            const auto& s = spec(i);
            if (!(s.def >= s.min && s.def <= s.max)) okDef = false;
        }
        CHECK(int(ids.size()) == kNumParams, "IDs de parametro unicos");
        CHECK(okDef, "padrao de cada parametro dentro do intervalo");
        CHECK(findParam("a_cutoff") == layerBase(0) + L::cutoff, "ID de camada encontrado");
        CHECK(findParam("d_ntexture") == layerBase(3) + L::nTexture, "ultimo parametro de camada encontrado");
        CHECK(findParam("ms_protect") == P::msProtect, "ID global encontrado");
        std::printf("   parametros: %d\n", kNumParams);
    }

    // ---------------------------------------------------------------- comeca em silencio, nota soa, solta e para
    {
        auto e = makeEngine();
        auto o = render(*e, 0.5, {});
        CHECK(peak(o) == 0.0f, "inicia em silencio sem nota");
        auto e2 = makeEngine();
        auto o2 = render(*e2, 8.0, {on(0.1, 60), off(3.0, 60)});
        CHECK(finite(o2), "saida finita");
        CHECK(rms(o2.l, 1.5, 2.5, SR) > 0.005, "nota MIDI gera audio");
        CHECK(rms(o2.l, 1.5, 2.5, SR) > 0.0 && rms(o2.r, 1.5, 2.5, SR) > 0.0, "audio estereo");
        CHECK(rms(o2.l, 7.5, 8.0, SR) < 1.0e-4, "release termina (sem nota presa)");
        CHECK(e2->activeVoices() == 0, "voz liberada depois do release");
    }

    // ---------------------------------------------------------------- afinacao
    {
        auto e = makeEngine();
        pureSine(*e);
        auto o = render(*e, 1.5, {on(0.0, 69)});
        const double f = zcFreq(o.l, 0.5, 1.4, SR);
        std::printf("   A4 = %.3f Hz\n", f);
        CHECK(std::fabs(f - 440.0) < 0.3, "A4 = 440 Hz");
        auto e2 = makeEngine(); pureSine(*e2);
        e2->params[layerBase(0) + L::oct] = 1;
        e2->params[layerBase(0) + L::semi] = 7;
        e2->params[layerBase(0) + L::fine] = 50;
        auto o2 = render(*e2, 1.5, {on(0.0, 57)});   // A3 +1 oct +7 st +50 ct = E5 + 50 ct
        const double expect = 440.0 * std::exp2((76.5 - 69.0) / 12.0);
        const double f2 = zcFreq(o2.l, 0.5, 1.4, SR);
        std::printf("   oct/semi/fine: %.2f (esperado %.2f)\n", f2, expect);
        CHECK(std::fabs(f2 / expect - 1.0) < 0.001, "OCTAVE, SEMITONE e FINE TUNE");
        auto e3 = makeEngine(); pureSine(*e3);
        e3->params[P::msTune] = -100;
        auto o3 = render(*e3, 1.5, {on(0.0, 69)});
        CHECK(std::fabs(zcFreq(o3.l, 0.5, 1.4, SR) / (440.0 * std::exp2(-1.0 / 12.0)) - 1.0) < 0.001, "MASTER TUNE");
        auto e4 = makeEngine(); pureSine(*e4);
        auto o4 = render(*e4, 1.5, {on(0.0, 69), {0.2, 0xE0, 0x7F, 0x7F}});
        CHECK(std::fabs(zcFreq(o4.l, 0.6, 1.4, SR) / (440.0 * std::exp2(2.0 * (8191.0 / 8192.0) / 12.0)) - 1.0) < 0.002, "PITCH BEND +2 st");
        // 44.1 / 96 / 192 kHz
        for (double r : {44100.0, 96000.0, 192000.0}) {
            auto er = makeEngine(r, 256); pureSine(*er);
            auto orr = render(*er, 1.0, {on(0.0, 69)}, 256);
            CHECK(std::fabs(zcFreq(orr.l, 0.4, 0.95, float(r)) - 440.0) < 0.4, "afinacao em outras taxas de amostragem");
        }
    }

    // ---------------------------------------------------------------- aliasing (serra aguda)
    {
        auto e = makeEngine();
        pureSine(*e);
        e->params[layerBase(0) + L::wave] = wSaw;
        e->params[layerBase(0) + L::harmonic] = 1.0f;
        auto o = render(*e, 1.0, {on(0.0, 100)});   // ~2637 Hz
        const double f0 = 440.0 * std::exp2((100.0 - 69.0) / 12.0);
        double harm = 0, inharm = 0;
        for (int k = 1; k * f0 < 23000; ++k) harm += goertzel(o.l, 0.3, 0.9, k * f0, SR);
        for (int k = 1; k * f0 < 23000; ++k) inharm += goertzel(o.l, 0.3, 0.9, (k + 0.5) * f0, SR);
        std::printf("   serra 2.6 kHz: harmonicos %.4f, entre harmonicos %.5f\n", harm, inharm);
        CHECK(inharm < 0.03 * harm, "serra PolyBLEP: aliasing baixo");
        // tabelas aditivas nao passam de Nyquist
        e->params[layerBase(0) + L::wave] = wHarmonic;
        auto e2 = makeEngine(); pureSine(*e2);
        e2->params[layerBase(0) + L::wave] = wHarmonic;
        e2->params[layerBase(0) + L::harmonic] = 1.0f;
        auto o2 = render(*e2, 1.0, {on(0.0, 108)});
        double h2 = 0, i2 = 0;
        const double f1 = 440.0 * std::exp2((108.0 - 69.0) / 12.0);
        for (int k = 1; k * f1 < 23500; ++k) h2 += goertzel(o2.l, 0.3, 0.9, k * f1, SR);
        for (int k = 1; k * f1 < 23500; ++k) i2 += goertzel(o2.l, 0.3, 0.9, (k + 0.5) * f1, SR);
        CHECK(i2 < 0.03 * h2, "Harmonic Wave: sem harmonicos acima de Nyquist");
    }

    // ---------------------------------------------------------------- todas as formas de onda e ruidos soam e sao diferentes
    {
        std::vector<std::vector<double>> specs;
        for (int w = 0; w < kNumWaves; ++w) {
            auto e = makeEngine(); pureSine(*e);
            e->params[layerBase(0) + L::wave] = float(w);
            e->params[layerBase(0) + L::harmonic] = 0.7f;
            auto o = render(*e, 1.0, {on(0.0, 48)});
            if (rms(o.l, 0.3, 0.9, SR) <= 0.003) std::printf("   onda %d: rms %.5f\n", w, rms(o.l, 0.3, 0.9, SR));
            CHECK(rms(o.l, 0.3, 0.9, SR) > 0.003, "forma de onda gera som");
            CHECK(finite(o), "forma de onda finita");
            specs.push_back(spectrumBands(o.l, 0.3, 0.9, SR));
        }
        int distinct = 0;
        for (size_t i = 0; i < specs.size(); ++i) for (size_t j = i + 1; j < specs.size(); ++j) distinct += spectralDistance(specs[i], specs[j]) > 1.5 ? 1 : 0;
        std::printf("   formas de onda com espectros diferentes: %d de %zu pares\n", distinct, specs.size() * (specs.size() - 1) / 2);
        CHECK(distinct >= 33, "formas de onda com espectros diferentes");
        std::vector<std::vector<double>> ns;
        for (int t = 0; t < kNumNoiseTypes; ++t) {
            auto e = makeEngine(); pureSine(*e);
            e->params[layerBase(0) + L::engine] = 1;
            e->params[layerBase(0) + L::nType] = float(t);
            auto o = render(*e, 3.0, {on(0.0, 60)});
            const double r = rms(o.l, 0.5, 2.9, SR);
            CHECK(r > 0.0015 && r < 0.4, "tipo de ruido com nivel razoavel");
            CHECK(finite(o), "ruido finito");
            ns.push_back(spectrumBands(o.l, 0.5, 2.9, SR));
        }
        int nd = 0;
        for (size_t i = 0; i < ns.size(); ++i) for (size_t j = i + 1; j < ns.size(); ++j) nd += spectralDistance(ns[i], ns[j]) > 1.0 ? 1 : 0;
        std::printf("   ruidos com espectros diferentes: %d de %zu pares\n", nd, ns.size() * (ns.size() - 1) / 2);
        CHECK(nd >= 100, "tipos de ruido com espectros diferentes");
    }

    // ---------------------------------------------------------------- envelope longo exato
    {
        auto e = makeEngine(); pureSine(*e);
        e->params[P::e1A] = 2.0f;
        e->params[P::e1Curve] = 0;   // linear
        auto o = render(*e, 2.6, {on(0.0, 69)});
        const double a = rms(o.l, 0.95, 1.05, SR), b = rms(o.l, 1.95, 2.05, SR), c = rms(o.l, 2.3, 2.5, SR);
        std::printf("   ataque 2 s: 1 s=%.4f 2 s=%.4f depois=%.4f\n", a, b, c);
        CHECK(std::fabs(a / c - 0.5) < 0.03, "ataque linear: metade em 1 s");
        CHECK(std::fabs(b / c - 1.0) < 0.03, "ataque termina em 2 s");
        Envelope env;
        env.setParams(0.0f, 60.0f, 0.0f, 120.0f, false, false);
        env.gate(true);
        long n = 0;
        while (env.stage != Envelope::Sustain && n < 4000000) { env.tick(1000.0f); ++n; }
        CHECK(std::labs(n - 60000) <= 2, "decay de 60 s dura 60 s");
        env.setParams(0.0f, 0.1f, 1.0f, 120.0f, true, false);
        env.gate(true);
        for (int i = 0; i < 1000; ++i) env.tick(1000.0f);
        env.gate(false);
        n = 0;
        while (env.active() && n < 4000000) { env.tick(1000.0f); ++n; }
        CHECK(std::labs(n - 120000) <= 2, "release de 120 s dura 120 s");
        Envelope lp;
        lp.setParams(0.1f, 0.1f, 0.3f, 1.0f, false, true);
        lp.gate(true);
        int attacks = 0, prev = -1;
        for (int i = 0; i < 1000; ++i) { lp.tick(1000.0f); if (lp.stage == Envelope::Attack && prev != Envelope::Attack) ++attacks; prev = lp.stage; }
        CHECK(attacks >= 4, "LOOP ENVELOPE repete");
    }

    // ---------------------------------------------------------------- 4 camadas independentes, solo/mute, key/vel range
    {
        auto e = makeEngine(); pureSine(*e);
        const float notes[4] = {0, 7, 12, 19};
        for (int l = 0; l < 4; ++l) {
            e->params[layerBase(l) + L::on] = 1;
            e->params[layerBase(l) + L::wave] = wSine;
            e->params[layerBase(l) + L::unison] = 1;
            e->params[layerBase(l) + L::drift] = 0;
            e->params[layerBase(l) + L::fType] = 0;
            e->params[layerBase(l) + L::semi] = float(int(notes[l]) % 12);
            e->params[layerBase(l) + L::oct] = float(int(notes[l]) / 12);
            e->params[layerBase(l) + L::randPhase] = 0;
        }
        auto o = render(*e, 1.0, {on(0.0, 60)});
        const double f[4] = {261.63, 392.0, 523.25, 783.99};
        int present = 0;
        for (double hz : f) present += goertzel(o.l, 0.3, 0.9, hz, SR) > 0.01 ? 1 : 0;
        CHECK(present == 4, "4 camadas soando juntas");
        auto es = makeEngine(); es->params = e->params;
        es->params[layerBase(2) + L::solo] = 1;
        auto os = render(*es, 1.0, {on(0.0, 60)});
        CHECK(goertzel(os.l, 0.3, 0.9, f[2], SR) > 0.01 && goertzel(os.l, 0.3, 0.9, f[0], SR) < 0.001, "SOLO isola a camada");
        auto em = makeEngine(); em->params = e->params;
        em->params[layerBase(1) + L::mute] = 1;
        auto om = render(*em, 1.0, {on(0.0, 60)});
        CHECK(goertzel(om.l, 0.3, 0.9, f[1], SR) < 0.001 && goertzel(om.l, 0.3, 0.9, f[0], SR) > 0.01, "MUTE cala so a camada");
        auto ek = makeEngine(); ek->params = e->params;
        ek->params[layerBase(3) + L::keyLo] = 72;
        ek->params[layerBase(0) + L::velHi] = 60;
        auto ok = render(*ek, 1.0, {on(0.0, 60, 100)});
        CHECK(goertzel(ok.l, 0.3, 0.9, f[3], SR) < 0.001, "KEY RANGE: nota fora nao toca a camada");
        CHECK(goertzel(ok.l, 0.3, 0.9, f[0], SR) < 0.001, "VELOCITY RANGE: velocidade fora nao toca a camada");
        CHECK(goertzel(ok.l, 0.3, 0.9, f[1], SR) > 0.01, "camadas dentro do range continuam");
    }

    // ---------------------------------------------------------------- vozes: polifonia, limite, roubo, mono, legato, glide, hold, panic
    {
        auto e = makeEngine(); pureSine(*e);
        e->params[P::vLimit] = 4;
        std::vector<Ev> evs;
        for (int i = 0; i < 8; ++i) evs.push_back(on(0.05 * i, 48 + i * 3));
        auto o = render(*e, 1.0, evs);
        CHECK(e->activeVoices() <= 4, "VOICE LIMIT respeitado");
        CHECK(finite(o) && peak(o) < 1.0f, "roubo de voz sem estouro");
        auto eq = makeEngine(); pureSine(*eq);
        eq->params[P::vQuality] = 0;   // ECO = 8 vozes
        std::vector<Ev> ev2;
        for (int i = 0; i < 14; ++i) ev2.push_back(on(0.01 * i, 40 + i));
        render(*eq, 0.5, ev2);
        CHECK(eq->activeVoices() <= 8, "qualidade ECO limita a 8 vozes");

        auto em = makeEngine(); pureSine(*em);
        em->params[P::vMode] = 1;   // MONO
        auto om = render(*em, 2.0, {on(0.0, 60), on(0.5, 67), off(1.0, 67)});
        CHECK(em->activeVoices() == 1, "MONO: uma voz");
        CHECK(std::fabs(zcFreq(om.l, 0.7, 0.95, SR) - 392.0) < 1.0, "MONO: ultima nota tem prioridade");
        CHECK(std::fabs(zcFreq(om.l, 1.3, 1.9, SR) - 261.63) < 1.0, "MONO: volta para a nota ainda segurada");

        auto eg = makeEngine(); pureSine(*eg);
        eg->params[P::vMode] = 2;   // LEGATO
        eg->params[P::vGlide] = 0.3f;
        auto og = render(*eg, 2.5, {on(0.0, 60), on(1.0, 72)});
        const double mid = zcFreq(og.l, 1.05, 1.15, SR), end = zcFreq(og.l, 2.2, 2.45, SR);
        std::printf("   glide: inicio %.1f Hz fim %.1f Hz\n", mid, end);
        CHECK(mid > 270.0 && mid < 500.0, "GLIDE passa pelas notas do meio");
        CHECK(std::fabs(end - 523.25) < 1.5, "GLIDE chega na nota");
        // legato nao reinicia o envelope: sem queda de nivel na troca
        CHECK(rms(og.l, 0.98, 1.02, SR) > 0.8 * rms(og.l, 0.8, 0.9, SR), "LEGATO nao reinicia o envelope");

        auto eh = makeEngine(); pureSine(*eh);
        eh->params[P::vHold] = 1;
        auto oh = render(*eh, 3.0, {on(0.0, 60), off(0.5, 60)});
        CHECK(rms(oh.l, 2.5, 3.0, SR) > 0.01, "DRONE HOLD sustenta sem a tecla");
        auto oh2 = render(*eh, 2.0, {on(0.1, 64), off(0.3, 64)}, 512, {}, 0.0);
        CHECK(std::fabs(zcFreq(oh2.l, 1.0, 1.9, SR) - 329.63) < 1.5, "DRONE HOLD: novo acorde substitui o anterior");
        eh->requestStop();
        auto oh3 = render(*eh, 1.0, {});
        CHECK(rms(oh3.l, 0.5, 1.0, SR) < 1.0e-4, "STOP solta o drone");
        eh->params[P::vHold] = 1;
        render(*eh, 0.5, {on(0.0, 60)});
        eh->requestPanic();
        auto op = render(*eh, 0.05, {});
        std::printf("   panic: rms 10-50 ms %.6f, vozes %d\n", rms(op.l, 0.01, 0.05, SR), eh->activeVoices());
        CHECK(rms(op.l, 0.01, 0.05, SR) < 1.0e-4, "PANIC silencia em menos de 10 ms (abaixo de -80 dB)");
        CHECK(eh->activeVoices() == 0, "PANIC libera as vozes");

        auto ep = makeEngine(); pureSine(*ep);
        auto opd = render(*ep, 2.0, {on(0.0, 60), {0.1, 0xB0, 64, 127}, off(0.2, 60)});
        CHECK(rms(opd.l, 1.5, 2.0, SR) > 0.01, "SUSTAIN PEDAL segura a nota");
        auto opd2 = render(*ep, 1.0, {{0.0, 0xB0, 64, 0}});
        CHECK(rms(opd2.l, 0.5, 1.0, SR) < 1.0e-4, "soltar o pedal libera");
    }

    // ---------------------------------------------------------------- resultado nao depende do tamanho do bloco; deterministico
    {
        auto make = [] {
            auto e = makeEngine(48000.0, 2048);
            EvoCurveData c;
            applyFactoryPreset(1, e->params, c);
            e->setEvolutionCurve(c);
            return e;
        };
        auto a = make(), b = make(), c = make();
        std::vector<Ev> evs = {on(0.013, 60), on(0.4, 64), on(0.4, 67), off(2.0, 60), {0.8, 0xB0, 1, 90}};
        auto oa = render(*a, 3.0, evs, 512), ob = render(*b, 3.0, evs, 1), oc = render(*c, 3.0, evs, 777);
        float d1 = 0, d2 = 0;
        for (size_t i = 0; i < oa.l.size(); ++i) { d1 = std::max(d1, std::fabs(oa.l[i] - ob.l[i])); d2 = std::max(d2, std::fabs(oa.l[i] - oc.l[i])); }
        std::printf("   blocos 512/1/777: diferenca %.3g / %.3g\n", d1, d2);
        if (d1 != 0.0f) for (size_t i = 0; i < oa.l.size(); ++i) if (oa.l[i] != ob.l[i]) { std::printf("   primeira diferenca na amostra %zu (%.4f s)\n", i, double(i) / SR); break; }
        CHECK(d1 == 0.0f && d2 == 0.0f, "mesmo som com qualquer tamanho de bloco");
        CHECK(rms(oa.l, 1.0, 2.0, SR) > 0.005, "preset Nebula Atmos soa");
    }

    // ---------------------------------------------------------------- os 7 modos soam diferente (mesma configuracao)
    {
        std::vector<std::vector<double>> specs;
        std::vector<double> levels;
        for (int m = 0; m < kNumModes; ++m) {
            auto e = makeEngine();
            EvoCurveData c;
            applyFactoryPreset(0, e->params, c);   // Epinox Default
            e->params[P::mode] = float(m);
            e->params[P::rvOn] = 1;
            e->params[layerBase(1) + L::on] = 1;
            e->params[layerBase(1) + L::engine] = 1;
            e->params[layerBase(1) + L::level] = 0.5f;
            e->params[P::e1A] = 0.2f;
            auto o = render(*e, 6.0, {on(0.0, 48), on(0.0, 55), on(0.0, 60)});
            specs.push_back(spectrumBands(o.l, 2.0, 5.5, SR));
            levels.push_back(rms(o.l, 2.0, 5.5, SR));
            CHECK(finite(o) && peak(o) < 1.0f, "modo estavel");
        }
        int pairs = 0, distinct = 0;
        double minD = 1e9;
        for (size_t i = 0; i < specs.size(); ++i)
            for (size_t j = i + 1; j < specs.size(); ++j) {
                const double d = spectralDistance(specs[i], specs[j]);
                ++pairs;
                distinct += d > 0.8 ? 1 : 0;
                minD = std::min(minD, d);
            }
        std::printf("   modos: %d de %d pares com espectro diferente (menor distancia %.2f dB)\n", distinct, pairs, minD);
        CHECK(distinct == pairs, "os 7 ATMOS ENGINES tem diferencas sonoras reais");
    }

    // ---------------------------------------------------------------- macros mudam o som; 50% = neutro
    {
        auto base = [] {
            auto e = makeEngine();
            EvoCurveData c;
            applyFactoryPreset(1, e->params, c);
            e->params[P::evoOn] = 0;
            return e;
        };
        auto e0 = base();
        for (int k = 0; k < 6; ++k) e0->params[P::mDepth + k] = 0.5f;
        auto o0 = render(*e0, 4.0, {on(0.0, 57), on(0.0, 64)});
        const auto s0 = spectrumBands(o0.l, 2.0, 3.9, SR);
        const char* names[6] = {"DEPTH", "EVOLUTION", "EMOTION", "DENSITY", "MOTION", "SPACE"};
        for (int k = 0; k < 6; ++k) {
            auto e = base();
            for (int j = 0; j < 6; ++j) e->params[P::mDepth + j] = 0.5f;
            e->params[P::evoOn] = k == 1 ? 1.0f : 0.0f;
            e->params[P::mDepth + k] = 1.0f;
            auto o = render(*e, 4.0, {on(0.0, 57), on(0.0, 64)});
            double diff = 0;
            for (size_t i = size_t(2.0 * SR); i < size_t(3.9 * SR); ++i) diff += std::fabs(o.l[i] - o0.l[i]);
            diff /= 1.9 * SR;
            const double d = spectralDistance(spectrumBands(o.l, 2.0, 3.9, SR), s0);
            std::printf("   macro %s: diferenca media %.4f, espectro %.2f dB\n", names[k], diff, d);
            CHECK(diff > 0.002 || d > 0.5, "macro muda o som");
        }
        auto en = base();
        for (int j = 0; j < 6; ++j) en->params[P::mDepth + j] = 0.5f;
        auto on2 = render(*en, 4.0, {on(0.0, 57), on(0.0, 64)});
        float d = 0;
        for (size_t i = 0; i < on2.l.size(); ++i) d = std::max(d, std::fabs(on2.l[i] - o0.l[i]));
        CHECK(d == 0.0f, "macros: mesma posicao = mesmo som (deterministico)");
    }

    // ---------------------------------------------------------------- EVOLUTION: curva, one shot, ping pong, transporte, por nota
    {
        EvoCurveData cd;
        cd.n = 2; cd.pts[0] = {0, 0, 0}; cd.pts[1] = {1, 1, 0};
        EvolutionState s;
        float v = 0;
        for (int i = 0; i < 50; ++i) v = s.advance(cd, ecLinear, epLoop, 0.01, -1, 1);
        CHECK(std::fabs(v - 0.5f) < 0.011f, "EVOLUTION linear: meio do ciclo = 0.5");
        EvolutionState one;
        for (int i = 0; i < 300; ++i) v = one.advance(cd, ecLinear, epOneShot, 0.01, -1, 1);
        CHECK(one.done && std::fabs(v - 1.0f) < 1e-6f, "ONE SHOT para no fim");
        EvolutionState pp;
        for (int i = 0; i < 150; ++i) v = pp.advance(cd, ecLinear, epPingPong, 0.01, -1, 1);
        CHECK(std::fabs(v - 0.5f) < 0.011f, "PING PONG volta");
        EvolutionState tp;
        v = tp.advance(cd, ecLinear, epLoop, 0.0, 2.25, 1);
        CHECK(std::fabs(v - 0.25f) < 1e-5f, "TRANSPORT SYNC usa a posicao do transporte");
        CHECK(std::fabs(EvoCurveData::shape(ecSCurve, 0.5f, 0) - 0.5f) < 1e-6f && EvoCurveData::shape(ecExp, 0.5f, 0) < 0.2f &&
              EvoCurveData::shape(ecLog, 0.5f, 0) > 0.8f, "CURVE: S-Curve, Exponential, Logarithmic");
        // efeito real no som: evolution ligado muda o brilho ao longo do tempo
        auto e = makeEngine();
        EvoCurveData c; applyFactoryPreset(0, e->params, c);
        e->params[P::evoOn] = 1; e->params[P::evoTime] = 4.0f; e->params[P::evoAmount] = 1.0f; e->params[P::evoCurve] = ecLinear;
        EvoCurveData rise; rise.n = 2; rise.pts[0] = {0, 0, 0}; rise.pts[1] = {1, 1, 0};
        e->setEvolutionCurve(rise);
        e->params[P::evoPlay] = epOneShot;
        auto o = render(*e, 5.0, {on(0.0, 48)});
        const double hiStart = goertzel(o.l, 0.5, 1.0, 130.81 * 9, SR), hiEnd = goertzel(o.l, 4.2, 4.8, 130.81 * 9, SR);
        std::printf("   evolution: harmonico 9 no inicio %.5f, no fim %.5f\n", hiStart, hiEnd);
        CHECK(hiEnd > 2.0 * hiStart, "EVOLUTION muda o som de verdade (abre o filtro)");
        // per note: cada nota comeca do inicio da curva
        auto e2 = makeEngine(); applyFactoryPreset(0, e2->params, c);
        e2->params[P::evoOn] = 1; e2->params[P::evoTrig] = etPerNote; e2->params[P::evoTime] = 2.0f; e2->params[P::evoPlay] = epOneShot;
        e2->setEvolutionCurve(rise);
        render(*e2, 3.0, {on(0.0, 48)});
        CHECK(e2->vis.evolution.load() > 0.4f, "PER NOTE: evolucao da nota chega ao fim");
    }

    // ---------------------------------------------------------------- INFINITE MOTION
    {
        InfiniteMotion a, b, c;
        float da = 0, db = 0;
        for (int i = 0; i < 400; ++i) {
            a.advance(0.05); b.advance(0.05); c.advance(0.05);
            a.compute(1, 3, 42, 1, 0); b.compute(1, 3, 42, 1, 0); c.compute(1, 3, 43, 1, 0);
            da = std::max(da, std::fabs(a.layer[0].pitchCents - b.layer[0].pitchCents));
            db = std::max(db, std::fabs(a.layer[0].pitchCents - c.layer[0].pitchCents));
        }
        CHECK(da == 0.0f, "MOTION reproduzivel pela semente");
        CHECK(db > 1.0f, "sementes diferentes = movimentos diferentes");
        float diffLayers = 0;
        for (int i = 0; i < 100; ++i) { a.advance(0.1); a.compute(1, 2, 7, 1, 0); diffLayers = std::max(diffLayers, std::fabs(a.layer[0].cutoffOct - a.layer[2].cutoffOct)); }
        CHECK(diffLayers > 0.1f, "movimento independente por camada");
    }

    // ---------------------------------------------------------------- matriz de modulacao
    {
        auto mk = [](float amt) {
            auto e = makeEngine(); pureSine(*e);
            e->params[layerBase(0) + L::wave] = wSaw;
            e->params[layerBase(0) + L::harmonic] = 1.0f;
            e->params[layerBase(0) + L::fType] = fLp24;
            e->params[layerBase(0) + L::cutoff] = 800.0f;
            e->params[layerBase(0) + L::keyTrack] = 0.0f;
            e->params[layerBase(0) + L::fEnv] = 0.0f;
            e->params[layerBase(0) + L::fVel] = 0.0f;
            e->params[P::mx1On] = 1; e->params[P::mx1Src] = msModWheel; e->params[P::mx1Dst] = mdCutoff; e->params[P::mx1Amt] = amt;
            return render(*e, 1.0, {{0.0, 0xB0, 1, 127}, on(0.0, 48)});
        };
        auto up = mk(0.5f), none = mk(0.0f), down = mk(-0.5f);
        const double h = 130.81 * 12;
        const double gu = goertzel(up.l, 0.5, 0.9, h, SR), gn = goertzel(none.l, 0.5, 0.9, h, SR), gd = goertzel(down.l, 0.5, 0.9, h, SR);
        std::printf("   matriz mod wheel -> cutoff: +50%% %.5f  0 %.5f  -50%% %.5f\n", gu, gn, gd);
        CHECK(gu > 3 * gn && gd < 0.5 * gn, "MODULATION MATRIX com intensidade positiva e negativa");
        // soma segura: 8 slots no maximo nao estouram
        auto e = makeEngine(); pureSine(*e);
        for (int k = 0; k < 8; ++k) { e->params[P::mx1On + 4 * k] = 1; e->params[P::mx1Src + 4 * k] = msModWheel; e->params[P::mx1Dst + 4 * k] = mdVolume; e->params[P::mx1Amt + 4 * k] = 1.0f; }
        auto o = render(*e, 1.0, {{0.0, 0xB0, 1, 127}, on(0.0, 48), on(0.0, 60), on(0, 67)});
        CHECK(finite(o) && peak(o) < 1.0f, "soma de modulacoes com limite seguro");
    }

    // ---------------------------------------------------------------- FX
    {
        // delay: eco no tempo certo
        auto e = makeEngine(); pureSine(*e);
        e->params[P::dlOn] = 1; e->params[P::dlSync] = 0; e->params[P::dlTime] = 300; e->params[P::dlType] = dlStereo; e->params[P::dlFb] = 0;
        e->params[P::dlMix] = 1; e->params[P::dlLowCut] = 20; e->params[P::dlHighCut] = 20000; e->params[P::dlMod] = 0;
        e->params[P::e1R] = 0.01f;
        auto o = render(*e, 1.0, {on(0.0, 69), off(0.1, 69)});
        CHECK(rms(o.l, 0.32, 0.38, SR) > 0.05 && rms(o.l, 0.15, 0.28, SR) < 0.01, "DELAY: repeticao no tempo certo");
        // realimentacao maxima estavel em todos os tipos
        for (int t = 0; t < 6; ++t) {
            auto ef = makeEngine(); pureSine(*ef);
            ef->params[P::dlOn] = 1; ef->params[P::dlType] = float(t); ef->params[P::dlFb] = 0.95f; ef->params[P::dlMix] = 1;
            auto of = render(*ef, 20.0, {on(0.0, 60), off(0.5, 60)});
            const double late = rms(of.l, 18.0, 20.0, SR), early = rms(of.l, 0.2, 2.0, SR);
            if (!(late < early)) std::printf("   delay tipo %d: inicio %.4f fim %.4f\n", t, early, late);
            CHECK(finite(of) && late < early, "DELAY: feedback maximo decai (sem crescer)");
        }
        // reverb: cauda decai; infinito fica limitado
        for (int t = 0; t < 6; ++t) {
            auto er = makeEngine(); pureSine(*er);
            er->params[P::mode] = mDark;   // modo sem shimmer (o shimmer sobe a oitava e some no infinito)
            er->params[P::rvOn] = 1; er->params[P::rvType] = float(t); er->params[P::rvDecay] = 3.0f; er->params[P::rvMix] = 1;
            auto orr = render(*er, 30.0, {on(0.0, 60), off(0.5, 60)});
            CHECK(finite(orr) && peak(orr) < 1.0f, "REVERB estavel");
            if (t != rvInfinite) CHECK(rms(orr.l, 25.0, 30.0, SR) < 0.05 * rms(orr.l, 0.5, 2.0, SR), "REVERB: cauda decai");
            else {
                double late = 0;
                for (double t = 20.0; t < 29.5; t += 0.5) late = std::max(late, rms(orr.l, t, t + 0.5, SR));
                std::printf("   reverb infinito: 0.5-2 s %.4f, maior nivel entre 20 e 30 s %.4f\n", rms(orr.l, 0.5, 2.0, SR), late);
                CHECK(late > 0.3 * rms(orr.l, 0.5, 2.0, SR), "REVERB INFINITE sustenta");
            }
        }
        // drive e chorus mudam o som; desligados nao mudam
        auto ed = makeEngine(); pureSine(*ed);
        auto od0 = render(*ed, 1.0, {on(0.0, 48)});
        for (int t = 0; t < 5; ++t) {
            auto ed2 = makeEngine(); pureSine(*ed2);
            ed2->params[P::drOn] = 1; ed2->params[P::drType] = float(t); ed2->params[P::drAmount] = 0.8f;
            auto od = render(*ed2, 1.0, {on(0.0, 48)});
            CHECK(goertzel(od.l, 0.5, 0.9, 130.81 * 3, SR) > 3 * goertzel(od0.l, 0.5, 0.9, 130.81 * 3, SR) + 1e-4, "DRIVE cria harmonicos");
            if (!(rms(od.l, 0.5, 0.9, SR) < 2.0 * rms(od0.l, 0.5, 0.9, SR))) std::printf("   drive %d: %.4f vs %.4f\n", t, rms(od.l, 0.5, 0.9, SR), rms(od0.l, 0.5, 0.9, SR));
            CHECK(rms(od.l, 0.5, 0.9, SR) < 2.0 * rms(od0.l, 0.5, 0.9, SR), "DRIVE com compensacao de saida");
        }
        auto ec = makeEngine(); pureSine(*ec);
        ec->params[P::chOn] = 1; ec->params[P::chMix] = 1;
        auto oc = render(*ec, 1.0, {on(0.0, 48)});
        double dc = 0; for (size_t i = 24000; i < 43000; ++i) dc += std::fabs(oc.l[i] - oc.r[i]);
        CHECK(dc / 19000 > 0.001, "CHORUS abre o estereo");
    }

    // ---------------------------------------------------------------- estereo: largura 0 = mono; graves em mono
    {
        auto e = makeEngine(); pureSine(*e);
        e->params[layerBase(0) + L::unison] = 5; e->params[layerBase(0) + L::width] = 1.0f; e->params[layerBase(0) + L::wave] = wSaw;
        e->params[P::stWidth] = 0;
        auto o = render(*e, 1.0, {on(0.0, 60)});
        float d = 0; for (size_t i = 0; i < o.l.size(); ++i) d = std::max(d, std::fabs(o.l[i] - o.r[i]));
        CHECK(d < 1.0e-5f, "STEREO WIDTH 0 = mono");
        auto e2 = makeEngine(); pureSine(*e2);
        e2->params[layerBase(0) + L::pan] = -1.0f;
        e2->params[P::stLowMono] = 1; e2->params[P::stLowFreq] = 200;
        auto o2 = render(*e2, 1.0, {on(0.0, 36)});   // 65 Hz
        CHECK(goertzel(o2.r, 0.4, 0.9, 65.41, SR) > 0.6 * goertzel(o2.l, 0.4, 0.9, 65.41, SR), "LOW FREQUENCY MONO centraliza os graves");
    }

    // ---------------------------------------------------------------- todos os presets: carregam, soam, sem estouro, nivel padronizado
    {
        std::set<std::string> names;
        double minR = 1, maxR = 0;
        double worstRt = 0;
        for (int i = 0; i < kNumFactoryPresets; ++i) {
            auto e = makeEngine();
            EvoCurveData c;
            const int missing = applyFactoryPreset(i, e->params, c);
            e->setEvolutionCurve(c);
            CHECK(missing == 0, "preset sem IDs desconhecidos");
            names.insert(kFactoryPresets[i].name);
            auto t1 = std::chrono::steady_clock::now();
            auto o = render(*e, 8.0, {on(0.0, 48), on(0.0, 55), on(0.0, 60), on(0.0, 63), off(6.0, 48), off(6.0, 55), off(6.0, 60), off(6.0, 63)});
            const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t1).count();
            worstRt = std::max(worstRt, secs / 8.0);
            const double r = rms(o.l, 2.0, 6.0, SR);
            minR = std::min(minR, r);
            maxR = std::max(maxR, r);
            const bool okr = r > 0.05 && r < 0.2;   // -26 a -14 dBFS (calibrados para -20)
            if (!okr || peak(o) >= 1.0f || !finite(o))
                std::printf("   preset '%s': rms %.4f (%.1f dBFS) pico %.3f\n", kFactoryPresets[i].name, r, 20 * std::log10(r + 1e-9), peak(o));
            CHECK(finite(o), "preset finito");
            CHECK(peak(o) < 1.0f, "preset sem clipping (acorde de 4 notas)");
            CHECK(okr, "preset com nivel padronizado (-26 a -14 dBFS RMS)");
        }
        std::printf("   %d presets: RMS de %.1f a %.1f dBFS; pior CPU %.1f%% de um nucleo (acorde de 4 notas)\n", kNumFactoryPresets,
                    20 * std::log10(minR), 20 * std::log10(maxR), worstRt * 100.0);
        CHECK(int(names.size()) == kNumFactoryPresets, "nomes de preset unicos");
        CHECK(std::string(kFactoryPresets[0].name) == "Epinox Default" && std::string(kFactoryPresets[1].name) == "Nebula Atmos", "presets iniciais");
    }

    // ---------------------------------------------------------------- sustentacao longa (drone de 3 minutos) e estresse
    {
        auto e = makeEngine();
        EvoCurveData c;
        int idx = 0;
        for (int i = 0; i < kNumFactoryPresets; ++i) if (std::string(kFactoryPresets[i].name) == "Infinite Drone") idx = i;
        applyFactoryPreset(idx, e->params, c);
        e->setEvolutionCurve(c);
        auto o = render(*e, 180.0, {on(0.0, 36), on(0.0, 43), off(1.0, 36), off(1.0, 43)});
        CHECK(finite(o) && peak(o) < 1.0f, "drone de 3 minutos estavel");
        CHECK(rms(o.l, 170.0, 180.0, SR) > 0.3 * rms(o.l, 20.0, 30.0, SR), "drone continua soando depois de 3 minutos");
        // estresse: 16 vozes ULTRA, unison 7, 4 camadas, todos os FX, notas rapidas
        auto es = makeEngine();
        applyFactoryPreset(1, es->params, c);
        es->params[P::vQuality] = 2; es->params[P::vLimit] = 16;
        for (int l = 0; l < 4; ++l) es->params[layerBase(l) + L::unison] = 7;
        std::vector<Ev> evs;
        for (int i = 0; i < 200; ++i) { evs.push_back(on(0.03 * i, 30 + (i * 7) % 60, 40 + i % 80)); evs.push_back(off(0.03 * i + 0.5, 30 + (i * 7) % 60)); }
        auto t1 = std::chrono::steady_clock::now();
        auto os = render(*es, 10.0, evs, 256);
        const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t1).count();
        std::printf("   estresse ULTRA 16 vozes x 4 camadas x unison 7: %.0f%% de um nucleo\n", secs / 10.0 * 100.0);
        CHECK(finite(os) && peak(os) < 1.0f, "estresse sem NaN nem clipping");
    }

    const double total = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("\n%d verificacoes, %d falhas (%.1f s)\n", g_checks, g_fail, total);
    return g_fail == 0 ? 0 : 1;
}
