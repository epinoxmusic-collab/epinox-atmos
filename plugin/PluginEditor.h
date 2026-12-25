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
// destino da matriz que um knob controla (-1 = nenhum): para arrastar uma fonte de modulacao ate o knob
int modDestForParam(int paramIndex);

class Knob final : public juce::Component, public juce::DragAndDropTarget {
public:
    Knob(AtmosProcessor& p, int paramIndex, const juce::String& label, const juce::String& tip);
    void attachTo(int paramIndex);
    void resized() override;
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    // ARRASTAR MODULACAO: solte ENV/LFO/EVO... aqui
    bool isInterestedInDragSource(const SourceDetails&) override;
    void itemDragEnter(const SourceDetails&) override { dropHover = true; repaint(); }
    void itemDragExit(const SourceDetails&) override { dropHover = false; repaint(); }
    void itemDropped(const SourceDetails&) override;
    void paintOverChildren(juce::Graphics&) override;
    std::function<void(int src, int dest)> onModDrop;
    int paramIndex() const { return pid; }
    juce::Slider slider;
    juce::Label value;
    bool dimmed = false;
private:
    AtmosProcessor& proc;
    int pid;
    juce::String name;
    bool dropHover = false;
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

// botao que tambem e fonte de modulacao arrastavel (ENV 1, ENV 2, LFO 1, LFO 2, EVO...)
class ModSourceButton final : public juce::TextButton {
public:
    ModSourceButton(const juce::String& text, int source) : juce::TextButton(text), src(source) {}
    void mouseDrag(const juce::MouseEvent&) override;
    int src;
};

// EDITOR DE WAVETABLE: desenhe os quadros com o mouse; SAVE grava como tabela do usuario
class WaveEditor final : public juce::Component {
public:
    explicit WaveEditor(AtmosProcessor& p);
    void open(int layer);
    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    std::function<void()> onClose;
    int frame = 0;
    std::vector<std::vector<float>> frames;
private:
    AtmosProcessor& proc;
    int layer = 0;
    juce::String tableName;
    bool dirty = false;
    juce::Point<float> last;
    juce::Rectangle<float> drawArea() const;
    juce::TextButton prev{"<"}, next{">"}, addF{"+ FRAME"}, delF{"- FRAME"}, sine{"SINE"}, smooth{"SMOOTH"}, norm{"NORMALIZE"}, morphF{"MORPH"},
        save{"SAVE"}, close{"CLOSE"};
    void drawTo(juce::Point<float> p);
};

// NAVEGADOR DE PRESETS: busca, filtros (familia, categoria, tag, estrelas, favoritos), estrelas, tags e nota de cada preset
class PresetBrowser final : public juce::Component, private juce::ListBoxModel {
public:
    explicit PresetBrowser(AtmosProcessor& p);
    void open();
    void paint(juce::Graphics&) override;
    void resized() override;
    std::function<void()> onClose, onMenu;
    juce::StringArray shown() const { return items; }
    void setFilterText(const juce::String& t) { search.setText(t, juce::dontSendNotification); rebuild(); }
private:
    int getNumRows() override { return items.size(); }
    void paintListBoxItem(int row, juce::Graphics&, int w, int h, bool selected) override;
    void selectedRowsChanged(int row) override;
    void listBoxItemDoubleClicked(int row, const juce::MouseEvent&) override;
    void rebuild();
    void showDetails();
    void load(const juce::String& name);
    AtmosProcessor& proc;
    juce::TextEditor search, tags, note;
    juce::ComboBox filter;
    juce::ListBox list{"presets", this};
    juce::TextButton loadBtn{"LOAD"}, closeBtn{"CLOSE"}, favBtn{"FAVORITO"}, menuBtn{"MAIS..."};
    std::array<juce::TextButton, 5> starBtn;
    juce::StringArray items;
    juce::String current;
};

// grafico do SPECTRAL MORPH (espectro transformado, ao vivo)
class SpectrumView final : public juce::Component {
public:
    explicit SpectrumView(AtmosProcessor& p) : proc(p) {}
    void paint(juce::Graphics&) override;
private:
    AtmosProcessor& proc;
    std::array<float, 64> smooth{};
};

// nuvem do PARTICLE ENGINE (quantidade real de graos ativos)
class ParticleView final : public juce::Component {
public:
    explicit ParticleView(AtmosProcessor& p) : proc(p) {}
    void paint(juce::Graphics&) override;
    void tick() { t += 0.03f; repaint(); }
private:
    AtmosProcessor& proc;
    float t = 0.0f;
};

// barra de nivel ao vivo (tensao, ducking)
class LiveBar final : public juce::Component {
public:
    LiveBar(std::function<float()> f, juce::String l) : get(std::move(f)), label(std::move(l)) {}
    void paint(juce::Graphics&) override;
private:
    std::function<float()> get;
    juce::String label;
};

}  // namespace ui

class AtmosEditor final : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, public juce::DragAndDropContainer, private juce::Timer {
public:
    static constexpr int kBaseW = 1440, kBaseH = 810;
    explicit AtmosEditor(AtmosProcessor&);
    ~AtmosEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;

    enum Page { pageNebula = 0, pageLayer, pageMod, pageMotion, pageAdv, pageFx, pageTension, pageTonal, pageMix, pageGen, pageVoice, numPages };
    void showPage(int page);
    int currentPage() const { return page; }
    void selectLayer(int layer);
    int selectedLayer() const { return layerSel; }
    juce::Array<juce::Component*> visibleControls();
    juce::Component& content() { return root; }
    void refreshNow() { timerCallback(); }   // para as imagens do validador (sem timers)
    juce::StringArray searchPresets(const juce::String& text) const;
    // v1.1
    void assignModulation(int src, int dest);   // fonte arrastada ate um knob: usa o primeiro slot livre da matriz
    void openBrowser();
    void openWaveEditor();
    void setScale(float s);
    ui::PresetBrowser& browserComponent() { return browser; }
    ui::WaveEditor& waveEditorComponent() { return waveEditor; }

private:
    void timerCallback() override;
    void buildLayerPage();
    void buildPages();
    void updateLayerPageVisibility();
    void showPresetMenu();
    void showSearch();
    void savePresetAs(const juce::String& suggestion);
    void updateEnvLfoAttachments();
    void chooseFile(bool wavetable);

