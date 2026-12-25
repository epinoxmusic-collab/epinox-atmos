// EPINOX ATMOS - processador do plugin (camada JUCE). O som vem do nucleo `atmos::Engine` (include/atmos).
#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include <array>
#include <atomic>
#include <vector>

#include "atmos/Engine.h"
#include "atmos/Presets.h"

class AtmosProcessor final : public juce::AudioProcessor, private juce::Timer {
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

    atmos::Engine engine;
    std::array<juce::RangedAudioParameter*, atmos::kNumParams> params{};
    std::array<std::atomic<float>*, atmos::kNumParams> raw{};
    std::vector<atmos::MidiEvent> midiEvents;
    std::atomic<float> cpu{0.0f};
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
