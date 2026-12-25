#include "PluginEditor.h"

#include "BinaryData.h"
#include "EpinoxBrand.h"

using namespace atmos;
namespace brand = epinox::brand;

namespace ui {

// ------------------------------------------------------------------ paleta (preto profundo, grafite, verde neon)
static const juce::Colour kBg{0xff050708}, kPanelA{0xff0c1012}, kPanelB{0xff080b0c}, kEdge{0xff1b2523}, kEdgeHi{0xff2a3a35};
static const juce::Colour kNeon{0xff39ff6a}, kLime{0xffb8ff3a}, kNeonDim{0xff1d7a3d}, kText{0xffe6ece8}, kDim{0xff7d8a84}, kTrack{0xff1a2220};

juce::Font uiFont(float size, bool bold, float kerning) {
    juce::Font f{juce::FontOptions(size, bold ? juce::Font::bold : juce::Font::plain)};
    if (kerning != 0.0f) f.setExtraKerningFactor(kerning);
    return f;
}

AtmosLook::AtmosLook() {
    setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff0d1214));
    setColour(juce::PopupMenu::textColourId, kText);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, kNeonDim.withAlpha(0.55f));
    setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour(juce::PopupMenu::headerTextColourId, kNeon);
    setColour(juce::ComboBox::textColourId, kText);
    setColour(juce::ComboBox::arrowColourId, kNeon);
    setColour(juce::Label::textColourId, kText);
    setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff0d1214));
    setColour(juce::TextEditor::textColourId, kText);
    setColour(juce::TextEditor::highlightColourId, kNeonDim);
    setColour(juce::TextEditor::outlineColourId, kEdgeHi);
    setColour(juce::TextEditor::focusedOutlineColourId, kNeon);
    setColour(juce::CaretComponent::caretColourId, kNeon);
    setColour(juce::TooltipWindow::backgroundColourId, juce::Colour(0xf00d1214));
    setColour(juce::TooltipWindow::textColourId, kText);
    setColour(juce::TooltipWindow::outlineColourId, kNeonDim);
    setColour(juce::AlertWindow::backgroundColourId, juce::Colour(0xff0c1012));
    setColour(juce::AlertWindow::textColourId, kText);
    setColour(juce::AlertWindow::outlineColourId, kNeonDim);
    setColour(juce::TextButton::buttonColourId, juce::Colour(0xff11171a));
    setColour(juce::TextButton::textColourOffId, kText);
    setColour(juce::TextButton::textColourOnId, juce::Colours::black);
}

void AtmosLook::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider& s) {
    const float sz = float(std::min(w, h));
    const auto c = juce::Rectangle<float>(float(x), float(y), float(w), float(h)).getCentre();
    const float r = sz * 0.5f - 4.0f;
    const float th = std::max(2.5f, r * 0.11f);
    const bool dim = s.getProperties().getWithDefault("dim", false);
    const float ang = start + pos * (end - start);
    juce::Path track;
    track.addCentredArc(c.x, c.y, r, r, 0.0f, start, end, true);
    g.setColour(kTrack);
    g.strokePath(track, juce::PathStrokeType(th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    // arco de valor (bipolar comeca no meio)
    const bool bip = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
    const float a0 = bip ? (start + end) * 0.5f : start;
    juce::Path val;
    val.addCentredArc(c.x, c.y, r, r, 0.0f, std::min(a0, ang), std::max(a0, ang), true);
    const auto colA = dim ? kNeonDim.withAlpha(0.6f) : kNeon, colB = dim ? kNeonDim : kLime;
    g.setColour(colA.withAlpha(dim ? 0.0f : 0.20f));
    g.strokePath(val, juce::PathStrokeType(th * 3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setGradientFill(juce::ColourGradient(colA, c.x - r, c.y + r, colB, c.x + r, c.y - r, false));
    g.strokePath(val, juce::PathStrokeType(th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    // disco
    const float rd = r - th * 1.6f;
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff222a2d), c.x - rd * 0.4f, c.y - rd * 0.6f, juce::Colour(0xff080b0c), c.x + rd * 0.5f,
                                           c.y + rd * 0.8f, true));
    g.fillEllipse(c.x - rd, c.y - rd, rd * 2.0f, rd * 2.0f);
    g.setColour(juce::Colour(0xff2b3533));
    g.drawEllipse(c.x - rd, c.y - rd, rd * 2.0f, rd * 2.0f, 1.0f);
    // ponteiro
    const auto p0 = c.getPointOnCircumference(rd * 0.35f, ang), p1 = c.getPointOnCircumference(rd * 0.82f, ang);
    g.setColour(juce::Colour(0xffeef3f0).withAlpha(dim ? 0.4f : 0.95f));
    g.drawLine({p0, p1}, std::max(1.6f, rd * 0.09f));
}

void AtmosLook::drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle st,
                                 juce::Slider& s) {
    const auto b = juce::Rectangle<float>(float(x), float(y), float(w), float(h));
    if (st == juce::Slider::LinearBar) {
        g.setColour(juce::Colour(0xff0d1214));
        g.fillRoundedRectangle(b, 3.0f);
        g.setColour(kEdge);
        g.drawRoundedRectangle(b.reduced(0.5f), 3.0f, 1.0f);
        const bool bip = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
        const float mid = b.getX() + b.getWidth() * 0.5f;
        auto fill = bip ? juce::Rectangle<float>(std::min(mid, pos), b.getY() + 2, std::fabs(pos - mid), b.getHeight() - 4)
                        : juce::Rectangle<float>(b.getX() + 1, b.getY() + 2, pos - b.getX() - 1, b.getHeight() - 4);
        g.setColour(kNeon.withAlpha(0.28f));
        g.fillRoundedRectangle(fill, 2.0f);
        g.setColour(kNeon);
        g.fillRect(juce::Rectangle<float>(pos - 1.0f, b.getY() + 2, 2.0f, b.getHeight() - 4));
        return;
    }
    // horizontal (volume): trilho fino e bola
    const float cy = b.getCentreY();
    g.setColour(kTrack);
    g.fillRoundedRectangle(b.getX(), cy - 2.0f, b.getWidth(), 4.0f, 2.0f);
    g.setGradientFill(juce::ColourGradient(kNeonDim, b.getX(), cy, kNeon, pos, cy, false));
    g.fillRoundedRectangle(b.getX(), cy - 2.0f, pos - b.getX(), 4.0f, 2.0f);
    g.setColour(kNeon.withAlpha(0.25f));
    g.fillEllipse(pos - 9.0f, cy - 9.0f, 18.0f, 18.0f);
    g.setColour(juce::Colour(0xffd9ffe2));
    g.fillEllipse(pos - 6.0f, cy - 6.0f, 12.0f, 12.0f);
}

void AtmosLook::drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) {
    auto r = b.getLocalBounds().toFloat().reduced(0.5f);
    const bool on = b.getToggleState();
    const bool icon = b.getProperties().getWithDefault("power", false);
    if (icon) {
        // icone de liga/desliga (circulo aberto + traco)
        const auto c = r.getCentre();
        const float rr = std::min(r.getWidth(), r.getHeight()) * 0.36f;
        juce::Path p;
        p.addCentredArc(c.x, c.y, rr, rr, 0.0f, 0.6f, juce::MathConstants<float>::twoPi - 0.6f, true);
        const auto col = on ? kNeon : kDim.withAlpha(0.7f);
        if (on) { g.setColour(kNeon.withAlpha(0.25f)); g.strokePath(p, juce::PathStrokeType(4.5f)); }
        g.setColour(col);
        g.strokePath(p, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.drawLine(c.x, c.y - rr * 1.15f, c.x, c.y - rr * 0.25f, 1.8f);
        return;
    }
    g.setColour(on ? kNeon.withAlpha(0.14f) : juce::Colour(0xff0f1517).brighter(over ? 0.06f : 0.0f).darker(down ? 0.2f : 0.0f));
    g.fillRoundedRectangle(r, 4.0f);
    g.setColour(on ? kNeon : (over ? kEdgeHi.brighter(0.2f) : kEdgeHi));
    g.drawRoundedRectangle(r, 4.0f, on ? 1.4f : 1.0f);
    if (on) {
        g.setColour(kNeon.withAlpha(0.12f));
        g.drawRoundedRectangle(r.expanded(1.5f), 5.0f, 2.0f);
    }
}

void AtmosLook::drawButtonText(juce::Graphics& g, juce::TextButton& b, bool, bool) {
    g.setFont(getTextButtonFont(b, b.getHeight()));
    g.setColour(b.getToggleState() ? kNeon : (b.isEnabled() ? kText : kDim));
    g.drawFittedText(b.getButtonText(), b.getLocalBounds().reduced(2, 0), juce::Justification::centred, 1);
}

juce::Font AtmosLook::getTextButtonFont(juce::TextButton&, int h) { return uiFont(std::min(12.5f, float(h) * 0.5f), true, 0.08f); }
juce::Font AtmosLook::getComboBoxFont(juce::ComboBox& b) { return uiFont(std::min(13.0f, float(b.getHeight()) * 0.6f)); }
juce::Font AtmosLook::getPopupMenuFont() { return uiFont(14.0f); }
juce::Font AtmosLook::getLabelFont(juce::Label& l) { return l.getFont(); }
juce::Label* AtmosLook::createSliderTextBox(juce::Slider& s) {
    auto* l = LookAndFeel_V4::createSliderTextBox(s);
    l->setFont(uiFont(s.getProperties().getWithDefault("small", false) ? 10.5f : 12.0f, false));
    l->setColour(juce::Label::textColourId, kText);
    l->setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    l->setColour(juce::Label::outlineColourId, juce::Colours::transparentBlack);
    l->setJustificationType(juce::Justification::centred);
    return l;
}
void AtmosLook::drawPopupMenuBackground(juce::Graphics& g, int w, int h) {
    g.fillAll(juce::Colour(0xff0d1214));
    g.setColour(kNeonDim);
    g.drawRect(0, 0, w, h, 1);
}
void AtmosLook::drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& b) {
    const auto r = juce::Rectangle<float>(0, 0, float(w), float(h)).reduced(0.5f);
    g.setColour(juce::Colour(0xff0d1214));
    g.fillRoundedRectangle(r, 4.0f);
    g.setColour(b.hasKeyboardFocus(false) ? kNeonDim : kEdgeHi);
    g.drawRoundedRectangle(r, 4.0f, 1.0f);
    const float ax = float(w) - 13.0f, ay = float(h) * 0.5f;
    juce::Path p;
    p.startNewSubPath(ax - 4.0f, ay - 2.0f);
    p.lineTo(ax, ay + 2.0f);
    p.lineTo(ax + 4.0f, ay - 2.0f);
    g.setColour(kNeon);
    g.strokePath(p, juce::PathStrokeType(1.5f));
}
void AtmosLook::positionComboBoxText(juce::ComboBox& b, juce::Label& l) {
    l.setBounds(6, 1, b.getWidth() - 24, b.getHeight() - 2);
    l.setFont(getComboBoxFont(b));
    l.setJustificationType(juce::Justification::centredLeft);
}

// ------------------------------------------------------------------ Knob
Knob::Knob(AtmosProcessor& p, int paramIndex, const juce::String& label, const juce::String& tip) : proc(p), pid(paramIndex), name(label) {
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.22f, juce::MathConstants<float>::pi * 2.78f, true);
    slider.setVelocityModeParameters(0.6, 1, 0.0, true, juce::ModifierKeys::ctrlAltCommandModifiers);   // Ctrl/Cmd = ajuste fino
    slider.setTooltip(tip);
    addAndMakeVisible(slider);
    value.setJustificationType(juce::Justification::centred);
    value.setFont(uiFont(11.5f));
    value.setColour(juce::Label::textColourId, juce::Colour(0xffc9d4ce));
    value.setEditable(false, true, false);
    value.setTooltip(tip + "\n(duplo clique para digitar o valor)");
    value.onTextChange = [this] {
        auto* prm = proc.param(pid);
        prm->beginChangeGesture();
        prm->setValueNotifyingHost(prm->getValueForText(value.getText()));
        prm->endChangeGesture();
        refreshValue();
    };
    addAndMakeVisible(value);
    slider.onValueChange = [this] { refreshValue(); };
    slider.addMouseListener(this, false);
    attachTo(paramIndex);
}
void Knob::mouseDown(const juce::MouseEvent& e) {
    if (!e.mods.isPopupMenu()) return;
    juce::PopupMenu m;
    const int cc = proc.midiLearnCC(pid);
    m.addSectionHeader(name);
    m.addItem(1, "MIDI Learn (mexa um controle MIDI)");
    m.addItem(2, cc >= 0 ? "Clear MIDI Learn (CC " + juce::String(cc) + ")" : "Clear MIDI Learn", cc >= 0);
    m.addItem(3, "Valor padrao");
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this), [this](int r) {
        if (r == 1) proc.startMidiLearn(pid);
        if (r == 2) proc.clearMidiLearn(pid);
        if (r == 3) { proc.noteUserInteraction(); proc.setParamPlain(pid, spec(pid).def); }
        repaint();
    });
}
void Knob::attachTo(int paramIndex) {
    pid = paramIndex;
    att.reset();
    att = std::make_unique<SliderAtt>(proc.apvts, paramId(pid).s, slider);
    slider.setDoubleClickReturnValue(true, double(spec(pid).def));
    refreshValue();
}
void Knob::refreshValue() { value.setText(proc.param(pid)->getCurrentValueAsText(), juce::dontSendNotification); }
void Knob::resized() {
    auto b = getLocalBounds();
    const int textH = 13;
    const int d = std::min(b.getWidth(), b.getHeight() - textH * 2 - 2);
    slider.setBounds(b.getCentreX() - d / 2, 0, d, d);
    value.setBounds(0, d + textH + 1, b.getWidth(), textH);
}
void Knob::paint(juce::Graphics& g) {
    slider.getProperties().set("dim", dimmed);
    const int textH = 13;
    const int d = std::min(getWidth(), getHeight() - textH * 2 - 2);
    g.setColour(dimmed ? kDim : juce::Colour(0xffdfe7e2));
    g.setFont(uiFont(10.5f, true, 0.06f));
    g.drawFittedText(name, 0, d + 1, getWidth(), textH, juce::Justification::centred, 1);
    // MIDI LEARN: aguardando (pisca) ou ligado a um CC
    const bool waiting = proc.midiLearnPending() && proc.param(pid) && false;
    (void) waiting;
    const int cc = proc.midiLearnCC(pid);
    if (cc >= 0) {
        g.setColour(kLime);
        g.setFont(uiFont(8.5f, true));
        g.drawText("CC" + juce::String(cc), getWidth() - 30, 0, 30, 10, juce::Justification::centredRight);
    }
}

// ------------------------------------------------------------------ Toggle / Choice
Toggle::Toggle(AtmosProcessor& p, int paramIndex, const juce::String& text, const juce::String& tip) : proc(p), pid(paramIndex) {
    setButtonText(text);
    setClickingTogglesState(true);
    setTooltip(tip);
    if (text.isEmpty()) getProperties().set("power", true);
    attachTo(paramIndex);
}
void Toggle::attachTo(int paramIndex) {
    pid = paramIndex;
    att.reset();
    att = std::make_unique<ButtonAtt>(proc.apvts, paramId(pid).s, *this);
}
Choice::Choice(AtmosProcessor& p, int paramIndex, const juce::String& tip) : proc(p), pid(paramIndex) {
    setTooltip(tip);
    attachTo(paramIndex);
}
void Choice::attachTo(int paramIndex) {
    pid = paramIndex;
    att.reset();
    clear(juce::dontSendNotification);
    const auto items = juce::StringArray::fromTokens(spec(pid).choices, "|", "");
    for (int i = 0; i < items.size(); ++i) addItem(items[i], i + 1);
    att = std::make_unique<ComboAtt>(proc.apvts, paramId(pid).s, *this);
}

