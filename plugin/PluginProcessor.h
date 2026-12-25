// EPINOX ATMOS - processador do plugin (camada JUCE). O som vem do nucleo `atmos::Engine` (include/atmos).
#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include <array>
#include <atomic>
#include <vector>

#include "atmos/Engine.h"
#include "atmos/Generator.h"
#include "atmos/Presets.h"

class AtmosProcessor final : public juce::AudioProcessor, private juce::Timer {
    struct Snapshot { std::array<float, atmos::kNumParams> v{}; atmos::EvoCurveData curve; };
public:
    AtmosProcessor();
    ~AtmosProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "EPINOX ATMOS"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }

    int getNumPrograms() override { return atmos::kNumFactoryPresets; }
    int getCurrentProgram() override { return currentFactory; }
    void setCurrentProgram(int index) override { loadFactoryPreset(index); }
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // ---------------------------------------------------------------- parametros
    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::RangedAudioParameter* param(int index) const { return params[size_t(index)]; }
    void setParamPlain(int index, float plain);   // da thread da interface, com aviso ao host

    // ---------------------------------------------------------------- curva do EVOLUTION
    atmos::EvoCurveData getCurve() const { return curve; }
    void setCurve(const atmos::EvoCurveData& c);   // thread da interface

    // ---------------------------------------------------------------- presets
    void loadFactoryPreset(int index);
    juce::String getPresetName() const { return presetName; }
    static juce::File userPresetDirectory();
    juce::Array<juce::File> userPresetFiles() const;
    bool saveUserPreset(const juce::String& name, juce::String& error);
    bool loadUserPreset(const juce::File& f);
    bool deleteUserPreset(const juce::File& f);
    bool exportPreset(const juce::File& f);
    juce::String currentUserPresetPath() const { return userPresetPath; }
    bool isFavourite(const juce::String& name) const;
    void toggleFavourite(const juce::String& name);
    juce::StringArray favourites() const { return favs; }
    void stepPreset(int delta);   // anterior / proximo (fabrica + usuario)

    // ---------------------------------------------------------------- A/B
    int abSlot() const { return activeAB; }
    void switchAB(int slot);   // guarda o estado atual no slot ativo e vai para o outro (transicao suave)
    void copyAB(int from, int to);
    void resetAB();
    bool abTransitionStep();   // um passo da transicao suave (o timer chama; o validador tambem)

    // ---------------------------------------------------------------- comandos
    void panic() { engine.requestPanic(); }
    void stopDrone() { engine.requestStop(); }
    const atmos::VisData& vis() const { return engine.vis; }
    int visualQuality() const { return visQuality; }
    void setVisualQuality(int q) { visQuality = juce::jlimit(0, 2, q); }

    // ---------------------------------------------------------------- SAMPLE / WAVETABLE do usuario (WAV, AIFF, FLAC...)
    bool loadLayerSample(int layer, const juce::File& f, juce::String& error);
    bool loadLayerWavetable(int layer, const juce::File& f, juce::String& error);
    juce::String layerSampleName(int layer) const;
    juce::String layerWavetableName(int layer) const;
    juce::String layerSamplePath(int layer) const { return samplePath[size_t(juce::jlimit(0, 3, layer))]; }
    const atmos::SampleData* layerSampleData(int layer) const { return userSamples[size_t(juce::jlimit(0, 3, layer))].get(); }

    // ---------------------------------------------------------------- MIDI LEARN
    void startMidiLearn(int paramIndex) { learnParam.store(paramIndex); }
    void clearMidiLearn(int paramIndex);
    void clearAllMidiLearn();
    int midiLearnCC(int paramIndex) const;   // -1 = sem CC
    bool midiLearnPending() const { return learnParam.load() >= 0; }
    int numMidiLearn() const;

    // ---------------------------------------------------------------- UNDO / REDO (edicoes na interface)
    void noteUserInteraction() { lastInteraction = juce::Time::getMillisecondCounterHiRes(); }
    void trackUndo(bool mouseDown);   // chamado pelo timer da interface
    bool canUndo() const { return !undoStack.empty(); }
    bool canRedo() const { return !redoStack.empty(); }
    void undo();
    void redo();

    // ---------------------------------------------------------------- ATMOS GENERATOR (em segundo plano)
    struct GenSettings {
        int category = 0, seed = 1;
        float variation = 1.0f, complexity = 0.5f, intensity = 0.5f;
        bool tonality = false, preserveLayers = false, preserveEffects = false, preservePitch = false;
        bool lockMacros = false, lockEvolution = false, lockFilters = false, lockEnvelopes = false, lockMotion = false;
    } gen;
    void startGenerate();
    bool isGenerating() const { return generating.load(); }
    bool applyGenerateResult();   // a interface chama no timer; true quando aplicou

    // ---------------------------------------------------------------- v1.1
    // RANDOM por secao (mesma thread de fundo do gerador; o resultado entra pelo applyGenerateResult)
    void startRandomize(unsigned sections, float amount, int seed);
    // MORPH A/B: valores do outro slot (para o audio misturar)
    void refreshMorphOther();
    // GRAVAR A ATMOSFERA: grava a saida (comeca quando o som comeca) e carrega como amostra da camada
    void startResample(int layer, double seconds);
    void cancelResample() { recState.store(0); }
    int resampleState() const { return recState.load(); }   // 0 parado, 1 esperando som, 2 gravando, 3 pronto
    float resampleProgress() const { return recTarget > 0 ? float(recPos.load()) / float(recTarget) : 0.0f; }
    bool pollResample(juce::String& error);   // a interface chama no timer; true quando carregou
    juce::File lastResampleFile() const { return lastResample; }
    // EDITOR DE WAVETABLE
    std::vector<std::vector<float>> wavetableFrames(int layer) const;   // quadros (2048 amostras) da tabela da camada
    bool saveEditedWavetable(int layer, const std::vector<std::vector<float>>& frames, const juce::String& name, juce::String& error);
    // NAVEGADOR DE PRESETS: estrelas, tags e notas (arquivo preset-meta.xml na pasta de presets)
    int presetStars(const juce::String& name) const;
    void setPresetStars(const juce::String& name, int stars);
    juce::StringArray presetTags(const juce::String& name) const;   // da fabrica + as do usuario
    juce::StringArray userTags(const juce::String& name) const;
    void setUserTags(const juce::String& name, const juce::StringArray& tags);
    juce::String presetNote(const juce::String& name) const;
    void setPresetNote(const juce::String& name, const juce::String& note);
    juce::StringArray allTags() const;
    // tamanho da janela (lembrado em todos os projetos)
    float uiScale() const { return uiScaleValue; }
    void setUiScale(float s);

    // para o validador: processa com o nucleo (som identico)
    atmos::Engine& coreEngine() { return engine; }
    float cpuLoad() const { return cpu.load(std::memory_order_relaxed); }

