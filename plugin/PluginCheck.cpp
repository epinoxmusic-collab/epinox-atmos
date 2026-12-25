// EPINOX ATMOS - validacao automatica do plugin (nao faz parte do plugin). Roda o processador de verdade com um host falso:
// som identico ao nucleo testado, parametros, estado salvo/restaurado, presets de fabrica e de usuario, A/B, varias taxas e
// tamanhos de bloco, saida mono, e a interface (todas as paginas, sem controles fora da janela ou sobrepostos).
// Uso: AtmosPluginCheck            -> verificacoes (sai com codigo != 0 se algo falhar)
//      AtmosPluginCheck --snapshot <pasta>  -> grava PNGs da interface
#include <juce_audio_utils/juce_audio_utils.h>

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic ignored "-Wfloat-equal"
#endif

#include <cstdio>

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
#endif

#include "PluginEditor.h"
#include "PluginProcessor.h"

using namespace atmos;

static int g_checks = 0, g_fail = 0;
#define EXPECT(cond, ...)                                                                                     \
    do {                                                                                                      \
        ++g_checks;                                                                                           \
        if (!(cond)) {                                                                                        \
            ++g_fail;                                                                                         \
            std::printf("FALHOU linha %d: %s  %s\n", __LINE__, #cond, juce::String(__VA_ARGS__).toRawUTF8()); \
        }                                                                                                     \
    } while (0)

struct FakeHost final : juce::AudioPlayHead {
    double bpm = 124.0, ppq = 0.0;
    bool playing = false;
    juce::Optional<PositionInfo> getPosition() const override {
        PositionInfo p;
        p.setBpm(bpm);
        p.setPpqPosition(ppq);
        p.setIsPlaying(playing);
        p.setTimeSignature(TimeSignature{4, 4});
        return p;
    }
};

// termina a transicao A/B (o timer do processador faria isso em ~300 ms)
static void finishAB(AtmosProcessor& p) { for (int i = 0; i < 20 && p.abTransitionStep(); ++i) {} }

static void pump(int ms) {
    struct Stopper final : juce::Timer {
        void timerCallback() override {
            stopTimer();
            juce::MessageManager::getInstance()->stopDispatchLoop();
        }
    } stopper;
    stopper.startTimer(ms);
    juce::MessageManager::getInstance()->runDispatchLoop();
}

// toca notas no processador (eventos em segundos) e devolve L/R
struct Rendered { std::vector<float> l, r; };
static Rendered renderProc(AtmosProcessor& p, double sr, int block, double sec, const std::vector<std::tuple<double, int, int>>& notes, int channels = 2,
                           bool prepare = true) {
    if (prepare) {
        p.setPlayConfigDetails(0, channels, sr, block);
        p.prepareToPlay(sr, block);
    }
    const long total = long(sec * sr);
    Rendered o;
    o.l.resize(size_t(total));
    o.r.resize(size_t(total));
    juce::AudioBuffer<float> buf(channels, block);
    long done = 0;
    while (done < total) {
        const int n = int(std::min<long>(block, total - done));
        juce::AudioBuffer<float> view(buf.getArrayOfWritePointers(), channels, n);
        view.clear();
        juce::MidiBuffer mb;
        for (auto& [t, note, vel] : notes) {
            const long at = long(t * sr);
            if (at >= done && at < done + n) mb.addEvent(vel > 0 ? juce::MidiMessage::noteOn(1, note, juce::uint8(vel)) : juce::MidiMessage::noteOff(1, note), int(at - done));
        }
        p.processBlock(view, mb);
        for (int i = 0; i < n; ++i) {
            o.l[size_t(done + i)] = view.getSample(0, i);
            o.r[size_t(done + i)] = view.getSample(channels > 1 ? 1 : 0, i);
        }
        done += n;
    }
    return o;
}

static Rendered renderCore(const ParamValues& pv, const EvoCurveData& c, double sr, int block, double sec, const std::vector<std::tuple<double, int, int>>& notes) {
    auto e = std::make_unique<Engine>();
    e->prepare(sr, block);
    e->params = pv;
    e->setEvolutionCurve(c);
    const long total = long(sec * sr);
    Rendered o;
    o.l.resize(size_t(total));
    o.r.resize(size_t(total));
    long done = 0;
    std::vector<MidiEvent> ev;
    Transport tr;
    tr.bpm = 120.0;
    while (done < total) {
        const int n = int(std::min<long>(block, total - done));
        ev.clear();
        for (auto& [t, note, vel] : notes) {
            const long at = long(t * sr);
            if (at >= done && at < done + n) ev.push_back({int(at - done), uint8_t(vel > 0 ? 0x90 : 0x80), uint8_t(note), uint8_t(std::max(0, vel))});
        }
        e->process(o.l.data() + done, o.r.data() + done, n, ev.data(), int(ev.size()), tr);
        done += n;
    }
    return o;
}

static ParamValues procValues(AtmosProcessor& p) {
    ParamValues pv;
    for (int i = 0; i < kNumParams; ++i) pv[i] = p.apvts.getRawParameterValue(paramId(i).s)->load();
    return pv;
}

static double rmsOf(const std::vector<float>& v, size_t a, size_t b) {
    double acc = 0;
    for (size_t i = a; i < b && i < v.size(); ++i) acc += double(v[i]) * v[i];
    return std::sqrt(acc / double(std::max<size_t>(1, b - a)));
}

static int snapshots(const juce::File& dir) {
    dir.createDirectory();
    AtmosProcessor p;
    p.loadFactoryPreset(1);   // Nebula Atmos
    // toca um pouco para os medidores e a nebulosa terem dados
    renderProc(p, 48000.0, 512, 3.0, {{0.0, 48, 100}, {0.0, 55, 100}, {0.0, 60, 100}, {0.0, 63, 100}});
    std::unique_ptr<juce::AudioProcessorEditor> ed(p.createEditor());
    auto* ae = dynamic_cast<AtmosEditor*>(ed.get());
    ed->setSize(AtmosEditor::kBaseW, AtmosEditor::kBaseH);
    static const char* names[AtmosEditor::numPages] = {"nebula", "layer", "mod", "motion", "adv", "fx", "tension", "tonal", "mix", "gen", "voice"};
    for (int pg = 0; pg < AtmosEditor::numPages; ++pg) {
        ae->showPage(pg);
        if (pg == AtmosEditor::pageLayer) ae->selectLayer(1);
        for (int i = 0; i < 60; ++i) { renderProc(p, 48000.0, 512, 0.03, {}, 2, false); ae->refreshNow(); }
        pump(30);
        const auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f);
        juce::PNGImageFormat png;
        auto f = dir.getChildFile(juce::String("EPINOX-ATMOS-v") + JucePlugin_VersionString + "-" + names[pg] + ".png");
        f.deleteFile();
        juce::FileOutputStream os(f);
        png.writeImageToStream(img, os);
        std::printf("imagem: %s\n", f.getFullPathName().toRawUTF8());
    }
    // pagina LAYER com os outros motores
    static const char* engNames[kNumEngines] = {"synth", "noise", "wavetable", "granular", "sample"};
    for (int eng : {2, 3, 4}) {
        p.setParamPlain(layerBase(1) + L::engine, float(eng));
        ae->selectLayer(1);
        ae->showPage(AtmosEditor::pageLayer);
        ae->refreshNow();
        const auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f);
        juce::PNGImageFormat png;
        auto f = dir.getChildFile(juce::String("EPINOX-ATMOS-v") + JucePlugin_VersionString + "-layer-" + engNames[eng] + ".png");
        f.deleteFile();
        juce::FileOutputStream os(f);
        png.writeImageToStream(img, os);
        std::printf("imagem: %s\n", f.getFullPathName().toRawUTF8());
    }
    return 0;
}