// ------------------------------------------------------------------ desenho de paineis
static void drawPanel(juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title, float titleX = 16.0f) {
    g.setGradientFill(juce::ColourGradient(kPanelA, r.getX(), r.getY(), kPanelB, r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle(r, 8.0f);
    g.setColour(kEdge);
    g.drawRoundedRectangle(r.reduced(0.5f), 8.0f, 1.0f);
    g.setColour(juce::Colours::white.withAlpha(0.03f));
    g.drawLine(r.getX() + 10, r.getY() + 1.0f, r.getRight() - 10, r.getY() + 1.0f, 1.0f);
    if (title.isNotEmpty()) {
        g.setColour(kText);
        g.setFont(uiFont(13.0f, true, 0.22f));
        g.drawText(title, juce::Rectangle<float>(r.getX() + titleX, r.getY() + 9, r.getWidth() - titleX - 10, 18), juce::Justification::centredLeft);
    }
}

// icones simples de cada modo (traco fino, estilo do mockup)
static void drawModeIcon(juce::Graphics& g, int mode, juce::Rectangle<float> r, juce::Colour c) {
    juce::Path p;
    const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight(), cx = r.getCentreX(), cy = r.getCentreY();
    switch (mode) {
        case mAtmos:   // duas ondas cruzadas
            for (int k = 0; k < 2; ++k) {
                p.startNewSubPath(x, cy);
                for (int i = 1; i <= 20; ++i) { const float t = float(i) / 20.0f; p.lineTo(x + w * t, cy + (k ? -1 : 1) * std::sin(t * 6.283f) * h * 0.32f); }
            }
            break;
        case mDark:   // onda irregular
            p.startNewSubPath(x, cy);
            for (int i = 1; i <= 24; ++i) { const float t = float(i) / 24.0f; p.lineTo(x + w * t, cy + std::sin(t * 13.0f) * std::sin(t * 3.0f) * h * 0.4f); }
            break;
        case mEthereal:   // estrela/brilho
            for (int k = 0; k < 8; ++k) {
                const float a = float(k) * 0.785f;
                p.startNewSubPath(cx + std::cos(a) * w * 0.18f, cy + std::sin(a) * h * 0.18f);
                p.lineTo(cx + std::cos(a) * w * 0.45f, cy + std::sin(a) * h * 0.45f);
            }
            p.addEllipse(cx - w * 0.12f, cy - h * 0.12f, w * 0.24f, h * 0.24f);
            break;
        case mDrone: {   // infinito
            p.startNewSubPath(cx, cy);
            for (int i = 1; i <= 40; ++i) {
                const float t = float(i) / 40.0f * 6.283f;
                p.lineTo(cx + std::sin(t) * w * 0.45f, cy + std::sin(t) * std::cos(t) * h * 0.7f);
            }
            break;
        }
        case mCinematic:   // montanhas
            p.startNewSubPath(x, y + h * 0.9f); p.lineTo(x + w * 0.35f, y + h * 0.2f); p.lineTo(x + w * 0.55f, y + h * 0.55f);
            p.lineTo(x + w * 0.72f, y + h * 0.35f); p.lineTo(x + w, y + h * 0.9f); p.closeSubPath();
            break;
        case mOrganic:   // folha
            p.startNewSubPath(x + w * 0.15f, y + h * 0.9f);
            p.quadraticTo(x + w * 0.1f, y + h * 0.1f, x + w * 0.9f, y + h * 0.1f);
            p.quadraticTo(x + w * 0.9f, y + h * 0.85f, x + w * 0.15f, y + h * 0.9f);
            p.startNewSubPath(x + w * 0.15f, y + h * 0.9f); p.lineTo(x + w * 0.65f, y + h * 0.35f);
            break;
        case mGranular:   // pontos (graos)
            for (int k = 0; k < 9; ++k) p.addEllipse(x + w * (0.15f + 0.35f * float(k % 3)) - 1.2f, y + h * (0.15f + 0.35f * float(k / 3)) - 1.2f, 2.4f, 2.4f);
            break;
        case mEvolving:   // ciclo
            p.addCentredArc(cx, cy, w * 0.38f, h * 0.38f, 0.0f, 0.4f, 5.6f, true);
            p.startNewSubPath(cx + w * 0.22f, cy - h * 0.42f); p.lineTo(cx + w * 0.38f * std::sin(0.4f), cy - h * 0.38f * std::cos(0.4f)); p.lineTo(cx + w * 0.28f, cy - h * 0.12f);
            break;
        default: break;
    }
    g.setColour(c);
    g.strokePath(p, juce::PathStrokeType(1.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

// ------------------------------------------------------------------ ATMOS ENGINE (lista de modos)
void ModeList::paint(juce::Graphics& g) {
    const auto names = juce::StringArray::fromTokens(kModes, "|", "");
    const int cur = juce::roundToInt(proc.apvts.getRawParameterValue("mode")->load());
    shown = cur;
    const float rh = float(getHeight()) / float(kNumModes);
    for (int row = 0; row < kNumModes; ++row) {
        const int i = kModeDisplayOrder[row];
        const float rowF = float(row);
        auto r = juce::Rectangle<float>(0, rh * rowF, float(getWidth()), rh).reduced(0, 1.5f);
        const bool on = i == cur;
        g.setColour(on ? kNeon.withAlpha(0.08f) : juce::Colour(0xff0d1214));
        g.fillRoundedRectangle(r, 5.0f);
        g.setColour(on ? kNeon : kEdge);
        g.drawRoundedRectangle(r.reduced(0.5f), 5.0f, on ? 1.4f : 1.0f);
        if (on) { g.setColour(kNeon.withAlpha(0.10f)); g.drawRoundedRectangle(r.expanded(1.5f), 6.0f, 2.5f); }
        // indicador (power quando ativo, circulo vazio quando nao)
        const auto c = juce::Point<float>(r.getX() + 20.0f, r.getCentreY());
        if (on) {
            juce::Path pw;
            pw.addCentredArc(c.x, c.y, 6.5f, 6.5f, 0.0f, 0.6f, 5.68f, true);
            g.setColour(kNeon);
            g.strokePath(pw, juce::PathStrokeType(1.8f));
            g.drawLine(c.x, c.y - 8.0f, c.x, c.y - 2.0f, 1.8f);
        } else {
            g.setColour(kDim.withAlpha(0.5f));
            g.drawEllipse(c.x - 6.0f, c.y - 6.0f, 12.0f, 12.0f, 1.2f);
        }
        drawModeIcon(g, i, {r.getX() + 52.0f, r.getCentreY() - 8.0f, 24.0f, 16.0f}, on ? kText : kDim);
        g.setColour(on ? juce::Colours::white : juce::Colour(0xffc7d0cb));
        g.setFont(uiFont(13.0f, on, 0.12f));
        g.drawText(names[i], juce::Rectangle<float>(r.getX() + 94.0f, r.getY(), r.getWidth() - 120.0f, r.getHeight()), juce::Justification::centredLeft);
        juce::Path ch;
        ch.startNewSubPath(r.getRight() - 20.0f, r.getCentreY() - 4.5f);
        ch.lineTo(r.getRight() - 15.5f, r.getCentreY());
        ch.lineTo(r.getRight() - 20.0f, r.getCentreY() + 4.5f);
        g.setColour(on ? kNeon : kDim);
        g.strokePath(ch, juce::PathStrokeType(1.5f));
    }
}
void ModeList::mouseDown(const juce::MouseEvent& e) {
    const int i = kModeDisplayOrder[juce::jlimit(0, kNumModes - 1, int(float(e.y) / (float(getHeight()) / float(kNumModes))))];
    auto* p = proc.param(P::mode);
    p->beginChangeGesture();
    proc.setParamPlain(P::mode, float(i));
    p->endChangeGesture();
    repaint();
}

// ------------------------------------------------------------------ LAYER ENGINE
juce::Rectangle<float> LayerList::rowArea(int l) const {
    const float rh = float(getHeight()) / 4.0f;
    return juce::Rectangle<float>(0, rh * float(l), float(getWidth()), rh).reduced(0, 2.0f);
}
juce::Rectangle<float> LayerList::barArea(int l) const {
    const auto r = rowArea(l);
    return {r.getX() + 158.0f, r.getCentreY() - 6.0f, 84.0f, 12.0f};
}
void LayerList::paint(juce::Graphics& g) {
    static const char* names[4] = {"LAYER A", "LAYER B", "LAYER C", "LAYER D"};
    for (int l = 0; l < 4; ++l) {
        const auto r = rowArea(l);
        const bool on = proc.apvts.getRawParameterValue(paramId(layerBase(l) + L::on).s)->load() > 0.5f;
        const bool sel = l == selected;
        const int eng = juce::roundToInt(proc.apvts.getRawParameterValue(paramId(layerBase(l) + L::engine).s)->load());
        static const char* engShort[5] = {"SYNTH", "NOISE", "WAVE", "GRAIN", "SAMPLE"};
        g.setColour(sel ? kNeon.withAlpha(0.07f) : juce::Colour(0xff0d1214));
        g.fillRoundedRectangle(r, 5.0f);
        g.setColour(sel ? kNeon.withAlpha(0.9f) : kEdge);
        g.drawRoundedRectangle(r.reduced(0.5f), 5.0f, sel ? 1.3f : 1.0f);
        // power
        const auto c = juce::Point<float>(r.getX() + 20.0f, r.getCentreY());
        juce::Path pw;
        pw.addCentredArc(c.x, c.y, 6.0f, 6.0f, 0.0f, 0.6f, 5.68f, true);
        g.setColour(on ? kNeon : kDim.withAlpha(0.6f));
        g.strokePath(pw, juce::PathStrokeType(1.7f));
        g.drawLine(c.x, c.y - 7.5f, c.x, c.y - 2.0f, 1.7f);
        // icone do motor
        g.setColour(on ? kText : kDim);
        g.setFont(uiFont(9.5f, true, 0.05f));
        g.drawText(engShort[juce::jlimit(0, 4, eng)], juce::Rectangle<float>(r.getX() + 34.0f, r.getY(), 44.0f, r.getHeight()), juce::Justification::centred);
        g.setFont(uiFont(13.0f, true, 0.1f));
        g.setColour(on ? juce::Colours::white : kDim);
        g.drawText(names[l], juce::Rectangle<float>(r.getX() + 82.0f, r.getY(), 80.0f, r.getHeight()), juce::Justification::centredLeft);
        // barra de nivel (segmentos, como no mockup) + medidor ao vivo
        const auto b = barArea(l);
        const float lvl = proc.apvts.getRawParameterValue(paramId(layerBase(l) + L::level).s)->load();
        const float live = juce::jlimit(0.0f, 1.0f, proc.vis().layer[size_t(l)].load() * 4.0f);
        const int segs = 18;
        for (int k = 0; k < segs; ++k) {
            const float t = (float(k) + 0.5f) / float(segs);
            const auto sr = juce::Rectangle<float>(b.getX() + b.getWidth() * float(k) / float(segs), b.getY(), b.getWidth() / float(segs) - 1.5f, b.getHeight());
            juce::Colour col = kTrack;
            if (t <= lvl) col = on ? (t <= live ? kLime : kNeon.withAlpha(0.85f)) : kNeonDim.withAlpha(0.5f);
            g.setColour(col);
            g.fillRect(sr);
        }
        g.setColour(on ? kText : kDim);
        g.setFont(uiFont(12.0f));
        g.drawText(juce::String(juce::roundToInt(lvl * 100.0f)) + "%", juce::Rectangle<float>(b.getRight() + 2.0f, r.getY(), 38.0f, r.getHeight()),
                   juce::Justification::centredRight);
        juce::Path ch;
        ch.startNewSubPath(r.getRight() - 18.0f, r.getCentreY() - 4.5f);
        ch.lineTo(r.getRight() - 13.5f, r.getCentreY());
        ch.lineTo(r.getRight() - 18.0f, r.getCentreY() + 4.5f);
        g.setColour(sel ? kNeon : kDim);
        g.strokePath(ch, juce::PathStrokeType(1.5f));
    }
}
void LayerList::mouseDown(const juce::MouseEvent& e) {
    const auto pos = e.position;
    for (int l = 0; l < 4; ++l) {
        const auto r = rowArea(l);
        if (!r.contains(pos)) continue;
        if (pos.x < r.getX() + 34.0f) {   // liga/desliga
            const int pi = layerBase(l) + L::on;
            auto* p = proc.param(pi);
            p->beginChangeGesture();
            proc.setParamPlain(pi, p->getValue() > 0.5f ? 0.0f : 1.0f);
            p->endChangeGesture();
        } else if (barArea(l).expanded(4.0f, 6.0f).contains(pos)) {
            dragLayer = l;
            proc.param(layerBase(l) + L::level)->beginChangeGesture();
            mouseDrag(e);
        } else {
            selected = l;
            if (onSelect) onSelect(l);
        }
        repaint();
        return;
    }
}
void LayerList::mouseDrag(const juce::MouseEvent& e) {
    if (dragLayer < 0) return;
    const auto b = barArea(dragLayer);
    proc.setParamPlain(layerBase(dragLayer) + L::level, juce::jlimit(0.0f, 1.0f, (e.position.x - b.getX()) / b.getWidth()));
    repaint();
}
void LayerList::mouseUp(const juce::MouseEvent&) {
    if (dragLayer >= 0) proc.param(layerBase(dragLayer) + L::level)->endChangeGesture();
    dragLayer = -1;
}

// ------------------------------------------------------------------ editor da curva do EVOLUTION
juce::Point<float> CurveEditor::toScreen(float x, float y) const {
    const auto b = getLocalBounds().toFloat().reduced(6.0f, 8.0f);
    return {b.getX() + x * b.getWidth(), b.getBottom() - y * b.getHeight()};
}
juce::Point<float> CurveEditor::fromScreen(juce::Point<float> p) const {
    const auto b = getLocalBounds().toFloat().reduced(6.0f, 8.0f);
    return {juce::jlimit(0.0f, 1.0f, (p.x - b.getX()) / b.getWidth()), juce::jlimit(0.0f, 1.0f, (b.getBottom() - p.y) / b.getHeight())};
}
int CurveEditor::hit(juce::Point<float> p) const {
    const auto c = proc.getCurve();
    for (int i = 0; i < c.n; ++i)
        if (toScreen(c.pts[size_t(i)].x, c.pts[size_t(i)].y).getDistanceFrom(p) < 8.0f) return i;
    return -1;
}
void CurveEditor::paint(juce::Graphics& g) {
    const auto b = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff090d0e));
    g.fillRoundedRectangle(b, 5.0f);
    g.setColour(kEdge);
    g.drawRoundedRectangle(b.reduced(0.5f), 5.0f, 1.0f);
    const auto inner = b.reduced(6.0f, 8.0f);
    g.setColour(juce::Colours::white.withAlpha(0.04f));
    for (int k = 1; k < 4; ++k) g.drawVerticalLine(int(inner.getX() + inner.getWidth() * float(k) / 4.0f), inner.getY(), inner.getBottom());
    for (int k = 1; k < 3; ++k) g.drawHorizontalLine(int(inner.getY() + inner.getHeight() * float(k) / 3.0f), inner.getX(), inner.getRight());
    const auto c = proc.getCurve();
    const int ct = juce::roundToInt(proc.apvts.getRawParameterValue("evo_curve")->load());
    const bool on = proc.apvts.getRawParameterValue("evo_on")->load() > 0.5f;
    juce::Path line, fill;
    const int N = 120;
    for (int i = 0; i <= N; ++i) {
        const float x = float(i) / float(N);
        const float y = ct == ecRandomSmooth ? 0.5f + 0.4f * std::sin(x * 9.0f) * std::sin(x * 3.3f + 1.0f) : c.eval(ct, x);
        const auto p = toScreen(x, y);
        if (i == 0) { line.startNewSubPath(p); fill.startNewSubPath(p.x, inner.getBottom()); fill.lineTo(p); }
        else { line.lineTo(p); fill.lineTo(p); }
    }
    fill.lineTo(inner.getRight(), inner.getBottom());
    fill.closeSubPath();
    const auto col = on ? kNeon : kNeonDim;
    g.setGradientFill(juce::ColourGradient(col.withAlpha(0.45f), 0, inner.getY(), col.withAlpha(0.02f), 0, inner.getBottom(), false));
    g.fillPath(fill);
    g.setColour(col.withAlpha(0.25f));
    g.strokePath(line, juce::PathStrokeType(5.0f));
    g.setColour(col);
    g.strokePath(line, juce::PathStrokeType(1.8f));
    if (ct != ecRandomSmooth)
        for (int i = 0; i < c.n; ++i) {
            const auto p = toScreen(c.pts[size_t(i)].x, c.pts[size_t(i)].y);
            g.setColour(juce::Colour(0xffe9ffe9));
            g.fillEllipse(p.x - 4.5f, p.y - 4.5f, 9.0f, 9.0f);
            g.setColour(col);
            g.drawEllipse(p.x - 6.0f, p.y - 6.0f, 12.0f, 12.0f, 1.2f);
        }
    if (on) {   // posicao atual
        const float pos = proc.vis().evoPos.load();
        const float v = ct == ecRandomSmooth ? proc.vis().evolution.load() : c.eval(ct, pos);
        const auto p = toScreen(pos, v);
        g.setColour(kLime.withAlpha(0.5f));
        g.drawVerticalLine(int(p.x), inner.getY(), inner.getBottom());
        g.setColour(kLime);
        g.fillEllipse(p.x - 3.0f, p.y - 3.0f, 6.0f, 6.0f);
    }
}
void CurveEditor::mouseDown(const juce::MouseEvent& e) {
    drag = hit(e.position);
    tensionDrag = false;
    if (drag < 0 && e.mods.isShiftDown()) {
        // Shift + arrastar no segmento: curvatura (CURVE = Custom Curve)
        const auto c = proc.getCurve();
        const float x = fromScreen(e.position).x;
        for (int i = 0; i < c.n - 1; ++i)
            if (x >= c.pts[size_t(i)].x && x <= c.pts[size_t(i + 1)].x) { drag = i; tensionDrag = true; tensionStartY = e.position.y; tensionStart = c.pts[size_t(i)].tension; }
        if (tensionDrag) proc.setParamPlain(P::evoCurve, float(ecCustom));
    }
}
void CurveEditor::mouseDrag(const juce::MouseEvent& e) {
    if (drag < 0) return;
    auto c = proc.getCurve();
    if (tensionDrag) {
        c.pts[size_t(drag)].tension = juce::jlimit(-1.0f, 1.0f, tensionStart + (tensionStartY - e.position.y) / 80.0f);
    } else {
        auto p = fromScreen(e.position);
        auto& pt = c.pts[size_t(drag)];
        if (drag == 0) p.x = 0.0f;
        else if (drag == c.n - 1) p.x = 1.0f;
        else p.x = juce::jlimit(c.pts[size_t(drag - 1)].x + 0.01f, c.pts[size_t(drag + 1)].x - 0.01f, p.x);
        pt.x = p.x;
        pt.y = p.y;
    }
    proc.setCurve(c);
    repaint();
}
void CurveEditor::mouseUp(const juce::MouseEvent&) { drag = -1; tensionDrag = false; }
void CurveEditor::mouseDoubleClick(const juce::MouseEvent& e) {
    auto c = proc.getCurve();
    const int h = hit(e.position);
    if (h > 0 && h < c.n - 1) {   // apaga o ponto (as pontas ficam)
        for (int i = h; i < c.n - 1; ++i) c.pts[size_t(i)] = c.pts[size_t(i + 1)];
        --c.n;
    } else if (h < 0 && c.n < EvoCurveData::kMax) {
        const auto p = fromScreen(e.position);
        c.pts[size_t(c.n)] = {p.x, p.y, 0.0f};
        ++c.n;
    }
    proc.setCurve(c);
    repaint();
}

// ------------------------------------------------------------------ ATMOS VISUALIZER (nebulosa)
static float vhash(int x, int y, int s) {
    uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u + uint32_t(s) * 2147483647u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return float((h ^ (h >> 16)) & 0xffff) / 65535.0f;
}
static float vnoise(float x, float y, int s) {
    const int xi = int(std::floor(x)), yi = int(std::floor(y));
    const float fx = x - float(xi), fy = y - float(yi);
    const float u = fx * fx * (3 - 2 * fx), v = fy * fy * (3 - 2 * fy);
    const float a = vhash(xi, yi, s), b = vhash(xi + 1, yi, s), c = vhash(xi, yi + 1, s), d = vhash(xi + 1, yi + 1, s);
    return a + (b - a) * u + (c - a) * v + (a - b - c + d) * u * v;
}
Nebula::Nebula(AtmosProcessor& p) : proc(p) {
    setInterceptsMouseClicks(false, false);
    particles.resize(420);
    for (auto& q : particles) q = {rng.nextFloat(), rng.nextFloat(), 0, 0, rng.nextFloat(), 0.5f + rng.nextFloat()};
}
void Nebula::renderField(int w, int h) {
    if (!field.isValid() || field.getWidth() != w || field.getHeight() != h) field = juce::Image(juce::Image::ARGB, w, h, true);
    auto raw = [this](const char* id) { return proc.apvts.getRawParameterValue(id)->load(); };
    const float depth = raw("m_depth"), evo = raw("m_evolution"), emo = raw("m_emotion"), dens = raw("m_density"), space = raw("m_space");
    const auto& vis = proc.vis();
    const float level = juce::jlimit(0.0f, 1.0f, vis.rms.load() * 6.0f);
    const float evoV = vis.evolution.load();
    const float lo = juce::jlimit(0.0f, 1.0f, vis.low.load() * 4.0f), hi = juce::jlimit(0.0f, 1.0f, vis.high.load() * 8.0f);
    float lay[4];
    for (int l = 0; l < 4; ++l) lay[l] = juce::jlimit(0.0f, 1.0f, vis.layer[size_t(l)].load() * 4.0f);
    const float glow = 0.35f + 0.65f * level;
    const float width = 0.10f + 0.16f * space + 0.05f * lo;   // SPACE: expansao
    const float waveAmp = 0.10f + 0.14f * emo;                 // EMOTION: ondas
    const float detail = 2.0f + 3.0f * evo;                    // EVOLUTION: transformacao
    const float contrast = 1.0f + 1.2f * depth;                // DEPTH: profundidade
    juce::Image::BitmapData bd(field, juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < h; ++y) {
        const float fy = float(y) / float(h);
        for (int x = 0; x < w; ++x) {
            const float fx = float(x) / float(w);
            const float centre = 0.55f + waveAmp * std::sin(fx * 5.0f + float(t) * 0.3f) * (0.6f + 0.4f * std::sin(fx * 2.3f - float(t) * 0.17f)) +
                                 0.06f * (vnoise(fx * 3.0f + float(t) * 0.1f, 1.7f, 3) - 0.5f) - 0.15f * evoV * std::sin(fx * 3.14159f);
            const float d = (fy - centre) / width;
            const float band = std::exp(-d * d);
            float n = 0.0f, amp = 0.55f, fq = detail;
            for (int o = 0; o < 3; ++o) {
                n += amp * vnoise(fx * fq * 2.0f + float(t) * 0.07f * float(o + 1), fy * fq * 1.4f - float(t) * 0.05f, o + 11);
                amp *= 0.5f;
                fq *= 2.1f;
            }
            float v = band * std::pow(juce::jlimit(0.0f, 1.0f, n * 1.15f), contrast) * glow * (0.6f + 0.4f * dens);
            // filamentos: contribuicao das camadas
            v += band * 0.25f * (lay[0] * vnoise(fx * 9 + float(t) * 0.2f, fy * 9, 21) + lay[2] * vnoise(fx * 14, fy * 14 - float(t) * 0.25f, 22));
            const float haze = 0.06f * std::exp(-d * d * 0.15f) * (0.5f + level);
            v = juce::jlimit(0.0f, 1.0f, v + haze);
            const float rr = v * v * (0.35f + 0.6f * hi), gg = v, bb = v * v * 0.45f + lay[1] * 0.08f * band;
            bd.setPixelColour(x, y, juce::Colour::fromFloatRGBA(rr * 0.55f, gg * 1.0f, bb * 0.5f, 1.0f));
        }
    }
}
void Nebula::tick() {
    const int q = proc.visualQuality();
    if (q == 0) { if (!field.isValid()) { renderField(120, 46); repaint(); } return; }
    auto raw = [this](const char* id) { return proc.apvts.getRawParameterValue(id)->load(); };
    const float motion = raw("m_motion");
    t += (0.02 + 0.06 * double(motion)) * (q == 1 ? 2.0 : 1.0);
    ++frame;
    if (q == 1 && (frame % 2) != 0) return;   // modo leve: 15 quadros por segundo
    renderField(q == 2 ? 176 : 110, q == 2 ? 68 : 42);
    // particulas (DENSITY = quantidade, MOTION = velocidade)
    const float dens = raw("m_density");
    const float hi = juce::jlimit(0.0f, 1.0f, proc.vis().high.load() * 8.0f);
    const int count = int(60 + 360 * dens);
    for (int i = 0; i < count && i < int(particles.size()); ++i) {
        auto& p = particles[size_t(i)];
        p.x += (0.0008f + 0.004f * motion) * p.size;
        p.y += 0.0006f * std::sin(float(t) * 0.7f + float(i));
        p.life -= 0.004f;
        if (p.x > 1.0f || p.life <= 0.0f) { p.x = rng.nextFloat() * 0.2f; p.y = 0.35f + rng.nextFloat() * 0.4f; p.life = 0.5f + rng.nextFloat() * 0.5f; }
    }
    (void) hi;
    repaint();
}
void Nebula::paint(juce::Graphics& g) {
    const auto b = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff020403));
    g.fillRoundedRectangle(b, 6.0f);
    if (field.isValid()) {
        g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality);
        g.saveState();
        g.reduceClipRegion(getLocalBounds().reduced(1));
        g.drawImage(field, b);
        g.restoreState();
    }
    // arco lunar
    const auto c = juce::Point<float>(b.getCentreX(), b.getY() + b.getHeight() * 0.95f);
    const float r = b.getHeight() * 0.78f;
    juce::Path arc;
    arc.addCentredArc(c.x, c.y, r * 1.05f, r, 0.0f, -1.05f, 1.05f, true);
    const float lvl = juce::jlimit(0.0f, 1.0f, proc.vis().rms.load() * 6.0f);
    g.setColour(kNeon.withAlpha(0.10f + 0.12f * lvl));
    g.strokePath(arc, juce::PathStrokeType(6.0f));
    g.setColour(juce::Colour(0xffc9ffd0).withAlpha(0.55f + 0.3f * lvl));
    g.strokePath(arc, juce::PathStrokeType(1.0f));
    // particulas
    if (proc.visualQuality() > 0) {
        const float dens = proc.apvts.getRawParameterValue("m_density")->load();
        const int count = int(60 + 360 * dens);
        const float hi = juce::jlimit(0.0f, 1.0f, proc.vis().high.load() * 8.0f);
        for (int i = 0; i < count && i < int(particles.size()); ++i) {
            const auto& p = particles[size_t(i)];
            const float a = juce::jlimit(0.0f, 1.0f, p.life) * (0.25f + 0.6f * hi + 0.3f * lvl);
            g.setColour(juce::Colour(0xffd8ffd8).withAlpha(a * 0.8f));
            const float s = p.size * 1.4f;
            g.fillEllipse(b.getX() + p.x * b.getWidth(), b.getY() + p.y * b.getHeight(), s, s);
        }
    }
    g.setColour(kEdge);
    g.drawRoundedRectangle(b.reduced(0.5f), 6.0f, 1.0f);
}

