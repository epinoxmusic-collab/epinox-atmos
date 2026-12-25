// EPINOX ATMOS - interface (segue docs/mockup-atmos.png). Tudo desenhado em 1440 x 810 e escalado por inteiro.
#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include <memory>
#include <vector>

#include "PluginProcessor.h"

namespace ui {

using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
using ComboAtt = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

class AtmosLook final : public juce::LookAndFeel_V4 {
public:
    AtmosLook();
    void drawRotarySlider(juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawLinearSlider(juce::Graphics&, int x, int y, int w, int h, float pos, float minP, float maxP, juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    void drawComboBox(juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override;
    void positionComboBoxText(juce::ComboBox&, juce::Label&) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getTextButtonFont(juce::TextButton&, int h) override;
    juce::Font getLabelFont(juce::Label&) override;
    juce::Label* createSliderTextBox(juce::Slider&) override;
    void drawPopupMenuBackground(juce::Graphics&, int w, int h) override;
};

juce::Font uiFont(float size, bool bold = false, float kerning = 0.0f);

// Knob do mockup: disco escuro, arco verde neon com brilho, nome e valor embaixo (valor editavel com duplo clique)
class Knob final : public juce::Component {
public:
    Knob(AtmosProcessor& p, int paramIndex, const juce::String& label, const juce::String& tip);
    void attachTo(int paramIndex);
    void resized() override;
    void paint(juce::Graphics&) override;
    int paramIndex() const { return pid; }
    juce::Slider slider;
    juce::Label value;
    bool dimmed = false;
private:
    AtmosProcessor& proc;
    int pid;
    juce::String name;
    std::unique_ptr<SliderAtt> att;
    void refreshValue();
};

class Toggle final : public juce::TextButton {
public:
    Toggle(AtmosProcessor& p, int paramIndex, const juce::String& text, const juce::String& tip);
    void attachTo(int paramIndex);
    int paramIndex() const { return pid; }
private:
    AtmosProcessor& proc;
    int pid;
    std::unique_ptr<ButtonAtt> att;
};

class Choice final : public juce::ComboBox {
public:
    Choice(AtmosProcessor& p, int paramIndex, const juce::String& tip);
    void attachTo(int paramIndex);
    int paramIndex() const { return pid; }
private:
    AtmosProcessor& proc;
    int pid;
    std::unique_ptr<ComboAtt> att;
};

// ------------------------------------------------------------------ paineis especiais
class ModeList final : public juce::Component {
public:
    explicit ModeList(AtmosProcessor& p) : proc(p) {}
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    int shown = -1;
private:
    AtmosProcessor& proc;
};

class LayerList final : public juce::Component {
public:
    explicit LayerList(AtmosProcessor& p) : proc(p) {}
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    std::function<void(int)> onSelect;
    int selected = 0;
private:
    AtmosProcessor& proc;
    int dragLayer = -1;
    juce::Rectangle<float> rowArea(int l) const;
    juce::Rectangle<float> barArea(int l) const;
};

class CurveEditor final : public juce::Component, public juce::SettableTooltipClient {
public:
    explicit CurveEditor(AtmosProcessor& p) : proc(p) {}
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
private:
    AtmosProcessor& proc;
    int drag = -1;
    bool tensionDrag = false;
    float tensionStartY = 0, tensionStart = 0;
    juce::Point<float> toScreen(float x, float y) const;
    juce::Point<float> fromScreen(juce::Point<float> p) const;
    int hit(juce::Point<float> p) const;
};

class Nebula final : public juce::Component {
public:
    explicit Nebula(AtmosProcessor& p);
    void paint(juce::Graphics&) override;
    void tick();   // chamado pelo timer do editor
private:
    AtmosProcessor& proc;
    juce::Image field;
    double t = 0.0;
    struct Particle { float x, y, vx, vy, life, size; };
    std::vector<Particle> particles;
    juce::Random rng{1977};
    int frame = 0;
    void renderField(int w, int h);
};

class FilterGraph final : public juce::Component, public juce::SettableTooltipClient {
public:
    FilterGraph(AtmosProcessor& p, int typeParam, int cutoffParam, int resoParam) : proc(p), tp(typeParam), cp(cutoffParam), rp(resoParam) {}
    void setParams(int typeParam, int cutoffParam, int resoParam) { tp = typeParam; cp = cutoffParam; rp = resoParam; key = -1; repaint(); }
    void paint(juce::Graphics&) override;
    void refresh();
private:
    AtmosProcessor& proc;
    int tp, cp, rp;
    float key = -1;
    std::vector<float> mag;
};

class MotionTrace final : public juce::Component, public juce::SettableTooltipClient {
public:
    explicit MotionTrace(AtmosProcessor& p) : proc(p) { for (auto& h : hist) h.fill(0.0f); }
    void paint(juce::Graphics&) override;
    void push();
private:
    AtmosProcessor& proc;
    std::array<std::array<float, 96>, 4> hist{};
    int w = 0;
};

class LfoView final : public juce::Component {
public:
    LfoView(AtmosProcessor& p) : proc(p) {}
    void paint(juce::Graphics&) override;
    int lfo = 0;
private:
    AtmosProcessor& proc;
};

class MatrixPanel final : public juce::Component {
public:
    explicit MatrixPanel(AtmosProcessor& p);
    void resized() override;
    void paint(juce::Graphics&) override;
    void refresh();
    juce::TextButton addButton{"+"}, upButton{"^"}, downButton{"v"};
    int firstRow = 0;
    std::vector<juce::Component*> controls();
private:
    AtmosProcessor& proc;
    struct Row {
        std::unique_ptr<Toggle> on;
        std::unique_ptr<Choice> src, dst;
        std::unique_ptr<juce::Slider> amt;
        std::unique_ptr<SliderAtt> amtAtt;
        std::unique_ptr<juce::TextButton> remove;
    };
    std::array<Row, atmos::kMatrixSlots> rows;
    std::vector<int> visibleSlots() const;
};

}  // namespace ui

class AtmosEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    static constexpr int kBaseW = 1440, kBaseH = 810;
    explicit AtmosEditor(AtmosProcessor&);
    ~AtmosEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

    // para o validador
    enum Page { pageNebula = 0, pageLayer, pageMod, pageFx, pageVoice, numPages };
    void showPage(int page);
    int currentPage() const { return page; }
    void selectLayer(int layer);
    int selectedLayer() const { return layerSel; }
    juce::Array<juce::Component*> visibleControls();
    juce::Component& content() { return root; }
    void refreshNow() { timerCallback(); }   // para as imagens do validador (sem timers)

private:
    void timerCallback() override;
    void layoutPages();
    void buildLayerPage();
    void updateLayerPageVisibility();
    void showPresetMenu();
    void savePresetAs(const juce::String& suggestion);
    void updateEnvLfoAttachments();

    AtmosProcessor& proc;
    ui::AtmosLook look;
    juce::TooltipWindow tooltips{this, 600};
    juce::Image logo;

    // tudo fica dentro de `root` (1440 x 810), escalado para o tamanho da janela
    struct Root final : juce::Component {
        AtmosEditor* ed = nullptr;
        void paint(juce::Graphics& g) override { ed->paintRoot(g); }
    } root;
    void paintRoot(juce::Graphics&);

    // coluna esquerda
    ui::ModeList modes{proc};
    ui::LayerList layers{proc};
    juce::TextButton addLayer{"+"};
    // centro
    juce::TextButton engSynth{"SYNTH"}, engNoise{"NOISE"};
    std::array<juce::TextButton, numPages> pageTabs;
    ui::Nebula nebula{proc};
    // paginas
    std::array<juce::Component, numPages> pages;
    int page = pageNebula;
    int layerSel = 0;
    std::vector<std::unique_ptr<juce::Component>> owned;
    std::vector<ui::Knob*> layerKnobs;        // knobs da pagina LAYER (reatados ao trocar de camada)
    std::vector<ui::Toggle*> layerToggles;
    std::vector<ui::Choice*> layerChoices;
    std::vector<juce::Component*> synthOnly, noiseOnly;
    std::unique_ptr<ui::FilterGraph> layerFilterGraph;
    ui::Knob* delayTimeKnob = nullptr;
    // direita
    ui::CurveEditor curve{proc};
    std::unique_ptr<ui::Toggle> evoOn, moSync;
    std::unique_ptr<ui::Knob> evoTime, evoAmount, moAmount, moSpeed, moComplex, gfCut, gfReso;
    std::unique_ptr<ui::Choice> evoCurve, evoPlay, evoTrig, evoBars, moBars, gfType;
    std::unique_ptr<ui::Toggle> evoSync;
    ui::MotionTrace motionTrace{proc};
    std::unique_ptr<ui::FilterGraph> globalGraph;
    // baixo
    juce::TextButton env1Btn{"ENV 1"}, env2Btn{"ENV 2"}, lfo1Btn{"LFO 1"}, lfo2Btn{"LFO 2"};
    int envSel = 0, lfoSel = 0;
    std::unique_ptr<ui::Knob> envA, envD, envS, envR, lfoRate, lfoDepth, lfoFade;
    std::unique_ptr<ui::Choice> lfoShape, lfoDiv;
    std::unique_ptr<ui::Toggle> lfoSync;
    ui::LfoView lfoView{proc};
    ui::MatrixPanel matrix{proc};
    juce::TextButton fxPower{""};
    std::unique_ptr<ui::Knob> fxDrive, fxChorus, fxDelay, fxReverb;
    // rodape
    juce::TextButton abA{"A"}, abB{"B"}, abMenu{"..."};
    juce::TextButton presetPrev{"<"}, presetNext{">"}, presetName{""}, presetSave{"SAVE"}, presetDup{"COPY"}, presetDel{"DEL"};
    juce::TextButton vPoly{"POLY"}, vMono{"MONO"}, vLegato{"LEGATO"}, panicBtn{"PANIC"}, stopBtn{"STOP"};
    std::unique_ptr<ui::Toggle> holdBtn;
    juce::Slider volume;
    std::unique_ptr<ui::SliderAtt> volumeAtt;
    float meterL = 0, meterR = 0;
    bool clipLed = false;
    int clipHold = 0;

    friend struct Root;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AtmosEditor)
};