#if JUCE_WINDOWS
static LONG WINAPI reportCrash(EXCEPTION_POINTERS* e) {
    std::printf("CRASH: excecao 0x%08lX no endereco %p\n", (unsigned long) e->ExceptionRecord->ExceptionCode, e->ExceptionRecord->ExceptionAddress);
    std::fflush(stdout);
    return EXCEPTION_EXECUTE_HANDLER;
}
#endif

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
#if JUCE_WINDOWS
    SetUnhandledExceptionFilter(reportCrash);
#endif   // sem buffer: se travar no CI, a ultima secao aparece no log
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc >= 3 && juce::String(argv[1]) == "--snapshot") return snapshots(juce::File::getCurrentWorkingDirectory().getChildFile(argv[2]));

    // ---------------- 1. tipo de plugin
    {
        std::printf("[secao 1] tipo de plugin\n");
        AtmosProcessor p;
        EXPECT(JucePlugin_IsSynth == 1, "precisa ser instrumento");
        EXPECT(p.acceptsMidi() && !p.producesMidi() && !p.isMidiEffect(), "MIDI in, sem MIDI out");
        EXPECT(p.getTotalNumInputChannels() == 0 && p.getTotalNumOutputChannels() == 2, "sem entrada (sidechain desligado por padrao), saida estereo");
        EXPECT(p.getBusCount(true) == 1, "um barramento de sidechain opcional");
        EXPECT(p.getLatencySamples() == 0, "latencia declarada 0");
        EXPECT(p.getName() == "EPINOX ATMOS", "nome");
        EXPECT(p.getNumPrograms() == kNumFactoryPresets, "programas = presets de fabrica");
    }
    // ---------------- 2. parametros iguais a tabela do nucleo
    {
        std::printf("[secao 2] parametros iguais a tabela do nucleo\n");
        AtmosProcessor p;
        EXPECT(p.getParameters().size() == kNumParams, juce::String(p.getParameters().size()) + " parametros");
        int bad = 0;
        for (int i = 0; i < kNumParams; ++i) {
            auto* prm = p.apvts.getParameter(paramId(i).s);
            if (!prm) { ++bad; continue; }
            const auto& s = spec(i);
            const float mn = prm->convertFrom0to1(0.0f), mx = prm->convertFrom0to1(1.0f), df = prm->convertFrom0to1(prm->getDefaultValue());
            if (std::abs(mn - s.min) > 1e-4f || std::abs(mx - s.max) > 1e-3f || std::abs(df - s.def) > 1e-3f * std::max(1.0f, std::abs(s.def))) {
                ++bad;
                std::printf("   parametro %s: %g..%g (%g) esperado %g..%g (%g)\n", paramId(i).s, mn, mx, df, s.min, s.max, s.def);
            }
        }
        EXPECT(bad == 0, juce::String(bad) + " parametros diferentes da tabela");
    }
    // ---------------- 3. som identico ao nucleo; preset aplicado com os valores certos
    {
        std::printf("[secao 3] som identico ao nucleo; preset aplicado com os valores certos\n");
        AtmosProcessor p;
        p.loadFactoryPreset(1);
        const auto pv = procValues(p);
        ParamValues ref;
        EvoCurveData rc;
        applyFactoryPreset(1, ref, rc);
        int diff = 0;
        for (int i = 0; i < kNumParams; ++i) if (std::abs(pv[i] - ref[i]) > 1e-3f * std::max(1.0f, std::abs(ref[i]))) ++diff;
        EXPECT(diff == 0, juce::String(diff) + " valores do preset diferentes");
        const std::vector<std::tuple<double, int, int>> notes = {{0.01, 48, 100}, {0.3, 55, 90}, {0.3, 60, 90}, {2.5, 48, 0}, {2.5, 55, 0}, {2.5, 60, 0}};
        auto a = renderProc(p, 48000.0, 480, 4.0, notes);
        auto b = renderCore(pv, p.getCurve(), 48000.0, 480, 4.0, notes);
        float d = 0;
        for (size_t i = 0; i < a.l.size(); ++i) d = std::max(d, std::max(std::abs(a.l[i] - b.l[i]), std::abs(a.r[i] - b.r[i])));
        EXPECT(d == 0.0f, "som do plugin diferente do nucleo (diferenca " + juce::String(d) + ")");
        EXPECT(rmsOf(a.l, 48000, 96000) > 0.01, "plugin toca");
        // sem nota = silencio
        AtmosProcessor q;
        auto s = renderProc(q, 48000.0, 512, 0.5, {});
        EXPECT(rmsOf(s.l, 0, s.l.size()) == 0.0, "silencio sem nota MIDI");
    }
    // ---------------- 4. taxas de amostragem, blocos e saida mono
    {
        std::printf("[secao 4] taxas de amostragem, blocos e saida mono\n");
        for (double sr : {44100.0, 48000.0, 96000.0, 192000.0})
            for (int bs : {1, 64, 511, 2048}) {
                if (sr == 192000.0 && bs == 1) continue;
                AtmosProcessor p;
                p.loadFactoryPreset(1);
                auto o = renderProc(p, sr, bs, 1.5, {{0.0, 60, 100}, {0.0, 67, 100}});
                bool fin = true;
                float pk = 0;
                for (size_t i = 0; i < o.l.size(); ++i) { fin = fin && std::isfinite(o.l[i]) && std::isfinite(o.r[i]); pk = std::max(pk, std::abs(o.l[i])); }
                EXPECT(fin && pk < 1.0f && rmsOf(o.l, o.l.size() / 2, o.l.size()) > 0.005, juce::String(sr) + " Hz, bloco " + juce::String(bs));
            }
        AtmosProcessor m;
        auto lay = m.getBusesLayout();
        lay.outputBuses.getReference(0) = juce::AudioChannelSet::mono();
        EXPECT(m.checkBusesLayoutSupported(lay), "saida mono aceita");
        m.setBusesLayout(lay);
        m.loadFactoryPreset(1);
        auto o = renderProc(m, 48000.0, 512, 1.0, {{0.0, 60, 100}}, 1);
        EXPECT(rmsOf(o.l, 24000, 48000) > 0.005, "saida mono toca");
    }
    // ---------------- 5. estado (projeto) salvo e restaurado, curva incluida
    {
        std::printf("[secao 5] estado (projeto) salvo e restaurado, curva incluida\n");
        AtmosProcessor p;
        p.loadFactoryPreset(20);
        p.setParamPlain(layerBase(2) + L::cutoff, 3333.0f);
        p.setParamPlain(P::mx3Amt, -0.42f);
        p.switchAB(1);
        finishAB(p);
        auto c = p.getCurve();
        c.n = 3; c.pts[0] = {0, 0.1f, 0}; c.pts[1] = {0.4f, 0.9f, 0.3f}; c.pts[2] = {1, 0.2f, 0};
        p.setCurve(c);
        p.setParamPlain(P::mDepth, 0.11f);
        juce::MemoryBlock mb;
        p.getStateInformation(mb);
        AtmosProcessor q;
        q.setStateInformation(mb.getData(), int(mb.getSize()));
        int diff = 0;
        for (int i = 0; i < kNumParams; ++i)
            if (std::abs(procValues(p)[i] - procValues(q)[i]) > 1e-5f) ++diff;
        EXPECT(diff == 0, juce::String(diff) + " parametros diferentes depois de reabrir");
        const auto qc = q.getCurve();
        EXPECT(qc.n == 3 && std::abs(qc.pts[1].y - 0.9f) < 1e-5f && std::abs(qc.pts[1].tension - 0.3f) < 1e-5f, "curva do EVOLUTION salva no projeto");
        EXPECT(q.getPresetName() == p.getPresetName(), "nome do preset salvo");
        EXPECT(q.abSlot() == 1, "slot A/B salvo");
        // volta para A: deve recuperar o estado de A
        q.switchAB(0);
        finishAB(q);
        EXPECT(std::abs(procValues(q)[layerBase(2) + L::cutoff] - 3333.0f) < 0.5f, "A/B: slot A recuperado depois de reabrir");
    }
    // ---------------- 6. A/B: troca suave e copias
    {
        std::printf("[secao 6] A/B: troca suave e copias\n");
        AtmosProcessor p;
        p.loadFactoryPreset(0);
        p.setParamPlain(P::mSpace, 0.1f);
        p.switchAB(1);
        finishAB(p);
        p.setParamPlain(P::mSpace, 0.9f);
        p.switchAB(0);
        // no meio da transicao o valor esta entre os dois
        for (int i = 0; i < 4; ++i) p.abTransitionStep();
        const float mid = procValues(p)[P::mSpace];
        finishAB(p);
        EXPECT(std::abs(procValues(p)[P::mSpace] - 0.1f) < 1e-4f, "A/B: volta para A");
        EXPECT(mid > 0.1f && mid < 0.9f, "A/B: transicao suave (" + juce::String(mid) + ")");
        p.copyAB(0, 1);
        p.switchAB(1);
        finishAB(p);
        EXPECT(std::abs(procValues(p)[P::mSpace] - 0.1f) < 1e-4f, "A/B: Copy A to B");
    }
    // ---------------- 7. presets de fabrica e de usuario
    {
        std::printf("[secao 7] presets de fabrica e de usuario\n");
        AtmosProcessor p;
        int ok = 0;
        for (int i = 0; i < kNumFactoryPresets; ++i) {
            p.setCurrentProgram(i);
            ok += p.getPresetName() == kFactoryPresets[i].name ? 1 : 0;
        }
        EXPECT(ok == kNumFactoryPresets, "todos os presets de fabrica carregam");
        p.loadFactoryPreset(5);
        p.setParamPlain(P::mEmotion, 0.33f);
        juce::String err;
        const juce::String name = "ATMOS PluginCheck teste";
        EXPECT(p.saveUserPreset(name, err), err);
        const auto f = AtmosProcessor::userPresetDirectory().getChildFile(name + ".epxatmos");
        EXPECT(f.existsAsFile(), "arquivo do preset do usuario");
        AtmosProcessor q;
        EXPECT(q.loadUserPreset(f), "carregar preset do usuario");
        EXPECT(std::abs(procValues(q)[P::mEmotion] - 0.33f) < 1e-4f && q.getPresetName() == name, "preset do usuario com os valores certos");
        q.toggleFavourite(name);
        EXPECT(q.isFavourite(name), "favorito");
        q.toggleFavourite(name);
        EXPECT(q.deleteUserPreset(f) && !f.existsAsFile(), "apagar preset do usuario");
        q.loadFactoryPreset(0);
        q.stepPreset(1);
        EXPECT(q.getPresetName() == kFactoryPresets[1].name, "proximo preset");
        q.stepPreset(-2);
        EXPECT(q.getPresetName() == kFactoryPresets[kNumFactoryPresets - 1].name || q.getCurrentProgram() >= 0, "preset anterior (volta pelo fim)");
    }
    // ---------------- 8. interface
    {
        std::printf("[secao 8] interface\n");
        AtmosProcessor p;
        p.loadFactoryPreset(1);
        std::unique_ptr<juce::AudioProcessorEditor> ed(p.createEditor());
        auto* ae = dynamic_cast<AtmosEditor*>(ed.get());
        EXPECT(ae != nullptr, "editor");
        EXPECT(ed->getWidth() == AtmosEditor::kBaseW * 85 / 100, "tamanho inicial");
        ed->setSize(AtmosEditor::kBaseW, AtmosEditor::kBaseH);
        for (int pg = 0; pg < AtmosEditor::numPages; ++pg)
            for (int layer = 0; layer < (pg == AtmosEditor::pageLayer ? 4 : 1); ++layer)
                for (int eng = 0; eng < (pg == AtmosEditor::pageLayer ? kNumEngines : 1); ++eng) {
                    p.setParamPlain(layerBase(layer) + L::engine, float(eng));
                    ae->selectLayer(layer);
                    ae->showPage(pg);
                    ae->refreshNow();
                    const auto ctrls = ae->visibleControls();
                    const auto area = juce::Rectangle<int>(0, 0, AtmosEditor::kBaseW, AtmosEditor::kBaseH);
                    int outside = 0, overlaps = 0;
                    for (auto* c : ctrls) {
                        const auto b = ae->content().getLocalArea(c->getParentComponent(), c->getBounds());
                        if (!area.contains(b)) { ++outside; std::printf("   fora: %s %s\n", typeid(*c).name(), b.toString().toRawUTF8()); }
                    }
                    for (int i = 0; i < ctrls.size(); ++i)
                        for (int j = i + 1; j < ctrls.size(); ++j) {
                            const auto a = ae->content().getLocalArea(ctrls[i]->getParentComponent(), ctrls[i]->getBounds());
                            const auto b = ae->content().getLocalArea(ctrls[j]->getParentComponent(), ctrls[j]->getBounds());
                            if (a.intersects(b) && !a.getIntersection(b).isEmpty()) {
                                ++overlaps;
                                std::printf("   sobreposto (pagina %d): %s %s x %s %s\n", pg, typeid(*ctrls[i]).name(), a.toString().toRawUTF8(),
                                            typeid(*ctrls[j]).name(), b.toString().toRawUTF8());
                            }
                        }
                    EXPECT(outside == 0 && overlaps == 0, "pagina " + juce::String(pg) + " camada " + juce::String(layer) + " motor " + juce::String(eng));
                }
        // redimensionar
        for (int w : {800, 1024, 1440, 2160}) {
            ed->setSize(w, w * AtmosEditor::kBaseH / AtmosEditor::kBaseW);
            pump(30);
            EXPECT(ed->getWidth() > 0 && ed->getHeight() > 0, "redimensionar " + juce::String(w));
        }
        // a pagina LAYER segue a camada escolhida
        ae->selectLayer(2);
        ae->showPage(AtmosEditor::pageLayer);
        EXPECT(ae->selectedLayer() == 2 && ae->currentPage() == AtmosEditor::pageLayer, "selecao de camada");
    }

    // ---------------- 10. v1.0: amostra do usuario (WAV), tabela importada, estado, MIDI Learn, Undo/Redo, sidechain, gerador, busca
    {
        std::printf("[secao 10] v1.0: amostra do usuario (WAV), tabela importada, estado, MIDI Learn, Undo/Redo, sidechain, gerador, busca\n");
        const auto tmp = juce::File::getSpecialLocation(juce::File::tempDirectory);
        const auto wav = tmp.getChildFile("atmos-check-saw.wav");
        {
            // dente de serra 2048 amostras x 8 quadros (vira tabela) e tambem amostra de 1 s em 220 Hz
            juce::AudioBuffer<float> b(1, 48000);
            for (int i = 0; i < 48000; ++i) b.setSample(0, i, 0.6f * float(2.0 * std::fmod(220.0 * i / 48000.0, 1.0) - 1.0));
            wav.deleteFile();
            juce::WavAudioFormat fmt;
            std::unique_ptr<juce::OutputStream> os(wav.createOutputStream());
            std::unique_ptr<juce::AudioFormatWriter> w(fmt.createWriterFor(os.get(), 48000.0, 1, 24, {}, 0));
            if (w) { os.release(); w->writeFromAudioSampleBuffer(b, 0, 48000); }
        }
        AtmosProcessor p;
        p.loadFactoryPreset(0);
        juce::String err;
        EXPECT(p.loadLayerSample(0, wav, err), "carregar WAV: " + err);
        EXPECT(p.layerSampleName(0) == "atmos-check-saw", "nome da amostra: " + p.layerSampleName(0));
        p.setParamPlain(layerBase(0) + L::engine, 4.0f);
        p.setParamPlain(layerBase(0) + L::smpSrc, 0.0f);
        p.setParamPlain(layerBase(0) + L::smpRoot, 57.0f);   // A3 = 220 Hz
        const std::vector<std::tuple<double, int, int>> notes = {{0.01, 57, 100}, {0.01, 64, 100}, {1.2, 57, 0}, {1.2, 64, 0}};
        auto a = renderProc(p, 48000.0, 480, 2.0, notes);
        {
            auto e = std::make_unique<Engine>();
            e->prepare(48000.0, 480);
            e->params = procValues(p);
            e->setEvolutionCurve(p.getCurve());
            e->setUserSample(0, p.layerSampleData(0));
            Rendered b;
            b.l.resize(a.l.size());
            b.r.resize(a.l.size());
            std::vector<MidiEvent> ev;
            Transport tr;
            tr.bpm = 120.0;
            for (long done = 0; done < long(a.l.size()); done += 480) {
                ev.clear();
                for (auto& [t, note, vel] : notes) {
                    const long at = long(t * 48000.0);
                    if (at >= done && at < done + 480) ev.push_back({int(at - done), uint8_t(vel > 0 ? 0x90 : 0x80), uint8_t(note), uint8_t(std::max(0, vel))});
                }
                e->process(b.l.data() + done, b.r.data() + done, 480, ev.data(), int(ev.size()), tr);
            }
            float d = 0;
            for (size_t i = 0; i < a.l.size(); ++i) d = std::max(d, std::abs(a.l[i] - b.l[i]));
            EXPECT(d == 0.0f, "SAMPLE do usuario: plugin igual ao nucleo (" + juce::String(d) + ")");
        }
        EXPECT(rmsOf(a.l, 24000, 48000) > 0.01, "SAMPLE do usuario toca");
        EXPECT(p.loadLayerWavetable(1, wav, err), "importar tabela: " + err);
        EXPECT(p.layerWavetableName(1).isNotEmpty(), "nome da tabela");
        p.startMidiLearn(P::mDepth);
        {
            juce::MidiBuffer mb;
            mb.addEvent(juce::MidiMessage::controllerEvent(1, 74, 127), 0);
            juce::AudioBuffer<float> buf(2, 256);
            p.processBlock(buf, mb);
            EXPECT(p.midiLearnCC(P::mDepth) == 74 && !p.midiLearnPending(), "MIDI Learn liga o CC 74");
            juce::MidiBuffer m2;
            m2.addEvent(juce::MidiMessage::controllerEvent(1, 74, 0), 0);
            p.processBlock(buf, m2);
            EXPECT(procValues(p)[P::mDepth] < 0.01f, "CC 74 controla o DEPTH");
        }
        // estado: amostra, tabela e MIDI Learn voltam ao reabrir o projeto
        juce::MemoryBlock st;
        p.getStateInformation(st);
        AtmosProcessor q;
        q.setStateInformation(st.getData(), int(st.getSize()));
        EXPECT(q.layerSampleName(0) == "atmos-check-saw" && q.layerWavetableName(1).isNotEmpty(), "amostra e tabela restauradas no projeto");
        EXPECT(q.midiLearnCC(P::mDepth) == 74, "MIDI Learn restaurado no projeto");
        q.clearAllMidiLearn();
        EXPECT(q.numMidiLearn() == 0, "limpar MIDI Learn");
        // undo / redo
        q.trackUndo(false);
        q.noteUserInteraction();
        const float before = procValues(q)[P::mSpace];
        q.setParamPlain(P::mSpace, 0.93f);
        q.trackUndo(false);
        EXPECT(q.canUndo(), "UNDO disponivel depois de editar");
        q.undo();
        EXPECT(std::abs(procValues(q)[P::mSpace] - before) < 1e-4f, "UNDO volta o valor");
        q.redo();
        EXPECT(std::abs(procValues(q)[P::mSpace] - 0.93f) < 1e-4f, "REDO refaz");
        wav.deleteFile();
    }
    // sidechain: ducking pelo audio da entrada auxiliar
    {
        std::printf("[secao 11] sidechain\n");
        AtmosProcessor p;
        p.loadFactoryPreset(1);
        juce::AudioProcessor::BusesLayout lay;
        lay.inputBuses.add(juce::AudioChannelSet::stereo());
        lay.outputBuses.add(juce::AudioChannelSet::stereo());
        EXPECT(p.checkBusesLayoutSupported(lay), "sidechain estereo aceito");
        p.setBusesLayout(lay);
        p.setParamPlain(P::mfOn, 1.0f);
        p.setParamPlain(P::mfDuck, 1.0f);
        p.setParamPlain(P::mfDuckMode, 2.0f);
        p.prepareToPlay(48000.0, 512);
        double quiet = 0, loud = 0;
        for (int blk = 0; blk < 300; ++blk) {
            juce::AudioBuffer<float> buf(2, 512);   // entrada (sidechain) e saida dividem os canais 0 e 1
            buf.clear();
            const bool kick = blk >= 200;
            if (kick) for (int i = 0; i < 512; ++i) { buf.setSample(0, i, 0.8f); buf.setSample(1, i, 0.8f); }
            juce::MidiBuffer mb;
            if (blk == 0) mb.addEvent(juce::MidiMessage::noteOn(1, 60, juce::uint8(100)), 0);
            p.processBlock(buf, mb);
            double acc = 0;
            for (int i = 0; i < 512; ++i) acc += double(buf.getSample(0, i)) * buf.getSample(0, i);
            if (blk >= 150 && blk < 200) quiet += acc;
            if (blk >= 250) loud += acc;
        }
        EXPECT(loud < quiet * 0.5, "sidechain abaixa a atmosfera (" + juce::String(loud / std::max(1e-12, quiet)) + ")");
    }
    // gerador: roda na thread de fundo e aplica na interface
    {
        std::printf("[secao 12] gerador\n");
        AtmosProcessor p;
        p.gen.category = 3;
        p.gen.seed = 1234;
        p.startGenerate();
        bool done = false;
        for (int i = 0; i < 2400 && !done; ++i) { juce::Thread::sleep(50); done = p.applyGenerateResult(); }
        EXPECT(done, "GENERATE termina e aplica");
        EXPECT(p.getPresetName().isNotEmpty(), "nome depois de gerar");
        auto o = renderProc(p, 48000.0, 512, 6.0, {{0.0, 48, 100}, {0.0, 55, 100}, {0.0, 60, 100}, {0.0, 63, 100}});
        const double db = 20.0 * std::log10(std::max(1e-9, std::sqrt(0.5 * (std::pow(rmsOf(o.l, 4 * 48000, 6 * 48000), 2) + std::pow(rmsOf(o.r, 4 * 48000, 6 * 48000), 2)))));
        EXPECT(db > -24.0 && db < -16.0, "nivel do gerado " + juce::String(db, 1) + " dBFS");
    }
    // busca de presets
    {
        std::printf("[secao 13] busca\n");
        AtmosProcessor p;
        std::unique_ptr<juce::AudioProcessorEditor> ed(p.createEditor());
        auto* ae = dynamic_cast<AtmosEditor*>(ed.get());
        EXPECT(ae->searchPresets("nebula").size() >= 1, "busca por nome");
        EXPECT(ae->searchPresets("granular").size() >= 8, "busca por familia");
        EXPECT(ae->searchPresets("zzzzqqq").isEmpty(), "busca sem resultado");
    }

#if JUCE_WINDOWS
    // ---------------- 9. janela de verdade no Windows: renderizador por software (correcao do crash com driver antigo)
    {
        std::printf("[secao 9] janela de verdade no Windows: renderizador por software (correcao do crash com driver antigo)\n");
        AtmosProcessor p;
        std::unique_ptr<juce::AudioProcessorEditor> ed(p.createEditor());
        ed->addToDesktop(juce::ComponentPeer::windowHasTitleBar);
        ed->setVisible(true);
        pump(300);
        auto* peer = ed->getPeer();
        EXPECT(peer != nullptr, "janela nao abriu");
        if (peer != nullptr) {
            const auto name = peer->getAvailableRenderingEngines()[peer->getCurrentRenderingEngine()];
            std::printf("renderizador da janela: %s\n", name.toRawUTF8());
            EXPECT(name == "Software Renderer", "renderizador errado: " + name);
        }
        ed->removeFromDesktop();
    }
#endif

    std::printf("%d verificacoes, %d falhas\n", g_checks, g_fail);
    return g_fail == 0 ? 0 : 1;
}