// ------------------------------------------------------------------ resposta real do filtro (impulso pelo filtro do nucleo)
void FilterGraph::refresh() {
    const float type = proc.apvts.getRawParameterValue(paramId(tp).s)->load();
    const float cut = proc.apvts.getRawParameterValue(paramId(cp).s)->load();
    const float res = proc.apvts.getRawParameterValue(paramId(rp).s)->load();
    const float k = type * 1000003.0f + cut * 7.0f + res * 13.0f;
    if (k == key) return;
    key = k;
    LayerFilter f;
    const float sr = 48000.0f;
    f.set(int(type), cut, res, 0.0f, sr);
    const int N = 4096;
    std::vector<float> ir(static_cast<size_t>(N), 0.0f);
    for (int i = 0; i < N; ++i) {
        float l = i == 0 ? 0.25f : 0.0f, r = l;
        f.process(l, r);
        ir[size_t(i)] = l * 4.0f;
    }
    mag.assign(64, 0.0f);
    for (int b = 0; b < 64; ++b) {
        const double hz = 20.0 * std::pow(1000.0, double(b) / 63.0);
        const double w = 2.0 * kPi * hz / sr;
        double re = 0, im = 0;
        for (int i = 0; i < N; ++i) { re += ir[size_t(i)] * std::cos(w * i); im -= ir[size_t(i)] * std::sin(w * i); }
        mag[size_t(b)] = float(20.0 * std::log10(std::sqrt(re * re + im * im) + 1e-9));
    }
    repaint();
}
void FilterGraph::paint(juce::Graphics& g) {
    const auto b = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff090d0e));
    g.fillRoundedRectangle(b, 4.0f);
    g.setColour(kEdge);
    g.drawRoundedRectangle(b.reduced(0.5f), 4.0f, 1.0f);
    const int type = juce::roundToInt(proc.apvts.getRawParameterValue(paramId(tp).s)->load());
    if (type == fOff || mag.empty()) {
        g.setColour(kDim);
        g.setFont(uiFont(11.0f));
        g.drawText(type == fOff ? "OFF" : "", b, juce::Justification::centred);
        return;
    }
    const auto in = b.reduced(4.0f, 6.0f);
    juce::Path p, f;
    for (size_t i = 0; i < mag.size(); ++i) {
        const float x = in.getX() + in.getWidth() * float(i) / float(mag.size() - 1);
        const float y = juce::jlimit(in.getY(), in.getBottom(), in.getY() + in.getHeight() * (1.0f - (mag[i] + 36.0f) / 54.0f));
        if (i == 0) { p.startNewSubPath(x, y); f.startNewSubPath(x, in.getBottom()); f.lineTo(x, y); }
        else { p.lineTo(x, y); f.lineTo(x, y); }
    }
    f.lineTo(in.getRight(), in.getBottom());
    f.closeSubPath();
    g.setGradientFill(juce::ColourGradient(kNeon.withAlpha(0.5f), 0, in.getY(), kNeon.withAlpha(0.03f), 0, in.getBottom(), false));
    g.fillPath(f);
    g.setColour(kNeon);
    g.strokePath(p, juce::PathStrokeType(1.6f));
}

// ------------------------------------------------------------------ rastro do INFINITE MOTION (uma linha por camada)
void MotionTrace::push() {
    for (int l = 0; l < 4; ++l) hist[size_t(l)][size_t(w)] = proc.vis().motionLayer[size_t(l)].load();
    w = (w + 1) % 96;
    repaint();
}
void MotionTrace::paint(juce::Graphics& g) {
    const auto b = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff090d0e));
    g.fillRoundedRectangle(b, 4.0f);
    g.setColour(kEdge);
    g.drawRoundedRectangle(b.reduced(0.5f), 4.0f, 1.0f);
    const juce::Colour cols[4] = {kNeon, kLime, juce::Colour(0xff2fe0a8), juce::Colour(0xff7dff9a)};
    for (int l = 0; l < 4; ++l) {
        const bool on = proc.apvts.getRawParameterValue(paramId(layerBase(l) + L::on).s)->load() > 0.5f;
        if (!on) continue;
        juce::Path p;
        for (int i = 0; i < 96; ++i) {
            const float v = hist[size_t(l)][size_t((w + i) % 96)];
            const float x = b.getX() + 3 + (b.getWidth() - 6) * float(i) / 95.0f, y = b.getCentreY() - v * b.getHeight() * 0.42f;
            if (i == 0) p.startNewSubPath(x, y); else p.lineTo(x, y);
        }
        g.setColour(cols[l].withAlpha(0.85f));
        g.strokePath(p, juce::PathStrokeType(1.2f));
    }
}

// ------------------------------------------------------------------ forma do LFO + posicao
void LfoView::paint(juce::Graphics& g) {
    const auto b = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff090d0e));
    g.fillRoundedRectangle(b, 4.0f);
    const int shape = juce::roundToInt(proc.apvts.getRawParameterValue(lfo == 0 ? "l1_shape" : "l2_shape")->load());
    const float depth = proc.apvts.getRawParameterValue(lfo == 0 ? "l1_depth" : "l2_depth")->load();
    Lfo tmp;
    tmp.seed = lfo == 0 ? 11u : 23u;
    juce::Path p;
    for (int i = 0; i <= 80; ++i) {
        const double ph = double(i) / 80.0 * 2.0;
        const float v = tmp.shapeAt(shape, ph) * (0.25f + 0.75f * depth);
        const float x = b.getX() + 4 + (b.getWidth() - 8) * float(i) / 80.0f, y = b.getCentreY() - v * b.getHeight() * 0.38f;
        if (i == 0) p.startNewSubPath(x, y); else p.lineTo(x, y);
    }
    g.setColour(kLime.withAlpha(0.22f));
    g.strokePath(p, juce::PathStrokeType(5.0f));
    g.setColour(kLime);
    g.strokePath(p, juce::PathStrokeType(1.8f));
    const float live = lfo == 0 ? proc.vis().lfo1.load() : proc.vis().lfo2.load();
    g.setColour(juce::Colours::white);
    g.fillEllipse(b.getRight() - 10.0f, b.getCentreY() - live * b.getHeight() * 0.38f - 3.0f, 6.0f, 6.0f);
}

// ------------------------------------------------------------------ MODULATION MATRIX
MatrixPanel::MatrixPanel(AtmosProcessor& p) : proc(p) {
    for (int k = 0; k < kMatrixSlots; ++k) {
        auto& r = rows[size_t(k)];
        const int base = P::mx1On + k * 4;
        r.on = std::make_unique<Toggle>(proc, base, "", "Liga/desliga este roteamento");
        r.src = std::make_unique<Choice>(proc, base + 1, "Fonte da modulacao");
        r.dst = std::make_unique<Choice>(proc, base + 2, "Destino da modulacao");
        r.amt = std::make_unique<juce::Slider>(juce::Slider::LinearBar, juce::Slider::TextBoxLeft);
        r.amt->setColour(juce::Slider::textBoxTextColourId, kText);
        r.amt->setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        r.amt->setTooltip("Intensidade (positiva ou negativa). Duplo clique zera.");
        r.amtAtt = std::make_unique<SliderAtt>(proc.apvts, paramId(base + 3).s, *r.amt);
        r.amt->setDoubleClickReturnValue(true, 0.0);
        r.remove = std::make_unique<juce::TextButton>("x");
        r.remove->setTooltip("Remover");
        r.remove->onClick = [this, base] {
            auto* prm = proc.param(base);
            prm->beginChangeGesture();
            proc.setParamPlain(base, 0.0f);
            prm->endChangeGesture();
            proc.setParamPlain(base + 3, 0.0f);
            refresh();
        };
        for (juce::Component* c : {(juce::Component*) r.on.get(), (juce::Component*) r.src.get(), (juce::Component*) r.dst.get(), (juce::Component*) r.amt.get(),
                                   (juce::Component*) r.remove.get()})
            addChildComponent(c);
    }
    addAndMakeVisible(addButton);
    addChildComponent(upButton);
    addChildComponent(downButton);
    addButton.setTooltip("Adicionar roteamento");
    addButton.onClick = [this] {
        // ativa o proximo espaco livre (um roteamento "existe" quando tem intensidade ou esta ligado)
        for (int k = 0; k < kMatrixSlots; ++k) {
            const int base = P::mx1On + k * 4;
            if (proc.param(base)->getValue() < 0.5f && std::abs(proc.apvts.getRawParameterValue(paramId(base + 3).s)->load()) < 1e-6f) {
                proc.setParamPlain(base, 1.0f);
                proc.setParamPlain(base + 3, 0.25f);
                break;
            }
        }
        const auto vs = visibleSlots();
        firstRow = std::max(0, int(vs.size()) - 3);
        refresh();
    };
    upButton.onClick = [this] { firstRow = std::max(0, firstRow - 1); refresh(); };
    downButton.onClick = [this] { firstRow = std::min(std::max(0, int(visibleSlots().size()) - 3), firstRow + 1); refresh(); };
}
std::vector<int> MatrixPanel::visibleSlots() const {
    std::vector<int> v;
    for (int k = 0; k < kMatrixSlots; ++k) {
        const int base = P::mx1On + k * 4;
        if (proc.apvts.getRawParameterValue(paramId(base).s)->load() > 0.5f ||
            std::abs(proc.apvts.getRawParameterValue(paramId(base + 3).s)->load()) > 1e-6f)
            v.push_back(k);
    }
    return v;
}
void MatrixPanel::refresh() {
    const auto vs = visibleSlots();
    firstRow = juce::jlimit(0, std::max(0, int(vs.size()) - 3), firstRow);
    for (auto& r : rows) for (juce::Component* c : {(juce::Component*) r.on.get(), (juce::Component*) r.src.get(), (juce::Component*) r.dst.get(),
                                                    (juce::Component*) r.amt.get(), (juce::Component*) r.remove.get()}) c->setVisible(false);
    const int y0 = 36, rh = 32;
    for (int i = 0; i < 3 && firstRow + i < int(vs.size()); ++i) {
        auto& r = rows[size_t(vs[size_t(firstRow + i)])];
        const int y = y0 + i * rh;
        r.on->setBounds(10, y + 3, 22, 22);
        r.src->setBounds(36, y + 3, 92, 22);
        r.dst->setBounds(134, y + 3, 120, 22);
        r.amt->setBounds(260, y + 3, 58, 22);
        r.remove->setBounds(getWidth() - 30, y + 3, 22, 22);
        for (juce::Component* c : {(juce::Component*) r.on.get(), (juce::Component*) r.src.get(), (juce::Component*) r.dst.get(), (juce::Component*) r.amt.get(),
                                   (juce::Component*) r.remove.get()}) c->setVisible(true);
    }
    upButton.setVisible(vs.size() > 3);
    downButton.setVisible(vs.size() > 3);
    addButton.setEnabled(vs.size() < size_t(kMatrixSlots));
    repaint();
}
std::vector<juce::Component*> MatrixPanel::controls() {
    std::vector<juce::Component*> v;
    for (auto* c : getChildren()) if (c->isVisible()) v.push_back(c);
    return v;
}
void MatrixPanel::resized() {
    addButton.setBounds(getWidth() - 34, 8, 24, 22);
    upButton.setBounds(getWidth() - 88, 8, 24, 22);
    downButton.setBounds(getWidth() - 60, 8, 24, 22);
    refresh();
}
void MatrixPanel::paint(juce::Graphics& g) {
    drawPanel(g, getLocalBounds().toFloat(), "MODULATION MATRIX", 40.0f);
    // icone power do titulo (decorativo do mockup): indica se ha algum roteamento ligado
    bool any = false;
    for (int k = 0; k < kMatrixSlots; ++k) any = any || proc.apvts.getRawParameterValue(paramId(P::mx1On + k * 4).s)->load() > 0.5f;
    juce::Path pw;
    pw.addCentredArc(22.0f, 18.0f, 6.0f, 6.0f, 0.0f, 0.6f, 5.68f, true);
    g.setColour(any ? kNeon : kDim);
    g.strokePath(pw, juce::PathStrokeType(1.7f));
    g.drawLine(22.0f, 10.5f, 22.0f, 16.0f, 1.7f);
    const auto vs = visibleSlots();
    if (vs.empty()) {
        g.setColour(kDim);
        g.setFont(uiFont(12.0f));
        g.drawText("Clique em + para criar uma modulacao", getLocalBounds().withTrimmedTop(36).reduced(12, 0).removeFromTop(60), juce::Justification::centred);
    }
}

}  // namespace ui

namespace ui {

// ------------------------------------------------------------------ v1.1: arrastar modulacao ate um knob
int modDestForParam(int pi) {
    if (pi >= P::numGlobal) {
        const int l = (pi - P::numGlobal) / L::count;
        switch ((pi - P::numGlobal) % L::count) {
            case L::cutoff: return mdCutoff;
            case L::reso: return mdReso;
            case L::harmonic: return mdHarmonic;
            case L::level: return mdVolA + l;
            case L::pan: return mdPan;
            case L::oct: case L::semi: case L::fine: return mdPitch;
            case L::wtPos: return mdWtPos;
            case L::grSize: return mdGrainSize;
            case L::grDensity: return mdGrainDensity;
            case L::grPos: return mdGrainPos;
            case L::nColor: case L::nDensity: return mdNoise;
            default: return -1;
        }
    }
    switch (pi) {
        case P::drAmount: return mdDrive;
        case P::chMix: return mdChorus;
        case P::dlMix: return mdDelayMix;
        case P::dlFb: return mdDelayFb;
        case P::rvMix: return mdReverbMix;
        case P::evoAmount: return mdEvoAmount;
        case P::moAmount: return mdMotionAmount;
        case P::gfCutoff: return mdGlobalCutoff;
        case P::stWidth: return mdWidth;
        case P::ptMix: return mdParticleMix;
        case P::spMorph: return mdSpectralMorph;
        case P::tnAmount: return mdTensionAmount;
        default: return -1;
    }
}

bool Knob::isInterestedInDragSource(const SourceDetails& d) {
    return d.description.toString().startsWith("modsrc:") && modDestForParam(pid) >= 0;
}
void Knob::itemDropped(const SourceDetails& d) {
    dropHover = false;
    repaint();
    const int src = d.description.toString().fromFirstOccurrenceOf("modsrc:", false, false).getIntValue();
    if (onModDrop) onModDrop(src, modDestForParam(pid));
}
void Knob::paintOverChildren(juce::Graphics& g) {
    if (!dropHover) return;
    const int textH = 13;
    const float d = float(std::min(getWidth(), getHeight() - textH * 2 - 2));
    auto r = juce::Rectangle<float>((float(getWidth()) - d) * 0.5f, 0.0f, d, d).reduced(1.0f);
    g.setColour(kLime.withAlpha(0.25f));
    g.fillEllipse(r);
    g.setColour(kLime);
    g.drawEllipse(r, 2.0f);
}

void ModSourceButton::mouseDrag(const juce::MouseEvent& e) {
    if (e.getDistanceFromDragStart() < 6) return;
    if (auto* c = juce::DragAndDropContainer::findParentDragContainerFor(this))
        if (!c->isDragAndDropActive()) {
            juce::Image img(juce::Image::ARGB, 64, 20, true);
            {
                juce::Graphics g(img);
                g.setColour(kNeon.withAlpha(0.85f));
                g.fillRoundedRectangle(0, 0, 64, 20, 4.0f);
                g.setColour(juce::Colours::black);
                g.setFont(uiFont(11.0f, true));
                g.drawText(getButtonText(), 0, 0, 64, 20, juce::Justification::centred);
            }
            c->startDragging("modsrc:" + juce::String(src), this, juce::ScaledImage(img));
        }
}

// ------------------------------------------------------------------ v1.1: EDITOR DE WAVETABLE
WaveEditor::WaveEditor(AtmosProcessor& p) : proc(p) {
    for (auto* b : {&prev, &next, &addF, &delF, &sine, &smooth, &norm, &morphF, &save, &close}) addAndMakeVisible(b);
    prev.setTooltip("Quadro anterior");
    next.setTooltip("Proximo quadro");
    addF.setTooltip("Duplica o quadro atual (ate 64)");
    delF.setTooltip("Apaga o quadro atual");
    sine.setTooltip("Troca o quadro por uma senoide");
    smooth.setTooltip("Suaviza o quadro (tira cliques e agudos)");
    norm.setTooltip("Normaliza o quadro (pico = 1)");
    morphF.setTooltip("Preenche os quadros do meio misturando o primeiro com o ultimo");
    save.setTooltip("Grava como tabela do usuario (pasta Wavetables) e usa nesta camada");
    close.setTooltip("Fecha sem gravar o que nao foi salvo");
    prev.onClick = [this] { frame = std::max(0, frame - 1); repaint(); };
    next.onClick = [this] { frame = std::min(int(frames.size()) - 1, frame + 1); repaint(); };
    addF.onClick = [this] {
        if (frames.size() >= 64 || frames.empty()) return;
        frames.insert(frames.begin() + frame + 1, frames[size_t(frame)]);
        ++frame;
        dirty = true;
        repaint();
    };
    delF.onClick = [this] {
        if (frames.size() <= 1) return;
        frames.erase(frames.begin() + frame);
        frame = std::min(frame, int(frames.size()) - 1);
        dirty = true;
        repaint();
    };
    sine.onClick = [this] {
        auto& f = frames[size_t(frame)];
        for (size_t i = 0; i < f.size(); ++i) f[i] = std::sin(kTwoPiF * float(i) / float(f.size()));
        dirty = true;
        repaint();
    };
    smooth.onClick = [this] {
        auto& f = frames[size_t(frame)];
        std::vector<float> o(f.size());
        const int n = int(f.size());
        for (int i = 0; i < n; ++i) {
            float acc = 0;
            for (int k = -8; k <= 8; ++k) acc += f[size_t((i + k + n) % n)];
            o[size_t(i)] = acc / 17.0f;
        }
        f = o;
        dirty = true;
        repaint();
    };
    norm.onClick = [this] {
        auto& f = frames[size_t(frame)];
        float pk = 0, dc = 0;
        for (float v : f) dc += v;
        dc /= float(std::max<size_t>(1, f.size()));
        for (auto& v : f) { v -= dc; pk = std::max(pk, std::abs(v)); }
        if (pk > 1e-6f) for (auto& v : f) v /= pk;
        dirty = true;
        repaint();
    };
    morphF.onClick = [this] {
        const int n = int(frames.size());
        if (n < 3) return;
        for (int k = 1; k < n - 1; ++k) {
            const float t = float(k) / float(n - 1);
            for (size_t i = 0; i < frames[0].size(); ++i) frames[size_t(k)][i] = frames[0][i] * (1.0f - t) + frames[size_t(n - 1)][i] * t;
        }
        dirty = true;
        repaint();
    };
    save.onClick = [this] {
        juce::String err;
        const auto nm = tableName.startsWith("Edit ") ? tableName : "Edit " + tableName;
        proc.noteUserInteraction();
        if (!proc.saveEditedWavetable(layer, frames, nm, err)) juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "EPINOX ATMOS", err);
        else { dirty = false; tableName = nm; repaint(); }
    };
    close.onClick = [this] { setVisible(false); if (onClose) onClose(); };
}

void WaveEditor::open(int l) {
    layer = juce::jlimit(0, 3, l);
    frames = proc.wavetableFrames(layer);
    if (frames.empty()) frames.assign(1, std::vector<float>(size_t(Wavetable::kSize), 0.0f));
    const int tab = juce::roundToInt(proc.apvts.getRawParameterValue(paramId(layerBase(layer) + L::wtTable).s)->load());
    tableName = tab == kNumBuiltinTables ? proc.layerWavetableName(layer) : juce::StringArray::fromTokens(kWaveTables, "|", "")[tab];
    if (tableName.isEmpty()) tableName = "EPINOX Table";
    const float pos = proc.apvts.getRawParameterValue(paramId(layerBase(layer) + L::wtPos).s)->load();
    frame = juce::jlimit(0, int(frames.size()) - 1, juce::roundToInt(pos * float(frames.size() - 1)));
    dirty = false;
    setVisible(true);
    toFront(true);
    repaint();
}

juce::Rectangle<float> WaveEditor::drawArea() const { return getLocalBounds().toFloat().reduced(12.0f).withTrimmedTop(26.0f).withTrimmedBottom(34.0f); }

void WaveEditor::resized() {
    auto r = getLocalBounds().reduced(12).removeFromBottom(26);
    for (auto* b : {&prev, &next}) b->setBounds(r.removeFromLeft(30)), r.removeFromLeft(4);
    for (auto* b : {&addF, &delF, &sine, &smooth, &norm, &morphF}) b->setBounds(r.removeFromLeft(70)), r.removeFromLeft(4);
    close.setBounds(r.removeFromRight(70));
    r.removeFromRight(4);
    save.setBounds(r.removeFromRight(70));
}