    AtmosProcessor& proc;
    ui::AtmosLook look;
    juce::TooltipWindow tooltips{this, 600};
    juce::Image logo;

    struct Root final : juce::Component {
        AtmosEditor* ed = nullptr;
        void paint(juce::Graphics& g) override { ed->paintRoot(g); }
    } root;
    void paintRoot(juce::Graphics&);

    std::vector<std::unique_ptr<juce::Component>> owned;
    template <typename T> T* own(T* c) { owned.emplace_back(c); return c; }
    ui::Knob* knob(juce::Component& parent, int pid, const juce::String& name, const juce::String& tip, juce::Rectangle<int> b);
    ui::Toggle* toggle(juce::Component& parent, int pid, const juce::String& txt, const juce::String& tip, juce::Rectangle<int> b);
    ui::Choice* choice(juce::Component& parent, int pid, const juce::String& tip, juce::Rectangle<int> b);
    juce::TextButton* button(juce::Component& parent, const juce::String& txt, const juce::String& tip, juce::Rectangle<int> b, std::function<void()> fn);
    juce::Label* label(juce::Component& parent, const juce::String& txt, juce::Rectangle<int> b, float size = 12.0f);

    // esquerda
    ui::ModeList modes{proc};
    ui::LayerList layers{proc};
    // centro
    std::array<juce::TextButton, 5> engTabs;
    std::array<juce::TextButton, numPages> pageTabs;
    ui::Nebula nebula{proc};
    std::array<juce::Component, numPages> pages;
    int page = pageNebula;
    int layerSel = 0;
    std::vector<ui::Knob*> layerKnobs;
    std::vector<ui::Toggle*> layerToggles;
    std::vector<ui::Choice*> layerChoices;
    std::array<std::vector<juce::Component*>, 5> engineOnly;   // controles de cada motor na pagina LAYER
    std::unique_ptr<ui::FilterGraph> layerFilterGraph;
    juce::Label* layerFileLabel = nullptr;
    ui::Knob* delayTimeKnob = nullptr;
    ui::Knob* lfoRateKnob[2] = {nullptr, nullptr};
    // direita
    ui::CurveEditor curve{proc};
    std::unique_ptr<ui::Knob> evoTime, evoAmount;
    std::unique_ptr<ui::Choice> evoCurve, evoPlay, evoTrig, evoBars;
    std::unique_ptr<ui::Toggle> evoOn, evoSync;
    ui::ParticleView particleView{proc};
    ui::SpectrumView spectrumView{proc};
    std::unique_ptr<ui::FilterGraph> globalGraph;
    ui::MotionTrace motionTrace{proc};
    // baixo
    ui::ModSourceButton env1Btn{"ENV 1", 0}, env2Btn{"ENV 2", 1}, lfo1Btn{"LFO 1", 2}, lfo2Btn{"LFO 2", 3};
    int envSel = 0, lfoSel = 0;
    std::unique_ptr<ui::Knob> envA, envD, envS, envR, lfoRate, lfoDepth, lfoFade;
    std::unique_ptr<ui::Choice> lfoShape, lfoDiv;
    std::unique_ptr<ui::Toggle> lfoSync;
    ui::LfoView lfoView{proc};
    ui::MatrixPanel matrix{proc};
    juce::TextButton fxPower{""};
    ui::Knob *fxDrive = nullptr, *fxChorus = nullptr, *fxDelay = nullptr, *fxReverb = nullptr;
    // rodape
    juce::TextButton abA{"A"}, abB{"B"}, abMenu{"..."};
    std::unique_ptr<ui::Toggle> morphOn;
    juce::Slider morphSlider;
    std::unique_ptr<ui::SliderAtt> morphAtt;
    juce::TextButton sizeBtn{"85%"};
    ui::PresetBrowser browser{proc};
    ui::WaveEditor waveEditor{proc};
    // RANDOM por secao
    std::array<bool, 7> rndSections{{true, false, false, false, false, false, false}};
    juce::Slider rndAmount;
    juce::TextButton* recBtn = nullptr;
    juce::TextButton* recLenBtn = nullptr;
    double recSeconds = 8.0;
    juce::TextButton presetPrev{"<"}, presetNext{">"}, presetName{""}, presetSave{"SAVE"}, presetDup{"COPY"}, presetDel{"DEL"}, undoBtn{"UNDO"}, redoBtn{"REDO"};
    juce::TextButton vPoly{"POLY"}, vMono{"MONO"}, vLegato{"LEGATO"}, panicBtn{"PANIC"}, stopBtn{"STOP"};
    std::unique_ptr<ui::Toggle> holdBtn;
    juce::Slider volume;
    std::unique_ptr<ui::SliderAtt> volumeAtt;
    // gerador
    juce::ComboBox genCategory;
    juce::Slider genSeed, genVariation, genComplexity, genIntensity;
    std::vector<std::pair<juce::TextButton*, bool*>> genToggles;
    juce::TextButton* genButton = nullptr;
    float meterL = 0, meterR = 0;
    int clipHold = 0;
    int tick = 0;
    std::shared_ptr<juce::FileChooser> chooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AtmosEditor)
};