private:
    void timerCallback() override;
    juce::ValueTree snapshotState();
    void applyState(const juce::ValueTree& st, bool smooth);
    void writeCurve(juce::ValueTree& st) const;
    void readCurve(const juce::ValueTree& st);
    void loadFavourites();
    void saveFavourites() const;
    Snapshot takeSnapshot() const;
    void restoreSnapshot(const Snapshot& s);
    void retire(std::unique_ptr<atmos::SampleData> d);
    void retire(std::unique_ptr<atmos::Wavetable> t);
    struct Cleanup final : juce::Timer {
        AtmosProcessor* owner = nullptr;
        void timerCallback() override;
    } cleanup;
    friend struct Cleanup;

    atmos::Engine engine;
    std::array<juce::RangedAudioParameter*, atmos::kNumParams> params{};
    std::array<std::atomic<float>*, atmos::kNumParams> raw{};
    std::vector<atmos::MidiEvent> midiEvents;
    std::atomic<float> cpu{0.0f};
    std::vector<float> sideL, sideR;   // copia do sidechain (o buffer de entrada vira saida)
    // amostras/tabelas do usuario: so a interface troca; as antigas ficam vivas ate o audio parar de usar
    std::array<std::unique_ptr<atmos::SampleData>, 4> userSamples;
    std::array<std::unique_ptr<atmos::Wavetable>, 4> userTables;
    std::array<juce::String, 4> samplePath, tablePath;
    struct Retired { std::unique_ptr<atmos::SampleData> s; std::unique_ptr<atmos::Wavetable> t; double when = 0; };
    std::vector<Retired> retired;
    // MIDI LEARN
    std::array<std::atomic<int>, 128> ccMap{};   // CC -> indice do parametro (-1 = livre)
    std::atomic<int> learnParam{-1};
    // UNDO
    Snapshot committed;
    std::vector<Snapshot> undoStack, redoStack;
    double lastInteraction = 0;
    bool restoring = false;
    // GENERATOR
    std::unique_ptr<juce::Thread> genThread;
    std::atomic<bool> generating{false}, genReady{false};
    bool randomizing = false;
    atmos::GenResult genResult;
    juce::CriticalSection genLock;
    // MORPH A/B (buffer duplo: a interface escreve no livre e troca o indice)
    std::array<std::array<float, atmos::kNumParams>, 2> morphOther{};
    std::atomic<int> morphOtherIdx{0};
    // GRAVAR A ATMOSFERA
    std::vector<float> recL, recR;
    std::atomic<int> recState{0}, recPos{0};
    int recTarget = 0, recLayer = 0;
    double recRate = 48000.0;
    juce::File lastResample;
    // metadados dos presets
    juce::ValueTree meta{"PRESETMETA"};
    void loadMeta();
    void saveMeta() const;
    juce::ValueTree metaFor(const juce::String& name, bool create);
    float uiScaleValue = 0.85f;
    void updateLatency();
    void record(const float* l, const float* r, int n);
    atmos::EvoCurveData curve;
    juce::String presetName{"Epinox Default"};
    juce::String userPresetPath;
    int currentFactory = 0;
    juce::StringArray favs;
    int visQuality = 2;

    // A/B
    std::array<juce::ValueTree, 2> abState;
    int activeAB = 0;
    // transicao suave (A/B): interpola os parametros continuos em ~300 ms
    std::array<float, atmos::kNumParams> morphFrom{}, morphTo{};
    int morphStep = 0, morphSteps = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AtmosProcessor)
};