void WaveEditor::paint(juce::Graphics& g) {
    const auto b = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff070a0a));
    g.fillRoundedRectangle(b, 6.0f);
    g.setColour(kNeon.withAlpha(0.6f));
    g.drawRoundedRectangle(b.reduced(0.5f), 6.0f, 1.0f);
    g.setColour(kText);
    g.setFont(uiFont(12.0f, true, 0.2f));
    g.drawText("WAVETABLE EDITOR  -  LAYER " + juce::String::charToString(juce::juce_wchar('A' + layer)) + "  -  " + tableName + (dirty ? "  *" : ""),
               12, 6, 520, 18, juce::Justification::centredLeft);
    g.setColour(kDim);
    g.setFont(uiFont(10.5f));
    g.drawText("quadro " + juce::String(frame + 1) + " de " + juce::String(int(frames.size())) + "   (arraste para desenhar)", b.getWidth() - 290, 6, 278, 18,
               juce::Justification::centredRight);
    const auto a = drawArea();
    g.setColour(juce::Colour(0xff0b1010));
    g.fillRect(a);
    g.setColour(kEdge);
    g.drawRect(a, 1.0f);
    g.drawHorizontalLine(int(a.getCentreY()), a.getX(), a.getRight());
    if (frames.empty()) return;
    auto path = [&](const std::vector<float>& f) {
        juce::Path p;
        const int n = int(f.size());
        for (int x = 0; x <= int(a.getWidth()); ++x) {
            const float v = f[size_t(std::min(n - 1, int(float(x) / a.getWidth() * float(n))))];
            const float y = a.getCentreY() - juce::jlimit(-1.2f, 1.2f, v) * a.getHeight() * 0.45f;
            if (x == 0) p.startNewSubPath(a.getX() + float(x), y);
            else p.lineTo(a.getX() + float(x), y);
        }
        return p;
    };
    for (int k : {frame - 1, frame + 1})
        if (k >= 0 && k < int(frames.size())) { g.setColour(kNeonDim.withAlpha(0.35f)); g.strokePath(path(frames[size_t(k)]), juce::PathStrokeType(1.0f)); }
    const auto p = path(frames[size_t(frame)]);
    g.setColour(kNeon.withAlpha(0.25f));
    g.strokePath(p, juce::PathStrokeType(5.0f));
    g.setColour(kNeon);
    g.strokePath(p, juce::PathStrokeType(1.6f));
}

void WaveEditor::drawTo(juce::Point<float> pt) {
    if (frames.empty()) return;
    const auto a = drawArea();
    auto& f = frames[size_t(frame)];
    const int n = int(f.size());
    auto idx = [&](float x) { return juce::jlimit(0, n - 1, int((x - a.getX()) / a.getWidth() * float(n))); };
    auto val = [&](float y) { return juce::jlimit(-1.0f, 1.0f, (a.getCentreY() - y) / (a.getHeight() * 0.45f)); };
    int i0 = idx(last.x), i1 = idx(pt.x);
    float v0 = val(last.y), v1 = val(pt.y);
    if (i0 > i1) { std::swap(i0, i1); std::swap(v0, v1); }
    for (int i = i0; i <= i1; ++i) f[size_t(i)] = i1 == i0 ? v1 : v0 + (v1 - v0) * float(i - i0) / float(i1 - i0);
    last = pt;
    dirty = true;
    repaint();
}
void WaveEditor::mouseDown(const juce::MouseEvent& e) { if (drawArea().contains(e.position)) { last = e.position; drawTo(e.position); } }
void WaveEditor::mouseDrag(const juce::MouseEvent& e) { if (drawArea().expanded(40).contains(e.position)) drawTo(e.position); }

// ------------------------------------------------------------------ v1.1: NAVEGADOR DE PRESETS
PresetBrowser::PresetBrowser(AtmosProcessor& p) : proc(p) {
    search.setTextToShowWhenEmpty("buscar: nome, familia, categoria ou tag", kDim);
    search.onTextChange = [this] { rebuild(); };
    search.setFont(uiFont(13.0f));
    filter.setTooltip("Filtro: familia, categoria, tag, estrelas ou favoritos");
    filter.onChange = [this] { rebuild(); };
    list.setRowHeight(24);
    list.setColour(juce::ListBox::backgroundColourId, juce::Colour(0xff0a0e0e));
    tags.setTextToShowWhenEmpty("suas tags, separadas por virgula", kDim);
    tags.setTooltip("Tags do usuario (as da fabrica aparecem acima)");
    tags.onReturnKey = [this] { if (current.isNotEmpty()) proc.setUserTags(current, juce::StringArray::fromTokens(tags.getText(), ",", "")); rebuild(); };
    tags.onFocusLost = tags.onReturnKey;
    note.setMultiLine(true, true);
    note.setReturnKeyStartsNewLine(true);
    note.setTextToShowWhenEmpty("nota: onde usar no set, com que faixa, ideias...", kDim);
    note.onFocusLost = [this] { if (current.isNotEmpty()) proc.setPresetNote(current, note.getText()); };
    note.onTextChange = [this] { if (current.isNotEmpty()) proc.setPresetNote(current, note.getText()); };
    for (int i = 0; i < 5; ++i) {
        auto& b = starBtn[size_t(i)];
        b.setButtonText(juce::String::charToString(juce::juce_wchar(0x2605)));
        b.setTooltip(juce::String(i + 1) + " estrela(s) (clique de novo para tirar)");
        b.onClick = [this, i] {
            if (current.isEmpty()) return;
            proc.setPresetStars(current, proc.presetStars(current) == i + 1 ? 0 : i + 1);
            showDetails();
            list.repaint();
        };
        addAndMakeVisible(b);
    }
    loadBtn.onClick = [this] { if (current.isNotEmpty()) load(current); };
    closeBtn.onClick = [this] { setVisible(false); if (onClose) onClose(); };
    favBtn.setClickingTogglesState(false);
    favBtn.onClick = [this] { if (current.isNotEmpty()) { proc.toggleFavourite(current); showDetails(); list.repaint(); } };
    for (juce::Component* c : {(juce::Component*) &search, (juce::Component*) &filter, (juce::Component*) &list, (juce::Component*) &tags, (juce::Component*) &note,
                               (juce::Component*) &loadBtn, (juce::Component*) &closeBtn, (juce::Component*) &favBtn, (juce::Component*) &menuBtn})
        addAndMakeVisible(c);
    menuBtn.setTooltip("Salvar como, importar, exportar, pasta de presets");
    menuBtn.onClick = [this] { if (onMenu) onMenu(); };
}

void PresetBrowser::open() {
    filter.clear(juce::dontSendNotification);
    int id = 1;
    filter.addItem("Todos os presets", id++);
    filter.addItem("Favoritos", id++);
    filter.addItem("3 estrelas ou mais", id++);
    filter.addItem("Presets do usuario", id++);
    filter.addSeparator();
    juce::StringArray fams, cats;
    for (int i = 0; i < kNumFactoryPresets; ++i) { fams.addIfNotAlreadyThere(kFactoryPresets[i].family); cats.addIfNotAlreadyThere(kFactoryPresets[i].category); }
    cats.sortNatural();
    filter.addSectionHeading("Familias");
    for (auto& f : fams) filter.addItem("familia: " + f, id++);
    filter.addSectionHeading("Categorias");
    for (auto& c : cats) filter.addItem("categoria: " + c, id++);
    filter.addSectionHeading("Tags");
    for (auto& t : proc.allTags()) filter.addItem("tag: " + t, id++);
    filter.setSelectedId(1, juce::dontSendNotification);
    current = proc.getPresetName();
    rebuild();
    setVisible(true);
    toFront(true);
    search.grabKeyboardFocus();
}

void PresetBrowser::rebuild() {
    items.clear();
    const auto q = search.getText().trim().toLowerCase();
    const auto f = filter.getText();
    auto passes = [&](const juce::String& name, const juce::String& fam, const juce::String& cat, bool user) {
        const auto tg = proc.presetTags(name);
        if (q.isNotEmpty() && !(name + " " + fam + " " + cat + " " + tg.joinIntoString(" ")).toLowerCase().contains(q)) return false;
        if (f == "Favoritos") return proc.isFavourite(name);
        if (f == "3 estrelas ou mais") return proc.presetStars(name) >= 3;
        if (f == "Presets do usuario") return user;
        if (f.startsWith("familia: ")) return fam == f.fromFirstOccurrenceOf("familia: ", false, false);
        if (f.startsWith("categoria: ")) return cat == f.fromFirstOccurrenceOf("categoria: ", false, false);
        if (f.startsWith("tag: ")) return tg.contains(f.fromFirstOccurrenceOf("tag: ", false, false));
        return true;
    };
    for (int i = 0; i < kNumFactoryPresets; ++i)
        if (passes(kFactoryPresets[i].name, kFactoryPresets[i].family, kFactoryPresets[i].category, false)) items.add(kFactoryPresets[i].name);
    for (const auto& file : proc.userPresetFiles())
        if (passes(file.getFileNameWithoutExtension(), "User", "User", true)) items.add(file.getFileNameWithoutExtension());
    list.updateContent();
    const int row = items.indexOf(current);
    if (row >= 0) list.selectRow(row, true, true);
    else list.deselectAllRows();
    list.repaint();
    showDetails();
}

void PresetBrowser::paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool selected) {
    if (row < 0 || row >= items.size()) return;
    const auto& n = items[row];
    if (selected) { g.setColour(kNeon.withAlpha(0.15f)); g.fillRect(0, 0, w, h); }
    g.setColour(n == proc.getPresetName() ? kNeon : kText);
    g.setFont(uiFont(13.0f, n == proc.getPresetName()));
    g.drawText(n, 10, 0, w / 2, h, juce::Justification::centredLeft);
    juce::String fam = "User", cat;
    for (int i = 0; i < kNumFactoryPresets; ++i) if (n == kFactoryPresets[i].name) { fam = kFactoryPresets[i].family; cat = kFactoryPresets[i].category; }
    g.setColour(kDim);
    g.setFont(uiFont(11.0f));
    g.drawText(fam + (cat.isNotEmpty() ? "  /  " + cat : juce::String()), w / 2, 0, w / 2 - 90, h, juce::Justification::centredLeft);
    const int st = proc.presetStars(n);
    juce::String stars;
    for (int k = 0; k < 5; ++k) stars += juce::String::charToString(juce::juce_wchar(k < st ? 0x2605 : 0x2606));
    g.setColour(st > 0 ? kLime : kTrack);
    g.drawText(stars, w - 88, 0, 70, h, juce::Justification::centredRight);
    if (proc.isFavourite(n)) { g.setColour(kNeon); g.drawText("*", w - 16, 0, 12, h, juce::Justification::centred); }
}

void PresetBrowser::selectedRowsChanged(int row) {
    if (row >= 0 && row < items.size()) { current = items[row]; showDetails(); }
}
void PresetBrowser::listBoxItemDoubleClicked(int row, const juce::MouseEvent&) {
    if (row >= 0 && row < items.size()) load(items[row]);
}

void PresetBrowser::load(const juce::String& name) {
    proc.noteUserInteraction();
    for (int i = 0; i < kNumFactoryPresets; ++i) if (name == kFactoryPresets[i].name) { proc.loadFactoryPreset(i); list.repaint(); return; }
    for (const auto& f : proc.userPresetFiles()) if (f.getFileNameWithoutExtension() == name) { proc.loadUserPreset(f); list.repaint(); return; }
}

void PresetBrowser::showDetails() {
    const int st = current.isNotEmpty() ? proc.presetStars(current) : 0;
    for (int i = 0; i < 5; ++i) starBtn[size_t(i)].setToggleState(i < st, juce::dontSendNotification);
    tags.setText(proc.userTags(current).joinIntoString(", "), juce::dontSendNotification);
    note.setText(proc.presetNote(current), juce::dontSendNotification);
    favBtn.setButtonText(proc.isFavourite(current) ? "FAVORITO *" : "FAVORITAR");
    repaint();
}

void PresetBrowser::resized() {
    auto r = getLocalBounds().reduced(16);
    r.removeFromTop(30);
    auto top = r.removeFromTop(28);
    filter.setBounds(top.removeFromRight(260));
    top.removeFromRight(8);
    search.setBounds(top);
    r.removeFromTop(10);
    auto right = r.removeFromRight(330);
    r.removeFromRight(12);
    list.setBounds(r);
    auto rr = right;
    rr.removeFromTop(64);   // nome, familia, tags da fabrica (desenhados)
    auto stars = rr.removeFromTop(28);
    for (auto& b : starBtn) { b.setBounds(stars.removeFromLeft(34)); stars.removeFromLeft(4); }
    favBtn.setBounds(stars.removeFromRight(110));
    rr.removeFromTop(26);
    tags.setBounds(rr.removeFromTop(26));
    rr.removeFromTop(24);
    auto bottom = rr.removeFromBottom(36);
    loadBtn.setBounds(bottom.removeFromLeft(110));
    bottom.removeFromLeft(8);
    menuBtn.setBounds(bottom.removeFromLeft(100));
    closeBtn.setBounds(bottom.removeFromRight(100));
    rr.removeFromBottom(10);
    note.setBounds(rr);
}

void PresetBrowser::paint(juce::Graphics& g) {
    const auto b = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff060909));
    g.fillRoundedRectangle(b, 8.0f);
    g.setColour(kNeon.withAlpha(0.6f));
    g.drawRoundedRectangle(b.reduced(0.5f), 8.0f, 1.2f);
    g.setColour(kText);
    g.setFont(uiFont(15.0f, true, 0.3f));
    g.drawText("EPINOX ATMOS  -  PRESET BROWSER", 16, 10, 500, 22, juce::Justification::centredLeft);
    g.setColour(kDim);
    g.setFont(uiFont(11.0f));
    g.drawText(juce::String(items.size()) + " presets", int(b.getWidth()) - 216, 10, 200, 22, juce::Justification::centredRight);
    // detalhes
    const auto rx = int(b.getWidth()) - 16 - 330;
    const int ry = 16 + 30 + 28 + 10;
    g.setColour(kNeon);
    g.setFont(uiFont(16.0f, true));
    g.drawText(current, rx, ry, 330, 22, juce::Justification::centredLeft);
    juce::String fam = "User", cat = "", ftags;
    for (int i = 0; i < kNumFactoryPresets; ++i) if (current == kFactoryPresets[i].name) { fam = kFactoryPresets[i].family; cat = kFactoryPresets[i].category; ftags = kFactoryPresets[i].tags; }
    g.setColour(kText);
    g.setFont(uiFont(11.5f));
    g.drawText(fam + (cat.isNotEmpty() ? "  /  " + cat : juce::String()), rx, ry + 22, 330, 16, juce::Justification::centredLeft);
    g.setColour(kDim);
    g.drawFittedText(ftags.replace(",", "  "), rx, ry + 40, 330, 22, juce::Justification::centredLeft, 2);
    g.drawText("TAGS DO USUARIO", rx, ry + 64 + 28 + 6, 200, 16, juce::Justification::centredLeft);
    g.drawText("NOTA", rx, ry + 64 + 28 + 26 + 26 + 4, 200, 16, juce::Justification::centredLeft);
}

void SpectrumView::paint(juce::Graphics& g) {
    const auto b = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff090d0e));
    g.fillRoundedRectangle(b, 4.0f);
    g.setColour(kEdge);
    g.drawRoundedRectangle(b.reduced(0.5f), 4.0f, 1.0f);
    const bool on = proc.apvts.getRawParameterValue("sp_on")->load() > 0.5f;
    const auto in = b.reduced(4.0f, 6.0f);
    juce::Path p, f;
    for (int k = 0; k < 64; ++k) {
        const float v = proc.coreEngine().spectralBand(k);
        smooth[size_t(k)] = std::max(v, smooth[size_t(k)] * 0.86f);
        const float db = juce::jlimit(-60.0f, 0.0f, gainToDb(smooth[size_t(k)] + 1e-6f));
        const float x = in.getX() + in.getWidth() * float(k) / 63.0f, y = in.getBottom() - in.getHeight() * (db + 60.0f) / 60.0f;
        if (k == 0) { p.startNewSubPath(x, y); f.startNewSubPath(x, in.getBottom()); f.lineTo(x, y); }
        else { p.lineTo(x, y); f.lineTo(x, y); }
    }
    f.lineTo(in.getRight(), in.getBottom());
    f.closeSubPath();
    const auto col = on ? kNeon : kNeonDim;
    g.setGradientFill(juce::ColourGradient(col.withAlpha(0.45f), 0, in.getY(), col.withAlpha(0.03f), 0, in.getBottom(), false));
    g.fillPath(f);
    g.setColour(col.withAlpha(0.25f));
    g.strokePath(p, juce::PathStrokeType(4.0f));
    g.setColour(col);
    g.strokePath(p, juce::PathStrokeType(1.4f));
    if (!on) {
        g.setColour(kDim);
        g.setFont(uiFont(11.0f));
        g.drawText("OFF", b, juce::Justification::centred);
    }
}

void ParticleView::paint(juce::Graphics& g) {
    const auto b = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff060908));
    g.fillRoundedRectangle(b, 4.0f);
    const int grains = proc.coreEngine().activeGrains();
    const bool on = proc.apvts.getRawParameterValue("pt_on")->load() > 0.5f;
    juce::Random r(42);
    const int n = juce::jlimit(0, 400, grains * 3 + (on ? 20 : 0));
    for (int i = 0; i < n; ++i) {
        const float a = r.nextFloat() * 6.283f, d = std::pow(r.nextFloat(), 0.6f);
        const float x = b.getCentreX() + std::cos(a + t * (0.2f + r.nextFloat())) * d * b.getWidth() * 0.48f;
        const float y = b.getCentreY() + std::sin(a * 1.3f + t * 0.3f) * d * b.getHeight() * 0.3f - (x - b.getCentreX()) * 0.25f;
        g.setColour((i % 5 == 0 ? kLime : kNeon).withAlpha(0.25f + 0.6f * r.nextFloat()));
        const float sz = 0.8f + 1.6f * r.nextFloat();
        g.fillEllipse(x, y, sz, sz);
    }
    g.setColour(kDim);
    g.setFont(uiFont(9.5f));
    g.drawText(juce::String(grains) + " graos", b.reduced(4, 2), juce::Justification::bottomRight);
}

void LiveBar::paint(juce::Graphics& g) {
    const auto b = getLocalBounds().toFloat();
    const float v = juce::jlimit(0.0f, 1.0f, get ? get() : 0.0f);
    g.setColour(kDim);
    g.setFont(uiFont(10.5f, true, 0.1f));
    g.drawText(label, b.withHeight(14), juce::Justification::centredLeft);
    const auto bar = juce::Rectangle<float>(b.getX(), b.getY() + 18, b.getWidth(), 8);
    g.setColour(kTrack);
    g.fillRoundedRectangle(bar, 3.0f);
    g.setGradientFill(juce::ColourGradient(kNeonDim, bar.getX(), 0, kLime, bar.getRight(), 0, false));
    g.fillRoundedRectangle(bar.withWidth(bar.getWidth() * v), 3.0f);
    g.setColour(kText);
    g.setFont(uiFont(10.5f));
    g.drawText(juce::String(juce::roundToInt(v * 100.0f)) + "%", b.withHeight(14), juce::Justification::centredRight);
}

}  // namespace ui

// ====================================================================================================== editor
using namespace ui;

ui::Knob* AtmosEditor::knob(juce::Component& parent, int pid, const juce::String& name, const juce::String& tip, juce::Rectangle<int> b) {
    auto* k = own(new Knob(proc, pid, name, tip));
    k->setBounds(b);
    parent.addAndMakeVisible(k);
    return k;
}
ui::Toggle* AtmosEditor::toggle(juce::Component& parent, int pid, const juce::String& txt, const juce::String& tip, juce::Rectangle<int> b) {
    auto* t = own(new Toggle(proc, pid, txt, tip));
    t->setBounds(b);
    parent.addAndMakeVisible(t);
    return t;
}
ui::Choice* AtmosEditor::choice(juce::Component& parent, int pid, const juce::String& tip, juce::Rectangle<int> b) {
    auto* c = own(new Choice(proc, pid, tip));
    c->setBounds(b);
    parent.addAndMakeVisible(c);
    return c;
}
juce::TextButton* AtmosEditor::button(juce::Component& parent, const juce::String& txt, const juce::String& tip, juce::Rectangle<int> b, std::function<void()> fn) {
    auto* t = own(new juce::TextButton(txt));
    t->setTooltip(tip);
    t->setBounds(b);
    t->onClick = std::move(fn);
    parent.addAndMakeVisible(t);
    return t;
}
juce::Label* AtmosEditor::label(juce::Component& parent, const juce::String& txt, juce::Rectangle<int> b, float size) {
    auto* l = own(new juce::Label("", txt));
    l->setFont(uiFont(size, true, 0.18f));
    l->setColour(juce::Label::textColourId, kText);
    l->setBounds(b);
    l->setInterceptsMouseClicks(false, false);
    parent.addAndMakeVisible(l);
    return l;
}

AtmosEditor::AtmosEditor(AtmosProcessor& p) : AudioProcessorEditor(&p), proc(p) {
    setLookAndFeel(&look);
    logo = juce::ImageCache::getFromMemory(BinaryData::epinoxlogo_png, BinaryData::epinoxlogo_pngSize);
    root.ed = this;
    addAndMakeVisible(root);

    // ---------------- esquerda
    modes.setBounds(36, 176, 304, 212);
    root.addAndMakeVisible(modes);
    layers.setBounds(36, 432, 304, 128);
    layers.onSelect = [this](int l) { selectLayer(l); showPage(pageLayer); };
    root.addAndMakeVisible(layers);
    button(root, "+", "Liga a proxima camada desligada", {318, 408, 26, 20}, [this] {
        for (int l = 0; l < 4; ++l) {
            const int pi = layerBase(l) + L::on;
            if (proc.param(pi)->getValue() < 0.5f) { proc.noteUserInteraction(); proc.setParamPlain(pi, 1.0f); selectLayer(l); showPage(pageLayer); break; }
        }
    });

    // ---------------- centro: motor da camada selecionada
    static const char* engNames[5] = {"SYNTH", "NOISE", "WAVETABLE", "GRANULAR", "SAMPLE"};
    static const char* engTips[5] = {"Osciladores (subtrativo e aditivo)", "COSMIC NOISE ENGINE", "Tabelas de ondas (10 bancos + importar)",
                                     "Sintese granular a partir de uma fonte", "Reproducao de audio (WAV/AIFF, arraste e solte)"};
    for (int i = 0; i < 5; ++i) {
        auto& t = engTabs[size_t(i)];
        t.setButtonText(engNames[i]);
        t.setTooltip(juce::String("Motor da camada selecionada: ") + engTips[i]);
        t.setBounds(384 + i * 112, 150, 108, 26);
        t.onClick = [this, i] { proc.noteUserInteraction(); proc.setParamPlain(layerBase(layerSel) + L::engine, float(i)); updateLayerPageVisibility(); showPage(pageLayer); };
        root.addAndMakeVisible(t);
    }
    const juce::Rectangle<int> display(376, 184, 688, 268);
    nebula.setBounds(display);
    root.addAndMakeVisible(nebula);
    static const char* pageNames[numPages] = {"NEBULA", "LAYER", "MOD", "MOTION", "ADV", "FX", "TENSION", "TONAL", "MIX", "GEN", "VOICE"};
    static const char* pageTips[numPages] = {"Visualizador da atmosfera", "Parametros da camada selecionada", "LFO 1, LFO 2 e LFO da camada",
                                             "INFINITE MOTION e filtro global", "Avancado: PARTICLE e SPECTRAL", "DRIVE, CHORUS, DELAY e REVERB",
                                             "TENSION ENGINE", "TONALITY ENGINE (tom, escala, intervalos)", "MIX FIT e DUCKING", "ATMOS GENERATOR",
                                             "Vozes, qualidade, estereo, saida e MIDI Learn"};
    for (int i = 1; i < numPages; ++i) {
        pages[size_t(i)].setBounds(display.withTrimmedTop(32));
        root.addChildComponent(pages[size_t(i)]);
    }
    for (int i = 0; i < numPages; ++i) {
        auto& t = pageTabs[size_t(i)];
        t.setButtonText(pageNames[i]);
        t.setTooltip(pageTips[i]);
        t.setBounds(382 + i * 61, 189, 57, 22);
        t.onClick = [this, i] { showPage(i); };
        root.addAndMakeVisible(t);
    }
    // macros
    struct M { int pid; const char* name; const char* tip; };
    const M ms[6] = {{P::mDepth, "DEPTH", "Profundidade: distancia, graves, reverb e largura"},
                     {P::mEvolution, "EVOLUTION", "Intensidade das transformacoes: EVOLUTION, troca de camadas, profundidade da modulacao"},
                     {P::mEmotion, "EMOTION", "Personalidade harmonica: brilho, harmonicos, shimmer, tensao (depende do modo)"},
                     {P::mDensity, "DENSITY", "Quantidade de elementos: unison, ruido, graos, camadas C/D, chorus"},
                     {P::mMotion, "MOTION", "Movimento interno: INFINITE MOTION, LFOs, auto pan, varredura dos graos"},
                     {P::mSpace, "SPACE", "Espacialidade: reverb, decay, delay e largura"}};
    for (int i = 0; i < 6; ++i) knob(root, ms[i].pid, ms[i].name, juce::String(ms[i].tip) + "\n50% = neutro", {396 + i * 110, 458, 96, 106});

    buildLayerPage();
    buildPages();

    // ---------------- direita: EVOLUTION
    evoOn = std::make_unique<Toggle>(proc, P::evoOn, "", "Liga/desliga o EVOLUTION ENGINE");
    evoOn->setBounds(1094, 152, 24, 24);
    root.addAndMakeVisible(*evoOn);
    curve.setBounds(1094, 180, 198, 106);
    curve.setTooltip("Arraste os pontos. Duplo clique cria/apaga. Shift + arrastar no trecho = curvatura (Custom Curve)");
    root.addAndMakeVisible(curve);
    evoTime = std::make_unique<Knob>(proc, P::evoTime, "TIME", "Duracao do ciclo (100 ms a 300 s)");
    evoTime->setBounds(1300, 176, 56, 72);
    root.addAndMakeVisible(*evoTime);
    evoAmount = std::make_unique<Knob>(proc, P::evoAmount, "AMOUNT", "Intensidade da transformacao");
    evoAmount->setBounds(1358, 176, 56, 72);
    root.addAndMakeVisible(*evoAmount);
    evoCurve = std::make_unique<Choice>(proc, P::evoCurve, "Forma entre os pontos");
    evoCurve->setBounds(1300, 250, 114, 20);
    root.addAndMakeVisible(*evoCurve);
    evoPlay = std::make_unique<Choice>(proc, P::evoPlay, "One Shot / Loop / Ping Pong / Random");
    evoPlay->setBounds(1300, 272, 56, 18);
    root.addAndMakeVisible(*evoPlay);
    evoTrig = std::make_unique<Choice>(proc, P::evoTrig, "Continuous (global) / Per Note (cada nota) / Transport Sync");
    evoTrig->setBounds(1358, 272, 56, 18);
    root.addAndMakeVisible(*evoTrig);
    evoSync = std::make_unique<Toggle>(proc, P::evoSync, "SYNC", "TIME em compassos do BPM");
    evoSync->setBounds(1300, 154, 48, 18);
    root.addAndMakeVisible(*evoSync);
    evoBars = std::make_unique<Choice>(proc, P::evoBars, "Duracao em compassos (com SYNC)");
    evoBars->setBounds(1352, 154, 62, 18);
    root.addAndMakeVisible(*evoBars);
    // ---------------- direita: PARTICLE ENGINE
    toggle(root, P::ptOn, "", "Liga/desliga o PARTICLE ENGINE (nuvem de graos tirada do proprio som)", {1094, 304, 24, 24});
    choice(root, P::ptMode, "Modo das particulas", {1098, 332, 186, 22});
    knob(root, P::ptGrain, "GRAIN", "Tamanho dos graos (5 a 2000 ms)", {1092, 358, 64, 68});
    knob(root, P::ptSpread, "SPREAD", "Distribuicao no tempo e no estereo", {1156, 358, 64, 68});
    knob(root, P::ptMix, "MIX", "Intensidade da nuvem de particulas", {1220, 358, 64, 68});
    particleView.setBounds(1290, 306, 124, 116);
    root.addAndMakeVisible(particleView);
    // ---------------- direita: SPECTRAL MORPH
    toggle(root, P::spOn, "", "Liga/desliga o SPECTRAL MORPH (STFT: muda o espectro de verdade)", {1094, 442, 24, 24});
    spectrumView.setBounds(1094, 470, 206, 90);
    spectrumView.setInterceptsMouseClicks(false, false);
    root.addAndMakeVisible(spectrumView);
    knob(root, P::spMorph, "MORPH", "Quanto do som passa pela transformacao espectral", {1304, 464, 56, 96});
    knob(root, P::spTone, "TONE", "Inclinacao espectral (50% = neutro)", {1360, 464, 56, 96});

    // ---------------- baixo: ENVELOPE
    env1Btn.setBounds(244, 580, 52, 22);
    env2Btn.setBounds(298, 580, 52, 22);
    env1Btn.setTooltip("ENV 1: amplitude (volume de cada nota)");
    env2Btn.setTooltip("ENV 2: modulacao (filtro e matriz)");
    env1Btn.onClick = [this] { envSel = 0; updateEnvLfoAttachments(); };
    env2Btn.onClick = [this] { envSel = 1; updateEnvLfoAttachments(); };
    root.addAndMakeVisible(env1Btn);
    root.addAndMakeVisible(env2Btn);
    envA = std::make_unique<Knob>(proc, P::e1A, "A", "Attack (0 a 60 s)");
    envD = std::make_unique<Knob>(proc, P::e1D, "D", "Decay (1 ms a 60 s)");
    envS = std::make_unique<Knob>(proc, P::e1S, "S", "Sustain");
    envR = std::make_unique<Knob>(proc, P::e1R, "R", "Release (1 ms a 120 s)");
    int ex = 30;
    for (auto* k : {envA.get(), envD.get(), envS.get(), envR.get()}) { k->setBounds(ex, 608, 78, 106); root.addAndMakeVisible(k); ex += 80; }
    {
        auto* c1 = choice(root, P::e1Curve, "Curva do ENV 1 (Linear / Exponential)", {128, 580, 66, 22});
        auto* c2 = choice(root, P::e2Curve, "Curva do ENV 2 (Linear / Exponential)", {128, 580, 66, 22});
        auto* lp = toggle(root, P::e2Loop, "LOOP", "ENV 2 em loop (repete ataque/decay enquanto a nota soa)", {198, 580, 42, 22});
        c1->getProperties().set("env", 1);
        c2->getProperties().set("env", 2);
        lp->getProperties().set("env", 2);
    }
    // ---------------- baixo: LFO
    lfo1Btn.setBounds(586, 580, 54, 22);
    lfo2Btn.setBounds(644, 580, 54, 22);
    lfo1Btn.onClick = [this] { lfoSel = 0; updateEnvLfoAttachments(); };
    lfo2Btn.onClick = [this] { lfoSel = 1; updateEnvLfoAttachments(); };
    root.addAndMakeVisible(lfo1Btn);
    root.addAndMakeVisible(lfo2Btn);
    lfoShape = std::make_unique<Choice>(proc, P::l1Shape, "Forma do LFO");
    lfoShape->setBounds(382, 608, 156, 24);
    root.addAndMakeVisible(*lfoShape);
    lfoSync = std::make_unique<Toggle>(proc, P::l1Sync, "SYNC", "Sincroniza com o BPM");
    lfoSync->setBounds(544, 608, 50, 24);
    root.addAndMakeVisible(*lfoSync);
    lfoDiv = std::make_unique<Choice>(proc, P::l1Div, "Divisao (com SYNC)");
    lfoDiv->setBounds(598, 608, 100, 24);
    root.addAndMakeVisible(*lfoDiv);
    lfoRate = std::make_unique<Knob>(proc, P::l1Rate, "RATE", "Velocidade (0.001 a 30 Hz)");
    lfoDepth = std::make_unique<Knob>(proc, P::l1Depth, "DEPTH", "Profundidade");
    lfoFade = std::make_unique<Knob>(proc, P::l1Fade, "FADE IN", "Entrada gradual do LFO");
    int lx = 378;
    for (auto* k : {lfoRate.get(), lfoDepth.get(), lfoFade.get()}) { k->setBounds(lx, 636, 66, 82); root.addAndMakeVisible(k); lx += 66; }
    lfoView.setBounds(578, 644, 120, 66);
    root.addAndMakeVisible(lfoView);
    matrix.setBounds(720, 574, 352, 146);
    root.addAndMakeVisible(matrix);
    // ---------------- baixo: FX
    fxPower.getProperties().set("power", true);
    fxPower.setBounds(1094, 580, 24, 24);
    fxPower.setTooltip("Liga/desliga todos os efeitos (DRIVE, CHORUS, DELAY, REVERB)");
    fxPower.onClick = [this] {
        proc.noteUserInteraction();
        const bool any = proc.param(P::drOn)->getValue() > 0.5f || proc.param(P::chOn)->getValue() > 0.5f || proc.param(P::dlOn)->getValue() > 0.5f ||
                         proc.param(P::rvOn)->getValue() > 0.5f;
        for (int pi : {int(P::drOn), int(P::chOn), int(P::dlOn), int(P::rvOn)}) proc.setParamPlain(pi, any ? 0.0f : 1.0f);
    };
    root.addAndMakeVisible(fxPower);
    button(root, "EDIT", "Abre todos os parametros dos efeitos", {1362, 580, 50, 22}, [this] { showPage(pageFx); });
    fxDrive = knob(root, P::drAmount, "DRIVE", "Saturacao", {1092, 608, 80, 106});
    fxChorus = knob(root, P::chMix, "CHORUS", "Chorus (mix)", {1173, 608, 80, 106});
    fxDelay = knob(root, P::dlMix, "DELAY", "Delay (mix)", {1254, 608, 80, 106});
    fxReverb = knob(root, P::rvMix, "REVERB", "Reverb (mix)", {1335, 608, 80, 106});

    // ---------------- rodape
    abA.setBounds(28, 736, 34, 22);
    abB.setBounds(64, 736, 34, 22);
    abMenu.setBounds(100, 736, 22, 22);
    morphOn = std::make_unique<Toggle>(proc, P::abMorphOn, "MORPH", "MORPH A/B: o som passa aos poucos de A para B pelo knob abaixo (automatizavel)");
    morphOn->setBounds(124, 736, 42, 22);
    root.addAndMakeVisible(*morphOn);
    morphSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    morphSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    morphSlider.setTooltip("MORPH A/B: 0% = A, 100% = B (liga com MORPH)");
    morphSlider.setBounds(28, 762, 138, 18);
    morphAtt = std::make_unique<SliderAtt>(proc.apvts, "ab_morph", morphSlider);
    root.addAndMakeVisible(morphSlider);
    abA.setTooltip("Configuracao A");
    abB.setTooltip("Configuracao B (compare duas atmosferas; a troca e suave)");
    abMenu.setTooltip("Copiar A para B, B para A, igualar");
    abA.onClick = [this] { proc.switchAB(0); };
    abB.onClick = [this] { proc.switchAB(1); };
    abMenu.onClick = [this] {
        juce::PopupMenu m;
        m.addItem(1, "Copy A to B");
        m.addItem(2, "Copy B to A");
        m.addItem(3, "Reset (o outro slot fica igual ao atual)");
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(abMenu), [this](int r) {
            if (r == 1) proc.copyAB(0, 1);
            if (r == 2) proc.copyAB(1, 0);
            if (r == 3) proc.resetAB();
        });
    };
    for (auto* b : {&abA, &abB, &abMenu}) root.addAndMakeVisible(b);
    presetPrev.setBounds(292, 742, 30, 32);
    presetName.setBounds(326, 742, 200, 32);
    presetNext.setBounds(530, 742, 30, 32);
    presetSave.setBounds(566, 742, 38, 32);
    presetDup.setBounds(606, 742, 38, 32);
    presetDel.setBounds(646, 742, 32, 32);
    undoBtn.setBounds(684, 742, 36, 32);
    redoBtn.setBounds(722, 742, 36, 32);
    presetPrev.setTooltip("Preset anterior");
    presetNext.setTooltip("Proximo preset");
    presetName.setTooltip("Abre o PRESET BROWSER: busca, familias, tags, estrelas, notas e favoritos");
    presetSave.setTooltip("Salvar (preset do usuario)");
    presetDup.setTooltip("Salvar como copia (Save As / Duplicate)");
    presetDel.setTooltip("Apagar o preset do usuario atual");
    undoBtn.setTooltip("Desfazer a ultima edicao");
    redoBtn.setTooltip("Refazer");
    presetPrev.onClick = [this] { proc.noteUserInteraction(); proc.stepPreset(-1); };
    presetNext.onClick = [this] { proc.noteUserInteraction(); proc.stepPreset(1); };
    presetName.onClick = [this] { openBrowser(); };
    presetSave.onClick = [this] {
        if (proc.currentUserPresetPath().isNotEmpty()) {
            juce::String err;
            if (!proc.saveUserPreset(proc.getPresetName(), err)) juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "EPINOX ATMOS", err);
        } else savePresetAs(proc.getPresetName());
    };
    presetDup.onClick = [this] { savePresetAs(proc.getPresetName() + " copy"); };
    presetDel.onClick = [this] {
        const juce::File f(proc.currentUserPresetPath());
        if (proc.currentUserPresetPath().isEmpty()) {
            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon, "EPINOX ATMOS", "Presets de fabrica nao podem ser apagados.");
            return;
        }
        juce::AlertWindow::showOkCancelBox(juce::MessageBoxIconType::QuestionIcon, "EPINOX ATMOS", "Apagar o preset \"" + f.getFileNameWithoutExtension() + "\"?",
                                           "Apagar", "Cancelar", nullptr, juce::ModalCallbackFunction::create([this, f](int r) {
                                               if (r == 1) { proc.deleteUserPreset(f); proc.loadFactoryPreset(0); }
                                           }));
    };
    undoBtn.onClick = [this] { proc.undo(); };
    redoBtn.onClick = [this] { proc.redo(); };
    for (auto* b : {&presetPrev, &presetName, &presetNext, &presetSave, &presetDup, &presetDel, &undoBtn, &redoBtn}) root.addAndMakeVisible(b);
    vPoly.setBounds(788, 742, 56, 32);
    vMono.setBounds(848, 742, 56, 32);
    vLegato.setBounds(908, 742, 68, 32);
    vPoly.setTooltip("POLY: varias notas");
    vMono.setTooltip("MONO: uma nota por vez (redispara o envelope)");
    vLegato.setTooltip("LEGATO: transicao suave entre notas sobrepostas");
    vPoly.onClick = [this] { proc.noteUserInteraction(); proc.setParamPlain(P::vMode, 0.0f); };
    vMono.onClick = [this] { proc.noteUserInteraction(); proc.setParamPlain(P::vMode, 1.0f); };
    vLegato.onClick = [this] { proc.noteUserInteraction(); proc.setParamPlain(P::vMode, 2.0f); };
    holdBtn = std::make_unique<Toggle>(proc, P::vHold, "HOLD", "DRONE HOLD: a atmosfera continua depois de soltar as teclas. Novo acorde substitui o anterior.");
    holdBtn->setBounds(980, 742, 52, 32);
    stopBtn.setBounds(1036, 742, 48, 32);
    panicBtn.setBounds(1088, 742, 56, 32);
    stopBtn.setTooltip("STOP: solta o drone (com o release)");
    panicBtn.setTooltip("PANIC: silencia tudo na hora e limpa as caudas");
    stopBtn.onClick = [this] { proc.setParamPlain(P::vHold, 0.0f); proc.stopDrone(); };
    panicBtn.onClick = [this] { proc.panic(); };
    for (juce::Component* b : {(juce::Component*) &vPoly, (juce::Component*) &vMono, (juce::Component*) &vLegato, (juce::Component*) holdBtn.get(),
                               (juce::Component*) &stopBtn, (juce::Component*) &panicBtn})
        root.addAndMakeVisible(b);
    volume.setSliderStyle(juce::Slider::LinearHorizontal);
    volume.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    volume.setBounds(1236, 742, 120, 32);
    volume.setTooltip("Volume geral (duplo clique = -6 dB)");
    volumeAtt = std::make_unique<SliderAtt>(proc.apvts, "ms_volume", volume);
    volume.setDoubleClickReturnValue(true, -6.0);
    root.addAndMakeVisible(volume);

    // ---------------- v1.1: tamanho da janela, navegador, editor de wavetable, arrastar modulacao
    sizeBtn.setBounds(1352, 100, 60, 20);
    sizeBtn.setTooltip("Tamanho da janela (fica lembrado)");
    sizeBtn.onClick = [this] {
        juce::PopupMenu m;
        const int sizes[] = {60, 75, 85, 100, 125, 150};
        for (int sz : sizes) m.addItem(sz, juce::String(sz) + "%", true, juce::roundToInt(proc.uiScale() * 100.0f) == sz);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(sizeBtn), [this](int r) { if (r > 0) setScale(float(r) / 100.0f); });
    };
    root.addAndMakeVisible(sizeBtn);
    for (auto* b : {&env1Btn, &env2Btn, &lfo1Btn, &lfo2Btn})
        b->setTooltip(b->getTooltip() + (b->getTooltip().isEmpty() ? "" : "\n") + "Arraste ate um knob para modular (usa um slot livre da matriz)");
    browser.setBounds(110, 96, 1220, 640);
    browser.onClose = [this] { root.repaint(); };
    browser.onMenu = [this] { showPresetMenu(); };
    root.addChildComponent(browser);
    waveEditor.setBounds(376, 184, 688, 268);
    waveEditor.onClose = [this] { updateLayerPageVisibility(); };
    root.addChildComponent(waveEditor);
    std::function<void(juce::Component&)> hook = [&](juce::Component& c) {
        for (auto* ch : c.getChildren()) {
            if (auto* k = dynamic_cast<Knob*>(ch)) k->onModDrop = [this](int src, int dst) { assignModulation(src, dst); };
            else hook(*ch);
        }
    };
    hook(root);

    updateEnvLfoAttachments();
    selectLayer(0);
    showPage(pageNebula);
    matrix.refresh();

    setResizable(true, true);
    if (auto* c = getConstrainer()) {
        c->setFixedAspectRatio(double(kBaseW) / double(kBaseH));
        c->setSizeLimits(kBaseW * 50 / 100, kBaseH * 50 / 100, kBaseW * 3 / 2, kBaseH * 3 / 2);
    }
    setScale(proc.uiScale());
    startTimerHz(30);
}

void AtmosEditor::setScale(float sc) {
    sc = juce::jlimit(0.5f, 1.5f, sc);
    proc.setUiScale(sc);
    sizeBtn.setButtonText(juce::String(juce::roundToInt(sc * 100.0f)) + "%");
    setSize(juce::roundToInt(float(kBaseW) * sc), juce::roundToInt(float(kBaseH) * sc));
}

void AtmosEditor::openBrowser() {
    waveEditor.setVisible(false);
    browser.open();
}

void AtmosEditor::openWaveEditor() {
    browser.setVisible(false);
    showPage(pageLayer);
    waveEditor.open(layerSel);
}

void AtmosEditor::assignModulation(int src, int dest) {
    if (dest < 0) return;
    proc.noteUserInteraction();
    // ja existe esse par? so liga
    for (int k = 0; k < kMatrixSlots; ++k) {
        const int b = P::mx1On + k * 4;
        if (proc.param(b)->getValue() > 0.5f && juce::roundToInt(proc.apvts.getRawParameterValue(paramId(b + 1).s)->load()) == src &&
            juce::roundToInt(proc.apvts.getRawParameterValue(paramId(b + 2).s)->load()) == dest)
            return;
    }
    for (int k = 0; k < kMatrixSlots; ++k) {
        const int b = P::mx1On + k * 4;
        if (proc.param(b)->getValue() > 0.5f) continue;
        proc.setParamPlain(b + 1, float(src));
        proc.setParamPlain(b + 2, float(dest));
        proc.setParamPlain(b + 3, 0.3f);
        proc.setParamPlain(b, 1.0f);
        matrix.refresh();
        return;
    }
    juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon, "EPINOX ATMOS", "Os 8 slots da matriz estao em uso. Desligue um slot para ligar esta modulacao.");
}

AtmosEditor::~AtmosEditor() {
    stopTimer();
    while (!owned.empty()) owned.pop_back();   // ordem inversa: as ligacoes (attachments) somem antes dos controles
    setLookAndFeel(nullptr);
}

void AtmosEditor::buildLayerPage() {
    auto& pg = pages[size_t(pageLayer)];
    const int b = layerBase(layerSel);
    auto lknob = [&](int p, const char* name, const char* tip, juce::Rectangle<int> r) {
        auto* k = knob(pg, b + p, name, tip, r);
        layerKnobs.push_back(k);
        return k;
    };
    auto ltog = [&](int p, const char* txt, const char* tip, juce::Rectangle<int> r) {
        auto* t = toggle(pg, b + p, txt, tip, r);
        layerToggles.push_back(t);
        return t;
    };
    auto lchoice = [&](int p, const char* tip, juce::Rectangle<int> r) {
        auto* c = choice(pg, b + p, tip, r);
        layerChoices.push_back(c);
        return c;
    };
    enum { eSynth = 0, eNoise, eWave, eGran, eSmp };
    auto only = [&](int eng, juce::Component* c) { engineOnly[size_t(eng)].push_back(c); return c; };
    // coluna da esquerda (linha 1)
    only(eSynth, lchoice(L::wave, "Forma de onda", {8, 4, 128, 22}));
    only(eSynth, ltog(L::randPhase, "RAND PHASE", "Fase aleatoria a cada nota", {8, 30, 128, 20}));
    only(eNoise, lchoice(L::nType, "Tipo de ruido (basicos e processados)", {8, 4, 128, 22}));
    only(eWave, lchoice(L::wtTable, "Banco de tabelas (ou a sua: User Wavetable)", {8, 4, 128, 22}));
    only(eWave, button(pg, "IMPORT", "Importa um WAV como tabela de ondas (quadros de 2048 amostras, ate 64)", {8, 30, 62, 20}, [this] { chooseFile(true); }));
    only(eWave, button(pg, "EDIT", "WAVETABLE EDITOR: desenhe os quadros da tabela", {74, 30, 62, 20}, [this] { openWaveEditor(); }));
    only(eGran, lchoice(L::smpSrc, "Fonte dos graos: 8 sons proprios ou a sua amostra", {8, 4, 128, 22}));
    only(eGran, button(pg, "LOAD", "Carrega um WAV/AIFF (ou arraste o arquivo para o plugin)", {8, 30, 62, 20}, [this] { chooseFile(false); }));
    only(eGran, ltog(L::grFreeze, "FREEZE", "Congela a posicao (os graos repetem o mesmo trecho)", {74, 30, 62, 20}));
    only(eGran, lchoice(L::grEnv, "Envelope de cada grao", {8, 54, 128, 20}));
    only(eSmp, lchoice(L::smpSrc, "Fonte: 8 sons proprios ou a sua amostra", {8, 4, 128, 22}));
    only(eSmp, button(pg, "LOAD", "Carrega um WAV/AIFF (ou arraste o arquivo para o plugin)", {8, 30, 62, 20}, [this] { chooseFile(false); }));
    only(eSmp, ltog(L::smpTrack, "TRACK", "PITCH TRACKING: a altura segue a nota (ROOT = nota original)", {74, 30, 62, 20}));
    only(eSmp, ltog(L::smpLoop, "LOOP", "Repete entre START e END (com crossfade)", {8, 54, 62, 20}));
    only(eSmp, ltog(L::smpRev, "REVERSE", "Toca ao contrario", {74, 54, 62, 20}));
    ltog(L::solo, "SOLO", "Ouve so esta camada", {8, 78, 62, 20});
    ltog(L::mute, "MUTE", "Cala esta camada", {74, 78, 62, 20});
    // knobs da linha 1
    struct K { int p; const char* n; const char* t; };
    auto row = [&](int eng, std::initializer_list<K> ks) {
        const int count = int(ks.size());
        const int kw = count > 9 ? 54 : 60;
        int i = 0;
        for (const auto& k : ks) only(eng, lknob(k.p, k.n, k.t, {142 + i++ * kw, 0, kw - 2, 96}));
        (void) count;
    };
    row(eSynth, {{L::oct, "OCTAVE", "Oitava"}, {L::semi, "SEMI", "Semitom"}, {L::fine, "FINE", "Afinacao fina (cents)"},
                 {L::harmonic, "HARMONIC", "Harmonic Amount: brilho (Saw/Square), largura do pulso, abertura do Super Saw, quadro da tabela (Harmonic/Spectral), ressonancia (Noise Wave)"},
                 {L::unison, "UNISON", "Vozes de unison (a qualidade limita)"}, {L::detune, "DETUNE", "Desafinacao entre as vozes"},
                 {L::width, "WIDTH", "Abertura estereo do unison"}, {L::drift, "DRIFT", "Analog Drift"}, {L::phase, "PHASE", "Fase inicial"}});
    row(eNoise, {{L::nColor, "COLOR", "Escuro (-) ou claro (+)"}, {L::nDensity, "DENSITY", "Rajadas, estalos e camadas internas"},
                 {L::nMove, "MOVE", "Velocidade da modulacao interna"}, {L::nReso, "RESO", "Ressonancia interna"}, {L::nRandom, "RANDOM", "Aleatoriedade"},
                 {L::nTexture, "TEXTURE", "Caracteristica secundaria do tipo"}, {L::width, "SPREAD", "Descorrelacao estereo"}});
    row(eWave, {{L::oct, "OCTAVE", "Oitava"}, {L::semi, "SEMI", "Semitom"}, {L::fine, "FINE", "Afinacao fina"}, {L::wtPos, "POSITION", "Posicao na tabela (morph entre quadros)"},
                {L::wtDrift, "WT DRIFT", "Deriva lenta da posicao"}, {L::wtStereo, "STEREO", "Stereo Morphing: posicoes diferentes em L e R"},
                {L::harmonic, "HARMONIC", "Harmonic Control: limita os harmonicos"}, {L::unison, "UNISON", "Vozes de unison"}, {L::detune, "DETUNE", "Desafinacao"},
                {L::width, "WIDTH", "Abertura estereo"}});
    row(eGran, {{L::grSize, "SIZE", "Tamanho do grao (5 a 2000 ms)"}, {L::grDensity, "DENSITY", "Graos por segundo"}, {L::grPos, "POSITION", "Posicao inicial na fonte"},
                {L::grScan, "SCAN", "Velocidade da cabeca de leitura (1 = tempo real, 0 = parada, negativo = para tras)"}, {L::grPitch, "PITCH", "Transposicao dos graos"},
                {L::grSpread, "SPREAD", "Estereo aleatorio"}, {L::grPosRand, "POS RAND", "Posicao aleatoria"}, {L::grPitchRand, "PITCH RND", "Altura aleatoria (ate 1 oitava)"},
                {L::grReverse, "REVERSE", "Probabilidade de grao reverso"}, {L::smpRoot, "ROOT", "Nota original da fonte (as proprias estao em C4 = 60)"}});
    row(eSmp, {{L::oct, "OCTAVE", "Oitava"}, {L::semi, "SEMI", "Semitom"}, {L::fine, "FINE", "Afinacao fina"}, {L::smpRoot, "ROOT", "Nota original da amostra"},
               {L::smpStart, "START", "Inicio"}, {L::smpEnd, "END", "Fim"}, {L::smpXfade, "XFADE", "Crossfade do loop"}});
    layerFileLabel = label(pg, "", {142, 96, 400, 12}, 10.0f);
    // GRAVAR A ATMOSFERA: a saida do plugin vira a fonte desta camada (GRANULAR/SAMPLE)
    recBtn = button(pg, "REC", "Grava a atmosfera (comeca quando o som comeca) e usa como amostra desta camada", {548, 96, 64, 14}, [this] {
        if (proc.resampleState() == 1 || proc.resampleState() == 2) { proc.cancelResample(); return; }
        proc.startResample(layerSel, recSeconds);
    });
    recLenBtn = button(pg, "8 s", "Duracao da gravacao", {616, 96, 64, 14}, [this] {
        juce::PopupMenu m;
        for (int sec : {2, 4, 8, 16, 30}) m.addItem(sec, juce::String(sec) + " s", true, juce::roundToInt(recSeconds) == sec);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(recLenBtn), [this](int r) {
            if (r > 0) { recSeconds = double(r); recLenBtn->setButtonText(juce::String(r) + " s"); }
        });
    });
    for (auto* b : {recBtn, recLenBtn}) { b->getProperties().set("small", true); only(eGran, b); only(eSmp, b); }
    layerFileLabel->setColour(juce::Label::textColourId, kDim);
    // linha 2: filtro e camada
    lchoice(L::fType, "Filtro da camada", {8, 108, 128, 22});
    layerFilterGraph = std::make_unique<FilterGraph>(proc, b + L::fType, b + L::cutoff, b + L::reso);
    layerFilterGraph->setBounds(8, 134, 128, 48);
    pg.addAndMakeVisible(*layerFilterGraph);
    const K fk[9] = {{L::cutoff, "CUTOFF", "Corte (20 Hz a 20 kHz)"}, {L::reso, "RESO", "Ressonancia"}, {L::fDrive, "DRIVE", "Saturacao antes do filtro"},
                     {L::keyTrack, "KEY", "Key tracking do corte"}, {L::fEnv, "ENV 2", "Quanto o ENV 2 abre/fecha o filtro"}, {L::fVel, "VEL", "Quanto a velocidade abre o filtro"},
                     {L::pan, "PAN", "Posicao estereo da camada"}, {L::send, "FX SEND", "Quanto vai para o DELAY e o REVERB"},
                     {L::envScale, "ENV TIME", "Envelope independente: multiplica os tempos do ENV 1 nesta camada"}};
    for (int i = 0; i < 9; ++i) lknob(fk[i].p, fk[i].n, fk[i].t, {142 + i * 60, 110, 58, 96});
    auto range = [&](int p, const char* txt, juce::Rectangle<int> r) {
        auto* s = own(new juce::Slider(juce::Slider::LinearBar, juce::Slider::TextBoxLeft));
        s->setTextValueSuffix(juce::String(" ") + txt);
        s->setTooltip(juce::String(txt) + ": a camada so toca dentro do KEY RANGE e do VELOCITY RANGE");
        s->setBounds(r);
        s->getProperties().set("layerParam", p);
        s->getProperties().set("small", true);
        pg.addAndMakeVisible(s);
        return s;
    };
    range(L::keyLo, "key lo", {8, 186, 62, 18});
    range(L::keyHi, "key hi", {74, 186, 62, 18});
    range(L::velLo, "vel lo", {8, 208, 62, 18});
    range(L::velHi, "vel hi", {74, 208, 62, 18});
}

void AtmosEditor::buildPages() {
    // ---------------- MOD: LFO 1, LFO 2 e LFO da camada
    {
        auto& pg = pages[size_t(pageMod)];
        for (int k = 0; k < 2; ++k) {
            const int b = k == 0 ? P::l1Shape : P::l2Shape;
            const int y = 2 + k * 78;
            label(pg, k == 0 ? "LFO 1" : "LFO 2", {8, y, 60, 18}, 12.0f);
            choice(pg, b, "Forma de onda", {8, y + 20, 112, 22});
            toggle(pg, b + 1, "SYNC", "Sincroniza com o BPM", {124, y + 20, 48, 22});
            choice(pg, b + 3, "Divisao (com SYNC)", {8, y + 46, 70, 22});
            toggle(pg, b + 9, "RETRIG", "Recomeca quando uma nota comeca (sem outra segurada)", {82, y + 46, 56, 22});
            toggle(pg, b + 10, "BIP", "Bipolar (-1..+1) ou unipolar (0..1)", {142, y + 46, 30, 22});
            toggle(pg, k == 0 ? P::l1Voice : P::l2Voice, "PER VOICE", "Uma fase por nota (cada voz com seu LFO)", {72, y, 100, 18});
            const char* names[6] = {"RATE", "DEPTH", "PHASE", "FADE IN", "DELAY", "SMOOTH"};
            const int offs[6] = {2, 4, 5, 6, 7, 8};
            for (int j = 0; j < 6; ++j) {
                auto* kk = knob(pg, b + offs[j], names[j], juce::String("LFO ") + juce::String(k + 1) + ": " + names[j], {180 + j * 84, y, 80, 76});
                if (j == 0) lfoRateKnob[k] = kk;
            }
        }
        label(pg, "LFO DA CAMADA", {8, 158, 160, 18}, 12.0f);
        auto* c1 = choice(pg, layerBase(0) + L::lfShape, "Forma do LFO da camada", {8, 178, 112, 22});
        auto* c2 = choice(pg, layerBase(0) + L::lfDest, "Destino do LFO da camada", {8, 204, 164, 22});
        layerChoices.push_back(c1);
        layerChoices.push_back(c2);
        layerKnobs.push_back(knob(pg, layerBase(0) + L::lfRate, "RATE", "Velocidade do LFO da camada (comeca a cada nota)", {180, 158, 80, 76}));
        layerKnobs.push_back(knob(pg, layerBase(0) + L::lfDepth, "DEPTH", "Profundidade do LFO da camada", {264, 158, 80, 76}));
    }
    // ---------------- MOTION: INFINITE MOTION + filtro global
    {
        auto& pg = pages[size_t(pageMotion)];
        label(pg, "INFINITE MOTION", {8, 2, 200, 18}, 12.0f);
        knob(pg, P::moAmount, "AMOUNT", "Quanto o som se move sozinho (afinacao, filtro, pan, harmonicos, nivel)", {8, 24, 70, 96});
        knob(pg, P::moSpeed, "SPEED", "Velocidade do movimento", {80, 24, 70, 96});
        knob(pg, P::moComplex, "COMPLEX", "Complexidade (camadas de movimento)", {152, 24, 70, 96});
        toggle(pg, P::moSync, "SYNC", "Movimento preso ao BPM (compassos)", {228, 28, 52, 22});
        choice(pg, P::moBars, "Velocidade em compassos (com SYNC)", {228, 54, 100, 22});
        {
            auto* seedBar = own(new juce::Slider(juce::Slider::LinearBar, juce::Slider::TextBoxLeft));
            seedBar->setTooltip("RANDOM SEED: o mesmo numero repete o mesmo movimento (salvo no preset)");
            struct AttHolder final : juce::Component { std::unique_ptr<SliderAtt> a; };
            auto* h = own(new AttHolder());
            h->a = std::make_unique<SliderAtt>(proc.apvts, "mo_seed", *seedBar);
            seedBar->setTextValueSuffix("  seed");
            seedBar->setBounds(228, 82, 100, 22);
            pg.addAndMakeVisible(seedBar);
        }
        motionTrace.setBounds(8, 126, 320, 100);
        motionTrace.setTooltip("Movimento de cada camada ligada");
        pg.addAndMakeVisible(motionTrace);
        label(pg, "GLOBAL FILTER", {360, 2, 200, 18}, 12.0f);
        choice(pg, P::gfType, "Filtro global (depois da soma das camadas)", {360, 26, 150, 22});
        knob(pg, P::gfCutoff, "CUTOFF", "Corte do filtro global", {520, 20, 76, 100});
        knob(pg, P::gfReso, "RESO", "Ressonancia do filtro global", {600, 20, 76, 100});
        globalGraph = std::make_unique<FilterGraph>(proc, P::gfType, P::gfCutoff, P::gfReso);
        globalGraph->setBounds(360, 126, 316, 100);
        globalGraph->setTooltip("Resposta real do filtro (impulso medido)");
        pg.addAndMakeVisible(*globalGraph);
    }
    // ---------------- ADV: PARTICLE e SPECTRAL avancados
    {
        auto& pg = pages[size_t(pageAdv)];
        label(pg, "PARTICLE", {8, 2, 120, 18}, 12.0f);
        toggle(pg, P::ptFreeze, "FREEZE", "Congela a nuvem (para de gravar o som)", {8, 26, 80, 22});
        const int pk[6] = {P::ptDensity, P::ptPitch, P::ptPitchRand, P::ptPosRand, P::ptReverse, P::ptFeedback};
        const char* pn[6] = {"DENSITY", "PITCH", "PITCH RND", "POS RAND", "REVERSE", "FEEDBACK"};
        const char* pt[6] = {"Quantidade de graos", "Transposicao das particulas", "Altura aleatoria", "Distancia aleatoria no tempo", "Probabilidade de reverso",
                             "Realimentacao controlada (cria nuvens; limitada a 70%)"};
        for (int i = 0; i < 6; ++i) knob(pg, pk[i], pn[i], pt[i], {100 + i * 72, 2, 70, 108});
        label(pg, "SPECTRAL", {8, 120, 120, 18}, 12.0f);
        toggle(pg, P::spFreeze, "FREEZE", "Congela o espectro", {8, 144, 80, 22});
        toggle(pg, P::spAlign, "ALIGN", "SPECTRAL ALIGN: o som direto espera a FFT e fica colado no espectral (o plugin declara a latencia: 21 a 85 ms)", {8, 170, 80, 22});
        const int sk[7] = {P::spEmph, P::spBlur, P::spSmear, P::spShift, P::spDensity, P::spFormant, P::spIsolate};
        const char* sn[7] = {"EMPHASIS", "BLUR", "SMEAR", "SHIFT", "DENSITY", "FORMANT", "ISOLATE"};
        const char* st[7] = {"Harmonic Emphasis: realca os picos", "Spectral Blur: borrao no tempo", "Frequency Smear: espalha em frequencia",
                             "Spectral Shift: desloca o espectro (semitons)", "Spectral Density: < 50% tira bins fracos, > 50% adiciona ruido",
                             "Formant Morph: desloca o envelope espectral", "Harmonic Isolation: + so harmonicos, - so ruido"};
        for (int i = 0; i < 7; ++i) knob(pg, sk[i], sn[i], st[i], {100 + i * 72, 120, 70, 108});
    }
    // ---------------- FX
    {
        auto& pg = pages[size_t(pageFx)];
        struct Cell { int on, type; const char* name; std::vector<std::pair<int, const char*>> knobs; };
        const Cell cells[4] = {
            {P::drOn, P::drType, "DRIVE", {{P::drAmount, "DRIVE"}, {P::drTone, "TONE"}, {P::drMix, "MIX"}}},
            {P::chOn, -1, "CHORUS", {{P::chRate, "RATE"}, {P::chDepth, "DEPTH"}, {P::chFb, "FEEDBACK"}, {P::chStereo, "STEREO"}, {P::chMix, "MIX"}}},
            {P::dlOn, P::dlType, "DELAY", {{P::dlTime, "TIME"}, {P::dlFb, "FEEDBACK"}, {P::dlLowCut, "LO CUT"}, {P::dlHighCut, "HI CUT"}, {P::dlMod, "MOD"}, {P::dlMix, "MIX"}}},
            {P::rvOn, P::rvType, "REVERB", {{P::rvSize, "SIZE"}, {P::rvDecay, "DECAY"}, {P::rvPreDelay, "PRE"}, {P::rvDamp, "DAMP"}, {P::rvDiff, "DIFF"},
                                            {P::rvLowCut, "LO CUT"}, {P::rvHighCut, "HI CUT"}, {P::rvMix, "MIX"}}},
        };
        for (int i = 0; i < 4; ++i) {
            const int cx = (i % 2) * 344, cy = (i / 2) * 118;
            toggle(pg, cells[i].on, cells[i].name, juce::String("Liga/desliga o ") + cells[i].name, {cx + 6, cy + 2, 84, 22});
            if (cells[i].type >= 0) choice(pg, cells[i].type, "Tipo", {cx + 96, cy + 2, 128, 22});
            if (cells[i].on == P::dlOn) toggle(pg, P::dlSync, "SYNC", "Tempo sincronizado com o BPM", {cx + 230, cy + 2, 50, 22});
            if (cells[i].on == P::dlOn) choice(pg, P::dlDiv, "Divisao (com SYNC)", {cx + 284, cy + 2, 56, 22});
            const auto& ks = cells[i].knobs;
            const int kw = std::min(68, 340 / int(ks.size()));
            for (size_t j = 0; j < ks.size(); ++j) {
                auto* k = knob(pg, ks[j].first, ks[j].second, juce::String(cells[i].name) + ": " + ks[j].second, {cx + 4 + int(j) * kw, cy + 28, kw, 88});
                if (ks[j].first == P::dlTime) delayTimeKnob = k;
            }
        }
    }
    // ---------------- TENSION
    {
        auto& pg = pages[size_t(pageTension)];
        label(pg, "TENSION ENGINE", {8, 2, 200, 18}, 12.0f);
        toggle(pg, P::tnOn, "ON", "Liga a TENSION (cresce ao longo do RISE e se resolve)", {8, 24, 50, 22});
        choice(pg, P::tnMode, "Modo da tensao", {62, 24, 190, 22});
        label(pg, "RISE", {8, 52, 60, 18}, 10.5f);
        choice(pg, P::tnRise, "Duracao do crescimento (sincroniza com a DAW tocando; parada, cresce enquanto a nota soa)", {62, 50, 100, 22});
        const int tk[6] = {P::tnAmount, P::tnIntensity, P::tnDissonance, P::tnDrift, P::tnResolution, P::tnMovement};
        const char* tn[6] = {"TENSION", "INTENSITY", "DISSONANCE", "DRIFT", "RESOLUTION", "MOVEMENT"};
        const char* tt[6] = {"Quantidade de tensao", "Brilho, harmonicos e ruido de subida", "Intervalo dissonante controlado", "Microdesafinacao e deriva harmonica",
                             "Quanto do fim do ciclo e usado para resolver", "Modulacao de amplitude que acelera com a tensao"};
        for (int i = 0; i < 6; ++i) knob(pg, tk[i], tn[i], tt[i], {262 + i * 70, 2, 68, 108});
        auto* bar = own(new LiveBar([this] { return proc.vis().tension.load(); }, "TENSAO AGORA"));
        bar->setBounds(8, 130, 672, 30);
        pg.addAndMakeVisible(bar);
    }
    // ---------------- TONAL
    {
        auto& pg = pages[size_t(pageTonal)];
        label(pg, "TONALITY ENGINE", {8, 2, 200, 18}, 12.0f);
        toggle(pg, P::toOn, "ON", "Liga a TONALITY (desligada, as notas nao mudam)", {8, 24, 50, 22});
        label(pg, "ROOT", {8, 52, 60, 18}, 10.5f);
        choice(pg, P::toRoot, "Tonica", {62, 50, 70, 22});
        label(pg, "SCALE", {8, 78, 60, 18}, 10.5f);
        choice(pg, P::toScale, "Escala (notas fora vao para a mais proxima)", {62, 76, 150, 22});
        label(pg, "INTERVALS", {8, 104, 80, 18}, 10.5f);
        choice(pg, P::toIntervals, "Harmonic Intervals: camadas extras dentro da escala", {90, 102, 122, 22});
        toggle(pg, P::toAtonal, "ATONAL", "Altura fixa na tonica (texturas e drones sem nota definida)", {8, 132, 80, 22});
        knob(pg, P::toOctaves, "OCTAVES", "Camadas de oitava (+12, -12)", {262, 2, 76, 108});
        knob(pg, P::toDetune, "DETUNE", "Desafinacao das camadas de intervalo", {340, 2, 76, 108});
        knob(pg, P::toKeyTrack, "KEY TRACK", "Quanto a altura segue o teclado (0 = todas as notas na tonica)", {418, 2, 76, 108});
    }
    // ---------------- MIX
    {
        auto& pg = pages[size_t(pageMix)];
        label(pg, "MIX FIT", {8, 2, 120, 18}, 12.0f);
        toggle(pg, P::mfOn, "ON", "Liga o MIX FIT (posiciona a atmosfera na mixagem)", {8, 24, 50, 22});
        const int mk[5] = {P::mfBackground, P::mfLowClean, P::mfPresence, P::mfDistance, P::mfAir};
        const char* mn[5] = {"BACKGROUND", "LOW CLEAN", "PRESENCE", "DISTANCE", "AIR"};
        const char* mt[5] = {"Recua a atmosfera atras dos elementos principais", "Tira graves desnecessarios (24 dB/oit.)", "Medios e medios-agudos (2,5 kHz)",
                             "Distancia: filtra e abaixa", "Frequencias superiores (10 kHz)"};
        for (int i = 0; i < 5; ++i) knob(pg, mk[i], mn[i], mt[i], {100 + i * 76, 2, 74, 104});
        label(pg, "DUCKING", {8, 118, 120, 18}, 12.0f);
        choice(pg, P::mfDuckMode, "Gatilho: BPM (cada divisao), MIDI (notas no canal 16) ou Sidechain (entrada auxiliar)", {8, 140, 150, 22});
        choice(pg, P::mfDuckRate, "Divisao (modo BPM)", {8, 166, 74, 22});
        choice(pg, P::mfDuckBand, "Full: tudo; Lows: so abaixo de 200 Hz; Low-Mids: abaixo de 800 Hz", {86, 166, 72, 22});
        knob(pg, P::mfDuck, "DUCKING", "Quanto a atmosfera abaixa", {176, 120, 74, 104});
        knob(pg, P::mfAttack, "ATTACK", "Rapidez da descida", {252, 120, 74, 104});
        knob(pg, P::mfRelease, "RELEASE", "Tempo de volta", {328, 120, 74, 104});
        auto* bar = own(new LiveBar([this] { return proc.vis().duck.load(); }, "REDUCAO AGORA"));
        bar->setBounds(420, 150, 260, 30);
        pg.addAndMakeVisible(bar);
    }
    // ---------------- GEN
    {
        auto& pg = pages[size_t(pageGen)];
        label(pg, "ATMOS GENERATOR", {8, 2, 220, 18}, 12.0f);
        genCategory.addItemList(juce::StringArray::fromTokens(kGenCategories, "|", ""), 1);
        genCategory.setSelectedId(proc.gen.category + 1, juce::dontSendNotification);
        genCategory.onChange = [this] { proc.gen.category = genCategory.getSelectedId() - 1; };
        genCategory.setTooltip("Categoria da atmosfera");
        genCategory.setBounds(8, 24, 170, 24);
        pg.addAndMakeVisible(genCategory);
        auto bar = [&](juce::Slider& s, double mn, double mx, double v, const char* suffix, const char* tip, juce::Rectangle<int> r, std::function<void(double)> fn) {
            s.setSliderStyle(juce::Slider::LinearBar);
            s.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 0, 0);
            s.setRange(mn, mx, mx > 100 ? 1.0 : 0.01);
            s.setValue(v, juce::dontSendNotification);
            s.setTextValueSuffix(suffix);
            s.setTooltip(tip);
            s.onValueChange = [&s, fn] { fn(s.getValue()); };
            s.setBounds(r);
            pg.addAndMakeVisible(s);
        };
        bar(genSeed, 1, 99999, proc.gen.seed, "  seed", "Semente: a mesma semente gera a mesma atmosfera", {8, 54, 120, 22}, [this](double v) { proc.gen.seed = int(v); });
        button(pg, "?", "Semente aleatoria", {132, 54, 46, 22}, [this] { genSeed.setValue(juce::Random::getSystemRandom().nextInt({1, 99999})); });
        bar(genVariation, 0, 1, proc.gen.variation, "  variation", "0 = muda pouco a partir do som atual, 1 = atmosfera totalmente nova", {8, 82, 170, 22},
            [this](double v) { proc.gen.variation = float(v); });
        bar(genComplexity, 0, 1, proc.gen.complexity, "  complexity", "Camadas, modulacoes e motores avancados", {8, 110, 170, 22}, [this](double v) { proc.gen.complexity = float(v); });
        bar(genIntensity, 0, 1, proc.gen.intensity, "  intensity", "Brilho, densidade, drive e tensao", {8, 138, 170, 22}, [this](double v) { proc.gen.intensity = float(v); });
        struct T { const char* txt; bool* flag; const char* tip; };
        const T ts[9] = {{"TONALITY", &proc.gen.tonality, "Respeita o tom e a escala da TONALITY"},
                         {"KEEP LAYERS", &proc.gen.preserveLayers, "Preserve Layers: nao muda as camadas"},
                         {"KEEP FX", &proc.gen.preserveEffects, "Preserve Effects: nao muda os efeitos"},
                         {"KEEP PITCH", &proc.gen.preservePitch, "Preserve Pitch: nao muda afinacao nem tonalidade"},
                         {"LOCK MACROS", &proc.gen.lockMacros, "Trava os 6 macros"},
                         {"LOCK EVOLUTION", &proc.gen.lockEvolution, "Trava o EVOLUTION"},
                         {"LOCK FILTERS", &proc.gen.lockFilters, "Trava os filtros"},
                         {"LOCK ENVELOPES", &proc.gen.lockEnvelopes, "Trava os envelopes"},
                         {"LOCK MOTION", &proc.gen.lockMotion, "Trava LFOs e INFINITE MOTION"}};
        for (int i = 0; i < 9; ++i) {
            auto* b = own(new juce::TextButton(ts[i].txt));
            b->setClickingTogglesState(true);
            b->setToggleState(*ts[i].flag, juce::dontSendNotification);
            bool* f = ts[i].flag;
            b->onClick = [b, f] { *f = b->getToggleState(); };
            b->setTooltip(ts[i].tip);
            b->setBounds(196 + (i % 3) * 124, 24 + (i / 3) * 28, 120, 24);
            pg.addAndMakeVisible(b);
            genToggles.push_back({b, f});
        }
        genButton = button(pg, "GENERATE", "Gera uma atmosfera nova (o nivel e ajustado sozinho para -20 dBFS; UNDO volta)", {196, 116, 248, 44}, [this] {
            proc.gen.category = genCategory.getSelectedId() - 1;
            proc.startGenerate();
        });
        button(pg, "NEXT SEED", "Gera de novo com a proxima semente", {448, 116, 120, 44}, [this] {
            genSeed.setValue(genSeed.getValue() + 1);
            proc.startGenerate();
        });
        button(pg, "UNDO", "Volta ao som antes de gerar", {572, 116, 108, 44}, [this] { proc.undo(); });
        // RANDOM por secao: so o que estiver marcado muda; o resto fica travado
        label(pg, "RANDOM", {8, 176, 70, 18}, 11.0f);
        const auto secNames = juce::StringArray::fromTokens(kRandomSectionNames, "|", "");
        static const char* secTips[7] = {"Osciladores, motores e filtros das camadas ligadas", "LFO 1/2, matriz e LFO das camadas", "Envelopes",
                                         "DRIVE, CHORUS, DELAY, REVERB e filtro global", "EVOLUTION e INFINITE MOTION", "Os 6 macros",
                                         "PARTICLE, SPECTRAL e TENSION"};
        for (int i = 0; i < 7; ++i) {
            auto* b = own(new juce::TextButton(secNames[i]));
            b->setClickingTogglesState(true);
            b->setToggleState(rndSections[size_t(i)], juce::dontSendNotification);
            b->onClick = [this, b, i] { rndSections[size_t(i)] = b->getToggleState(); };
            b->setTooltip(juce::String(secTips[i]) + " (desmarcado = travado)");
            b->setBounds(80 + i * 70, 174, 66, 22);
            pg.addAndMakeVisible(b);
        }
        rndAmount.setSliderStyle(juce::Slider::LinearBar);
        rndAmount.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 0, 0);
        rndAmount.setRange(0.05, 1.0, 0.01);
        rndAmount.setValue(0.5, juce::dontSendNotification);
        rndAmount.setTextValueSuffix("  amount");
        rndAmount.setTooltip("Quanto muda: pouco (variacao) ate tudo novo");
        rndAmount.setBounds(80, 202, 200, 24);
        pg.addAndMakeVisible(rndAmount);
        button(pg, "RANDOMIZE", "Sorteia as secoes marcadas (o nivel e ajustado sozinho; UNDO volta)", {290, 202, 160, 24}, [this] {
            unsigned mask = 0;
            for (int i = 0; i < 7; ++i) if (rndSections[size_t(i)]) mask |= 1u << unsigned(i);
            proc.startRandomize(mask, float(rndAmount.getValue()), juce::Random::getSystemRandom().nextInt({1, 1 << 30}));
        });
    }
    // ---------------- VOICE
    {
        auto& pg = pages[size_t(pageVoice)];
        knob(pg, P::vGlide, "GLIDE", "Portamento (MONO/LEGATO)", {8, 2, 72, 100});
        knob(pg, P::vBend, "BEND", "Alcance do pitch bend", {82, 2, 72, 100});
        knob(pg, P::vLimit, "VOICES", "Limite de vozes (a qualidade tambem limita: ECO 8, HIGH 12, ULTRA 16)", {156, 2, 72, 100});
        knob(pg, P::msTune, "TUNE", "Afinacao geral", {230, 2, 72, 100});
        knob(pg, P::stWidth, "WIDTH", "Largura estereo geral (0 = mono)", {304, 2, 72, 100});
        knob(pg, P::stLowFreq, "LOW MONO", "Abaixo desta frequencia o som fica mono", {378, 2, 72, 100});
        label(pg, "QUALITY", {470, 2, 200, 16}, 10.5f);
        choice(pg, P::vQuality, "ECO: 8 vozes, unison 3, 16 graos, FFT 1024 / HIGH: 12, 5, 32, 2048 / ULTRA: 16, 7, 64, 4096", {470, 20, 210, 22});
        toggle(pg, P::stLowMono, "LOW MONO", "Graves em mono (compatibilidade com sistemas mono e pistas)", {470, 46, 104, 22});
        toggle(pg, P::msProtect, "PROTECT", "Protecao de saida (nada passa de -0.2 dBFS)", {578, 46, 102, 22});
        auto* vq = own(new juce::ComboBox());
        vq->addItem("Visual: OFF", 1);
        vq->addItem("Visual: LOW", 2);
        vq->addItem("Visual: HIGH", 3);
        vq->setSelectedId(proc.visualQuality() + 1, juce::dontSendNotification);
        vq->onChange = [this, vq] { proc.setVisualQuality(vq->getSelectedId() - 1); };
        vq->setTooltip("Qualidade da animacao (OFF/LOW economizam CPU da interface)");
        vq->setBounds(470, 72, 210, 22);
        pg.addAndMakeVisible(vq);
        button(pg, "CLEAR MIDI LEARN", "Apaga todos os CCs ligados (clique direito num knob = MIDI Learn)", {470, 98, 210, 22}, [this] { proc.clearAllMidiLearn(); });
        toggle(pg, P::mpeOn, "MPE", "MPE: canal 1 = mestre; canais 2-16 = uma nota por canal com bend, pressao (Note Pressure) e slide (CC74) proprios", {8, 104, 72, 20});
        {
            auto* bar = own(new juce::Slider(juce::Slider::LinearBar, juce::Slider::TextBoxLeft));
            bar->setTooltip("MPE BEND RANGE: alcance do pitch bend de cada nota (Seaboard/Linnstrument: 48 st)");
            bar->setTextValueSuffix("  mpe bend");
            bar->setBounds(84, 104, 144, 20);
            struct AttHolder final : juce::Component { std::unique_ptr<SliderAtt> a; };
            auto* h = own(new AttHolder());
            h->a = std::make_unique<SliderAtt>(proc.apvts, "mpe_range", *bar);
            pg.addAndMakeVisible(bar);
        }
    }
}

void AtmosEditor::selectLayer(int layer) {
    layerSel = juce::jlimit(0, 3, layer);
    layers.selected = layerSel;
    const int b = layerBase(layerSel);
    for (auto* k : layerKnobs) k->attachTo(b + (k->paramIndex() - P::numGlobal) % L::count);
    for (auto* t : layerToggles) t->attachTo(b + (t->paramIndex() - P::numGlobal) % L::count);
    for (auto* c : layerChoices) c->attachTo(b + (c->paramIndex() - P::numGlobal) % L::count);
    if (layerFilterGraph) layerFilterGraph->setParams(b + L::fType, b + L::cutoff, b + L::reso);
    struct RangeAtt final : juce::Component { std::unique_ptr<SliderAtt> a; };
    for (auto* c : pages[size_t(pageLayer)].getChildren())
        if (auto* s = dynamic_cast<juce::Slider*>(c))
            if (s->getProperties().contains("layerParam")) {
                const int p = int(s->getProperties()["layerParam"]);
                const juce::String key = "att" + juce::String(p);
                for (auto it = owned.begin(); it != owned.end(); ++it)
                    if ((*it)->getProperties()["rangeKey"].toString() == key) { owned.erase(it); break; }
                auto* holder = new RangeAtt();
                holder->a = std::make_unique<SliderAtt>(proc.apvts, paramId(b + p).s, *s);
                holder->getProperties().set("rangeKey", key);
                owned.emplace_back(holder);
            }
    updateLayerPageVisibility();
    layers.repaint();
}

void AtmosEditor::updateLayerPageVisibility() {
    const int eng = juce::jlimit(0, 4, juce::roundToInt(proc.apvts.getRawParameterValue(paramId(layerBase(layerSel) + L::engine).s)->load()));
    for (int e = 0; e < 5; ++e)
        for (auto* c : engineOnly[size_t(e)]) c->setVisible(e == eng);
    // um componente pode estar em mais de um motor (ex.: OCTAVE): fica visivel se o motor atual o usa
    for (auto* c : engineOnly[size_t(eng)]) c->setVisible(true);
    for (int i = 0; i < 5; ++i) engTabs[size_t(i)].setToggleState(i == eng, juce::dontSendNotification);
    if (layerFileLabel) {
        juce::String t;
        const int src = juce::roundToInt(proc.apvts.getRawParameterValue(paramId(layerBase(layerSel) + L::smpSrc).s)->load());
        if ((eng == 3 || eng == 4) && src == 0) {
            const auto n = proc.layerSampleName(layerSel);
            t = n.isNotEmpty() ? "amostra: " + n : "nenhuma amostra: clique em LOAD ou arraste um WAV/AIFF para o plugin";
        }
        if (eng == 2 && juce::roundToInt(proc.apvts.getRawParameterValue(paramId(layerBase(layerSel) + L::wtTable).s)->load()) == kNumBuiltinTables) {
            const auto n = proc.layerWavetableName(layerSel);
            t = n.isNotEmpty() ? "tabela: " + n : "nenhuma tabela: clique em IMPORT WAV";
        }
        if (layerFileLabel->getText() != t) layerFileLabel->setText(t, juce::dontSendNotification);
    }
}

void AtmosEditor::chooseFile(bool wavetable) {
    chooser = std::make_shared<juce::FileChooser>(wavetable ? "Importar tabela de ondas (WAV)" : "Carregar amostra (WAV / AIFF)", juce::File(), "*.wav;*.aif;*.aiff;*.flac");
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, wavetable](const juce::FileChooser& fc) {
        const auto f = fc.getResult();
        if (f == juce::File()) return;
        juce::String err;
        proc.noteUserInteraction();
        const bool ok = wavetable ? proc.loadLayerWavetable(layerSel, f, err) : proc.loadLayerSample(layerSel, f, err);
        if (!ok) juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "EPINOX ATMOS", err);
        updateLayerPageVisibility();
    });
}

bool AtmosEditor::isInterestedInFileDrag(const juce::StringArray& files) {
    for (const auto& f : files) if (f.endsWithIgnoreCase(".wav") || f.endsWithIgnoreCase(".aif") || f.endsWithIgnoreCase(".aiff") || f.endsWithIgnoreCase(".flac")) return true;
    return false;
}
void AtmosEditor::filesDropped(const juce::StringArray& files, int, int) {
    if (files.isEmpty()) return;
    const juce::File f(files[0]);
    juce::String err;
    proc.noteUserInteraction();
    const int engPi = layerBase(layerSel) + L::engine;
    const int eng = juce::roundToInt(proc.apvts.getRawParameterValue(paramId(engPi).s)->load());
    bool ok;
    if (eng == 2) ok = proc.loadLayerWavetable(layerSel, f, err);
    else {
        ok = proc.loadLayerSample(layerSel, f, err);
        if (ok && eng != 3 && eng != 4) proc.setParamPlain(engPi, 4.0f);   // vira SAMPLE
    }
    if (!ok) juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "EPINOX ATMOS", err);
    showPage(pageLayer);
    updateLayerPageVisibility();
}

void AtmosEditor::updateEnvLfoAttachments() {
    const int eb = envSel == 0 ? P::e1A : P::e2A;
    envA->attachTo(eb);
    envD->attachTo(eb + 1);
    envS->attachTo(eb + 2);
    envR->attachTo(eb + 3);
    for (auto* c : root.getChildren())
        if (c->getProperties().contains("env")) c->setVisible(int(c->getProperties()["env"]) == envSel + 1);
    env1Btn.setToggleState(envSel == 0, juce::dontSendNotification);
    env2Btn.setToggleState(envSel == 1, juce::dontSendNotification);
    const int lb = lfoSel == 0 ? P::l1Shape : P::l2Shape;
    lfoShape->attachTo(lb);
    lfoSync->attachTo(lb + 1);
    lfoRate->attachTo(lb + 2);
    lfoDiv->attachTo(lb + 3);
    lfoDepth->attachTo(lb + 4);
    lfoFade->attachTo(lb + 6);
    lfoView.lfo = lfoSel;
    lfo1Btn.setToggleState(lfoSel == 0, juce::dontSendNotification);
    lfo2Btn.setToggleState(lfoSel == 1, juce::dontSendNotification);
}

void AtmosEditor::showPage(int p) {
    page = juce::jlimit(0, numPages - 1, p);
    nebula.setVisible(page == pageNebula);   // nas outras paginas o display vira painel escuro (e a animacao para: menos CPU)
    for (int i = 1; i < numPages; ++i) pages[size_t(i)].setVisible(i == page);
    for (int i = 0; i < numPages; ++i) pageTabs[size_t(i)].setToggleState(i == page, juce::dontSendNotification);
    root.repaint();
}

juce::StringArray AtmosEditor::searchPresets(const juce::String& text) const {
    juce::StringArray out;
    const auto q = text.trim().toLowerCase();
    if (q.isEmpty()) return out;
    for (int i = 0; i < kNumFactoryPresets; ++i) {
        const juce::String hay = juce::String(kFactoryPresets[i].name) + " " + kFactoryPresets[i].family + " " + kFactoryPresets[i].category;
        if (hay.toLowerCase().contains(q)) out.add(kFactoryPresets[i].name);
    }
    for (const auto& f : proc.userPresetFiles()) if (f.getFileNameWithoutExtension().toLowerCase().contains(q)) out.add(f.getFileNameWithoutExtension());
    return out;
}

void AtmosEditor::showSearch() {
    auto* w = new juce::AlertWindow("EPINOX ATMOS", "Buscar preset (nome, familia ou categoria):", juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor("q", "");
    w->addButton("Buscar", 1, juce::KeyPress(juce::KeyPress::returnKey));
    w->addButton("Cancelar", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    w->enterModalState(true, juce::ModalCallbackFunction::create([this, w](int r) {
        if (r != 1) return;
        const auto found = searchPresets(w->getTextEditorContents("q"));
        juce::PopupMenu m;
        if (found.isEmpty()) m.addItem(-1, "(nada encontrado)", false);
        for (int i = 0; i < found.size(); ++i) m.addItem(1 + i, found[i]);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(presetName), [this, found](int k) {
            if (k < 1) return;
            const auto name = found[k - 1];
            proc.noteUserInteraction();
            for (int i = 0; i < kNumFactoryPresets; ++i) if (name == kFactoryPresets[i].name) { proc.loadFactoryPreset(i); return; }
            for (const auto& f : proc.userPresetFiles()) if (f.getFileNameWithoutExtension() == name) { proc.loadUserPreset(f); return; }
        });
    }), true);
}

void AtmosEditor::showPresetMenu() {
    juce::PopupMenu m;
    m.addItem(3000, "Buscar por nome...");
    m.addSeparator();
    juce::StringArray families;
    for (int i = 0; i < kNumFactoryPresets; ++i) families.addIfNotAlreadyThere(kFactoryPresets[i].family);
    for (const auto& fam : families) {
        juce::PopupMenu sub;
        for (int i = 0; i < kNumFactoryPresets; ++i)
            if (fam == kFactoryPresets[i].family)
                sub.addItem(1 + i, juce::String(kFactoryPresets[i].name) + "   (" + kFactoryPresets[i].category + ")", true, proc.getPresetName() == kFactoryPresets[i].name);
        m.addSubMenu(fam, sub);
    }
    juce::PopupMenu cats;
    juce::StringArray catNames;
    for (int i = 0; i < kNumFactoryPresets; ++i) catNames.addIfNotAlreadyThere(kFactoryPresets[i].category);
    catNames.sort(true);
    for (int c = 0; c < catNames.size(); ++c) {
        juce::PopupMenu sub;
        for (int i = 0; i < kNumFactoryPresets; ++i) if (catNames[c] == kFactoryPresets[i].category) sub.addItem(1 + i, kFactoryPresets[i].name);
        cats.addSubMenu(catNames[c], sub);
    }
    m.addSubMenu("Categorias", cats);
    const auto users = proc.userPresetFiles();
    juce::PopupMenu um;
    for (int i = 0; i < users.size(); ++i) um.addItem(1000 + i, users[i].getFileNameWithoutExtension(), true, users[i].getFullPathName() == proc.currentUserPresetPath());
    if (users.isEmpty()) um.addItem(-1, "(nenhum ainda: use SAVE)", false);
    m.addSubMenu("User Presets", um);
    juce::PopupMenu fav;
    const auto favs = proc.favourites();
    for (int i = 0; i < kNumFactoryPresets; ++i) if (favs.contains(kFactoryPresets[i].name)) fav.addItem(1 + i, kFactoryPresets[i].name);
    for (int i = 0; i < users.size(); ++i) if (favs.contains(users[i].getFileNameWithoutExtension())) fav.addItem(1000 + i, users[i].getFileNameWithoutExtension());
    if (favs.isEmpty()) fav.addItem(-1, "(nenhum favorito)", false);
    m.addSubMenu("Favoritos", fav);
    m.addSeparator();
    const auto cur = proc.getPresetName();
    m.addItem(2001, proc.isFavourite(cur) ? "Tirar dos favoritos: " + cur : "Favoritar: " + cur);
    m.addItem(2002, "Save As...");
    m.addItem(2003, "Import...");
    m.addItem(2004, "Export...");
    m.addItem(2005, "Reset (Epinox Default)");
    m.addItem(2006, "Abrir a pasta de presets");
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(presetName), [this, users, cur](int r) {
        proc.noteUserInteraction();
        if (r == 3000) showSearch();
        else if (r >= 1 && r <= kNumFactoryPresets) proc.loadFactoryPreset(r - 1);
        else if (r >= 1000 && r < 1000 + users.size()) proc.loadUserPreset(users[r - 1000]);
        else if (r == 2001) proc.toggleFavourite(cur);
        else if (r == 2002) savePresetAs(cur);
        else if (r == 2003 || r == 2004) {
            chooser = std::make_shared<juce::FileChooser>(r == 2003 ? "Importar preset" : "Exportar preset", AtmosProcessor::userPresetDirectory(), "*.epxatmos");
            const int flags = r == 2003 ? juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
                                        : juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting;
            chooser->launchAsync(flags, [this, r](const juce::FileChooser& fc) {
                const auto f = fc.getResult();
                if (f == juce::File()) return;
                if (r == 2003) {
                    if (!proc.loadUserPreset(f)) juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "EPINOX ATMOS", "Arquivo invalido.");
                    else {
                        AtmosProcessor::userPresetDirectory().createDirectory();
                        f.copyFileTo(AtmosProcessor::userPresetDirectory().getChildFile(f.getFileName()));
                    }
                } else proc.exportPreset(f.withFileExtension("epxatmos"));
            });
        } else if (r == 2005) proc.loadFactoryPreset(0);
        else if (r == 2006) { AtmosProcessor::userPresetDirectory().createDirectory(); AtmosProcessor::userPresetDirectory().startAsProcess(); }
    });
}

void AtmosEditor::savePresetAs(const juce::String& suggestion) {
    auto* w = new juce::AlertWindow("EPINOX ATMOS", "Nome do preset:", juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor("name", suggestion);
    w->addButton("Salvar", 1, juce::KeyPress(juce::KeyPress::returnKey));
    w->addButton("Cancelar", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    w->enterModalState(true, juce::ModalCallbackFunction::create([this, w](int r) {
        if (r == 1) {
            juce::String err;
            if (!proc.saveUserPreset(w->getTextEditorContents("name"), err))
                juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "EPINOX ATMOS", err);
        }
    }), true);
}

juce::Array<juce::Component*> AtmosEditor::visibleControls() {
    juce::Array<juce::Component*> out;
    std::function<void(juce::Component&)> walk = [&](juce::Component& c) {
        for (auto* ch : c.getChildren()) {
            if (!ch->isVisible()) continue;
            const bool leaf = dynamic_cast<juce::Button*>(ch) || dynamic_cast<juce::ComboBox*>(ch) || dynamic_cast<juce::Slider*>(ch) ||
                              dynamic_cast<Knob*>(ch) || dynamic_cast<ModeList*>(ch) || dynamic_cast<LayerList*>(ch) || dynamic_cast<CurveEditor*>(ch);
            if (leaf) out.add(ch);
            if (!dynamic_cast<Knob*>(ch) && !dynamic_cast<juce::ComboBox*>(ch) && !dynamic_cast<juce::Slider*>(ch)) walk(*ch);
        }
    };
    walk(root);
    return out;
}

void AtmosEditor::timerCallback() {
    ++tick;
    if (page == pageNebula) nebula.tick();
    // historico de undo: acompanha as edicoes feitas na interface
    const bool mouseDown = juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown();
    if (mouseDown && isMouseOverOrDragging(true)) proc.noteUserInteraction();
    proc.trackUndo(mouseDown);
    undoBtn.setEnabled(proc.canUndo());
    redoBtn.setEnabled(proc.canRedo());
    // gerador e RANDOM
    if (proc.applyGenerateResult()) { selectLayer(layerSel); matrix.refresh(); }
    // GRAVAR A ATMOSFERA
    {
        juce::String err;
        if (proc.pollResample(err)) {
            if (err.isNotEmpty()) juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "EPINOX ATMOS", err);
            updateLayerPageVisibility();
        }
        if (recBtn) {
            const int rs = proc.resampleState();
            const auto t = rs == 1 ? juce::String("ESPERA...") : rs == 2 ? "REC " + juce::String(juce::roundToInt(proc.resampleProgress() * 100.0f)) + "%" : juce::String("REC");
            if (recBtn->getButtonText() != t) recBtn->setButtonText(t);
            recBtn->setToggleState(rs == 1 || rs == 2, juce::dontSendNotification);
        }
    }
    morphSlider.setEnabled(proc.apvts.getRawParameterValue("ab_morph_on")->load() > 0.5f);
    if (genButton) {
        const auto t = proc.isGenerating() ? juce::String("GERANDO...") : juce::String("GENERATE");
        if (genButton->getButtonText() != t) genButton->setButtonText(t);
    }
    if (modes.shown != juce::roundToInt(proc.apvts.getRawParameterValue("mode")->load())) modes.repaint();
    layers.repaint();
    curve.repaint();
    lfoView.repaint();
    particleView.tick();
    spectrumView.repaint();
    if ((tick % 2) == 0 && page == pageMotion) motionTrace.push();
    if (globalGraph && page == pageMotion) globalGraph->refresh();
    if (layerFilterGraph && page == pageLayer) layerFilterGraph->refresh();
    updateLayerPageVisibility();
    // sincronizado: troca RATE <-> DIVISAO e TIME <-> BARS
    const bool lsync = proc.apvts.getRawParameterValue(lfoSel == 0 ? "l1_sync" : "l2_sync")->load() > 0.5f;
    lfoDiv->setEnabled(lsync);
    lfoRate->dimmed = lsync;
    for (int k = 0; k < 2; ++k)
        if (lfoRateKnob[k]) lfoRateKnob[k]->dimmed = proc.apvts.getRawParameterValue(k == 0 ? "l1_sync" : "l2_sync")->load() > 0.5f;
    if (delayTimeKnob) delayTimeKnob->dimmed = proc.param(P::dlSync)->getValue() > 0.5f;
    const bool esync = proc.apvts.getRawParameterValue("evo_sync")->load() > 0.5f;
    evoBars->setEnabled(esync);
    evoTime->dimmed = esync;
    const bool on[4] = {proc.param(P::drOn)->getValue() > 0.5f, proc.param(P::chOn)->getValue() > 0.5f, proc.param(P::dlOn)->getValue() > 0.5f,
                        proc.param(P::rvOn)->getValue() > 0.5f};
    fxDrive->dimmed = !on[0]; fxChorus->dimmed = !on[1]; fxDelay->dimmed = !on[2]; fxReverb->dimmed = !on[3];
    fxPower.setToggleState(on[0] || on[1] || on[2] || on[3], juce::dontSendNotification);
    for (auto* k : {lfoRate.get(), evoTime.get(), fxDrive, fxChorus, fxDelay, fxReverb}) k->repaint();
    const int vm = juce::roundToInt(proc.apvts.getRawParameterValue("v_mode")->load());
    vPoly.setToggleState(vm == 0, juce::dontSendNotification);
    vMono.setToggleState(vm == 1, juce::dontSendNotification);
    vLegato.setToggleState(vm == 2, juce::dontSendNotification);
    abA.setToggleState(proc.abSlot() == 0, juce::dontSendNotification);
    abB.setToggleState(proc.abSlot() == 1, juce::dontSendNotification);
    const auto pn = proc.getPresetName() + (proc.isFavourite(proc.getPresetName()) ? "  *" : "");
    if (presetName.getButtonText() != pn) presetName.setButtonText(pn);
    presetDel.setEnabled(proc.currentUserPresetPath().isNotEmpty());
    if ((tick % 8) == 0) matrix.refresh();
    meterL = std::max(proc.vis().peakL.load(), meterL * 0.85f);
    meterR = std::max(proc.vis().peakR.load(), meterR * 0.85f);
    if (proc.vis().clipped.load()) { clipHold = 45; const_cast<atmos::VisData&>(proc.vis()).clipped.store(false); }
    if (clipHold > 0) --clipHold;
    root.repaint(juce::Rectangle<int>(1144, 730, 276, 56));
    if (page == pageVoice || page == pageTension || page == pageMix) root.repaint(juce::Rectangle<int>(376, 184, 688, 268));
    for (auto* pg : {&pages[size_t(pageTension)], &pages[size_t(pageMix)]}) if (pg->isVisible()) pg->repaint();
}

void AtmosEditor::paint(juce::Graphics& g) { g.fillAll(kBg); }

void AtmosEditor::resized() {
    root.setBounds(0, 0, kBaseW, kBaseH);
    root.setTransform(juce::AffineTransform::scale(float(getWidth()) / float(kBaseW), float(getHeight()) / float(kBaseH)));
}

void AtmosEditor::paintRoot(juce::Graphics& g) {
    g.fillAll(kBg);
    {
        juce::Random r(77);
        for (int corner = 0; corner < 4; ++corner) {
            const float cx = corner % 2 == 0 ? 0.0f : float(kBaseW), cy = corner < 2 ? 0.0f : float(kBaseH);
            for (int i = 0; i < 90; ++i) {
                const float x = cx + (corner % 2 ? -1.0f : 1.0f) * r.nextFloat() * 170.0f;
                const float y = cy + (corner < 2 ? 1.0f : -1.0f) * r.nextFloat() * (110.0f - std::fabs(x - cx) * 0.45f);
                g.setColour(juce::Colour(0xff9aa5a0).withAlpha(0.03f + r.nextFloat() * 0.05f));
                g.drawLine(x, y, x + (r.nextFloat() - 0.5f) * 26.0f, y + (r.nextFloat() - 0.5f) * 12.0f, 0.6f + r.nextFloat());
            }
        }
    }
    // ---------------- cabecalho (logo EPINOX original + ATMOS)
    {
        const float lw = 330.0f, lh = lw / brand::kLogoAspect;
        const juce::Rectangle<float> la((float(kBaseW) - lw) * 0.5f, 2.0f, lw, lh);
        if (logo.isValid()) {
            g.setOpacity(1.0f);
            g.setColour(juce::Colours::white);
            g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
            g.drawImage(logo, la, juce::RectanglePlacement::stretchToFit);
        }
        const float capH = 19.0f, tw = lw * 0.62f;
        brand::drawThinTitle(g, "ATMOS", "", (float(kBaseW) - tw) * 0.5f, la.getBottom() + 4.0f, tw, capH, juce::Colour(0xfff1f4f2), kNeon);
        const float ly = la.getBottom() + 4.0f + capH * 0.5f;
        g.setGradientFill(juce::ColourGradient(kNeon.withAlpha(0.0f), float(kBaseW) * 0.5f - 330.0f, ly, kNeon, float(kBaseW) * 0.5f - 200.0f, ly, false));
        g.fillRect(float(kBaseW) * 0.5f - 330.0f, ly - 0.75f, 120.0f, 1.5f);
        g.setGradientFill(juce::ColourGradient(kNeon, float(kBaseW) * 0.5f + 210.0f, ly, kNeon.withAlpha(0.0f), float(kBaseW) * 0.5f + 330.0f, ly, false));
        g.fillRect(float(kBaseW) * 0.5f + 210.0f, ly - 0.75f, 120.0f, 1.5f);
        g.setColour(kText);
        g.setFont(uiFont(13.0f, false, 0.55f));
        g.drawText("ATMOSPHERIC SOUND ENGINE", 66, 64, 380, 20, juce::Justification::centredLeft);
        g.drawText("FEEL THE INVISIBLE", float(kBaseW) - 446.0f, 64.0f, 380.0f, 20.0f, juce::Justification::centredRight);
        g.setColour(juce::Colour(0xffc6cfca));
        g.drawLine(42, 56, 42, 92, 1.4f);
        g.drawLine(42, 56, 66, 56, 1.4f);
        g.drawLine(float(kBaseW) - 42, 56, float(kBaseW) - 42, 92, 1.4f);
        g.drawLine(float(kBaseW) - 66, 56, float(kBaseW) - 42, 56, 1.4f);
        g.setColour(kDim);
        g.setFont(uiFont(10.0f, false, 0.2f));
        g.drawText(juce::String("v") + JucePlugin_VersionString, float(kBaseW) * 0.5f + lw * 0.5f + 6.0f, 22.0f, 80.0f, 14.0f, juce::Justification::centredLeft);
    }
    // ---------------- paineis
    drawPanel(g, {20, 146, 336, 248}, "ATMOS ENGINE");
    drawPanel(g, {20, 402, 336, 164}, "LAYER ENGINE");
    drawPanel(g, {368, 146, 704, 420}, "");
    drawPanel(g, {1084, 146, 336, 144}, "EVOLUTION ENGINE", 40.0f);
    drawPanel(g, {1084, 298, 336, 130}, "PARTICLE ENGINE", 40.0f);
    drawPanel(g, {1084, 436, 336, 130}, "SPECTRAL MORPH", 40.0f);
    drawPanel(g, {20, 574, 336, 146}, "ENVELOPE");
    drawPanel(g, {368, 574, 340, 146}, "LFO");
    drawPanel(g, {1084, 574, 336, 146}, "FX", 40.0f);
    drawPanel(g, {20, 730, 150, 56}, "");
    drawPanel(g, {186, 730, 576, 56}, "");
    drawPanel(g, {776, 730, 356, 56}, "");
    drawPanel(g, {1144, 730, 276, 56}, "");
    g.setColour(kText);
    g.setFont(uiFont(13.0f, true, 0.25f));
    g.drawText("PRESETS", 202, 742, 90, 32, juce::Justification::centredLeft);
    g.drawText("VOLUME", 1158, 742, 80, 32, juce::Justification::centredLeft);
    g.setGradientFill(juce::ColourGradient(kNeon.withAlpha(0.0f), 520, 454, kNeon.withAlpha(0.7f), 720, 454, true));
    g.fillRect(560.0f, 453.0f, 320.0f, 1.2f);
    g.setColour(kDim);
    g.setFont(uiFont(10.5f, true, 0.15f));
    g.drawText(juce::String("LAYER ") + juce::String::charToString(juce::juce_wchar('A' + layerSel)), 946, 150, 110, 26, juce::Justification::centred);
    // paginas: painel escuro por cima da nebulosa
    if (page != pageNebula) {
        const auto d = juce::Rectangle<float>(376, 184, 688, 268);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff0b1110), d.getCentreX(), d.getY(), juce::Colour(0xff070909), d.getCentreX(), d.getBottom(), false));
        g.fillRoundedRectangle(d, 5.0f);
        g.setColour(kEdge);
        g.drawRoundedRectangle(d.reduced(0.5f), 5.0f, 1.0f);
    }
    // medidor de saida + clip
    {
        const float lvl = juce::jlimit(0.0f, 1.0f, std::max(meterL, meterR));
        for (int k = 0; k < 16; ++k) {
            const float t = (float(k) + 0.5f) / 16.0f;
            const float db = -48.0f + 48.0f * t;
            g.setColour(gainToDb(lvl) >= db ? (db > -3.0f ? juce::Colour(0xffffd23a) : kNeon) : kTrack);
            g.fillRect(1362.0f + float(k) * 3.2f, 750.0f, 2.2f, 16.0f);
        }
        g.setColour(clipHold > 0 ? juce::Colour(0xffff4a3a) : kTrack);
        g.fillEllipse(1362.0f, 770.0f, 6.0f, 6.0f);
        g.setColour(kDim);
        g.setFont(uiFont(9.5f));
        g.drawText(proc.param(P::msVolume)->getCurrentValueAsText(), 1372, 766, 46, 14, juce::Justification::centredLeft);
    }
    if (page == pageVoice) {
        const auto b = juce::Rectangle<float>(376 + 10, 216 + 128, 668, 100);
        const auto& v = proc.vis();
        auto stat = [&](float x, const juce::String& t, const juce::String& val) {
            g.setColour(kDim);
            g.setFont(uiFont(10.5f, true, 0.1f));
            g.drawText(t, x, b.getY(), 150, 16, juce::Justification::centredLeft);
            g.setColour(kText);
            g.setFont(uiFont(20.0f, true));
            g.drawText(val, x, b.getY() + 16, 150, 26, juce::Justification::centredLeft);
        };
        stat(b.getX(), "VOZES ATIVAS", juce::String(v.voices.load()));
        stat(b.getX() + 120, "GRAOS ATIVOS", juce::String(v.grains.load()));
        stat(b.getX() + 240, "CPU (PLUGIN)", juce::String(juce::roundToInt(proc.cpuLoad() * 100.0f)) + "%");
        stat(b.getX() + 360, "MIDI LEARN", juce::String(proc.numMidiLearn()) + " CC");
        const float corr = v.correlation.load();
        g.setColour(kDim);
        g.setFont(uiFont(10.5f, true, 0.1f));
        g.drawText("CORRELACAO", b.getX() + 480, b.getY(), 180, 16, juce::Justification::centredLeft);
        const auto cb = juce::Rectangle<float>(b.getX() + 480, b.getY() + 24, 180, 10);
        g.setColour(kTrack);
        g.fillRoundedRectangle(cb, 3.0f);
        g.setColour(corr < 0.0f ? juce::Colour(0xffffa03a) : kNeon);
        g.fillRect(juce::Rectangle<float>(cb.getX() + cb.getWidth() * (0.5f + 0.5f * corr) - 2.0f, cb.getY() - 3.0f, 4.0f, cb.getHeight() + 6.0f));
        g.setColour(kDim);
        g.setFont(uiFont(10.5f));
        g.drawText("PICO DE SAIDA: " + juce::String(gainToDb(std::max(meterL, meterR)), 1) + " dBFS" +
                       (proc.midiLearnPending() ? "      MIDI LEARN: mexa um controle MIDI..." : ""),
                   b.getX(), b.getY() + 56, 600, 16, juce::Justification::centredLeft);
    }
}
