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
    attachTo(paramIndex);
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
    for (int i = 0; i < kNumModes; ++i) {
        auto r = juce::Rectangle<float>(0, rh * float(i), float(getWidth()), rh).reduced(0, 2.0f);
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
    const int i = juce::jlimit(0, kNumModes - 1, int(float(e.y) / (float(getHeight()) / float(kNumModes))));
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
        const bool noise = proc.apvts.getRawParameterValue(paramId(layerBase(l) + L::engine).s)->load() > 0.5f;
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
        g.drawText(noise ? "NOISE" : "SYNTH", juce::Rectangle<float>(r.getX() + 36.0f, r.getY(), 40.0f, r.getHeight()), juce::Justification::centred);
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

// ====================================================================================================== editor
using namespace ui;

AtmosEditor::AtmosEditor(AtmosProcessor& p) : AudioProcessorEditor(&p), proc(p) {
    setLookAndFeel(&look);
    logo = juce::ImageCache::getFromMemory(BinaryData::epinoxlogo_png, BinaryData::epinoxlogo_pngSize);
    root.ed = this;
    addAndMakeVisible(root);

    auto own = [this](auto* c) -> decltype(c) { owned.emplace_back(c); return c; };
    auto knob = [&](juce::Component& parent, int pid, const juce::String& name, const juce::String& tip, juce::Rectangle<int> b) {
        auto* k = own(new Knob(proc, pid, name, tip));
        k->setBounds(b);
        parent.addAndMakeVisible(k);
        return k;
    };
    auto toggle = [&](juce::Component& parent, int pid, const juce::String& txt, const juce::String& tip, juce::Rectangle<int> b) {
        auto* t = own(new Toggle(proc, pid, txt, tip));
        t->setBounds(b);
        parent.addAndMakeVisible(t);
        return t;
    };
    auto choice = [&](juce::Component& parent, int pid, const juce::String& tip, juce::Rectangle<int> b) {
        auto* c = own(new Choice(proc, pid, tip));
        c->setBounds(b);
        parent.addAndMakeVisible(c);
        return c;
    };

    // ---------------- coluna esquerda
    modes.setBounds(36, 178, 304, 214);
    root.addAndMakeVisible(modes);
    layers.setBounds(36, 432, 304, 128);
    layers.onSelect = [this](int l) { selectLayer(l); showPage(pageLayer); };
    root.addAndMakeVisible(layers);
    addLayer.setBounds(318, 408, 26, 20);
    addLayer.setTooltip("Liga a proxima camada desligada");
    addLayer.onClick = [this] {
        for (int l = 0; l < 4; ++l) {
            const int pi = layerBase(l) + L::on;
            if (proc.param(pi)->getValue() < 0.5f) { proc.setParamPlain(pi, 1.0f); selectLayer(l); showPage(pageLayer); break; }
        }
    };
    root.addAndMakeVisible(addLayer);

    // ---------------- centro: motor da camada + paginas
    engSynth.setBounds(388, 150, 124, 26);
    engNoise.setBounds(518, 150, 124, 26);
    engSynth.setTooltip("Motor da camada selecionada: SYNTH (osciladores)");
    engNoise.setTooltip("Motor da camada selecionada: NOISE (COSMIC NOISE ENGINE)");
    engSynth.onClick = [this] { proc.setParamPlain(layerBase(layerSel) + L::engine, 0.0f); updateLayerPageVisibility(); };
    engNoise.onClick = [this] { proc.setParamPlain(layerBase(layerSel) + L::engine, 1.0f); updateLayerPageVisibility(); };
    root.addAndMakeVisible(engSynth);
    root.addAndMakeVisible(engNoise);
    static const char* pageNames[numPages] = {"NEBULA", "LAYER", "MOD", "FX", "VOICE"};
    for (int i = 0; i < numPages; ++i) {
        auto& t = pageTabs[size_t(i)];
        t.setButtonText(pageNames[i]);
        t.setClickingTogglesState(false);
        t.setBounds(732 + i * 66, 150, 62, 26);
        t.onClick = [this, i] { showPage(i); };
        root.addAndMakeVisible(t);
    }
    pageTabs[0].setTooltip("Visualizador da atmosfera");
    pageTabs[1].setTooltip("Parametros da camada selecionada");
    pageTabs[2].setTooltip("LFO 1 e LFO 2 completos");
    pageTabs[3].setTooltip("DRIVE, CHORUS, DELAY e REVERB completos");
    pageTabs[4].setTooltip("Vozes, qualidade, estereo e saida");
    const juce::Rectangle<int> display(376, 184, 688, 254);
    nebula.setBounds(display);
    root.addAndMakeVisible(nebula);
    for (int i = 1; i < numPages; ++i) {
        pages[size_t(i)].setBounds(display);
        root.addChildComponent(pages[size_t(i)]);
    }
    // macros
    struct M { int pid; const char* name; const char* tip; };
    const M ms[6] = {{P::mDepth, "DEPTH", "Profundidade: distancia, graves, reverb e largura"},
                     {P::mEvolution, "EVOLUTION", "Intensidade das transformacoes: EVOLUTION, troca de camadas, profundidade da modulacao"},
                     {P::mEmotion, "EMOTION", "Personalidade harmonica: brilho, harmonicos, shimmer, tensao (depende do modo)"},
                     {P::mDensity, "DENSITY", "Quantidade de elementos: unison, ruido, camadas C/D, chorus"},
                     {P::mMotion, "MOTION", "Movimento interno: INFINITE MOTION, LFOs, auto pan"},
                     {P::mSpace, "SPACE", "Espacialidade: reverb, decay, delay e largura"}};
    for (int i = 0; i < 6; ++i) {
        auto* k = own(new Knob(proc, ms[i].pid, ms[i].name, juce::String(ms[i].tip) + "\n50% = neutro"));
        k->setBounds(396 + i * 110, 448, 96, 116);
        root.addAndMakeVisible(k);
    }

    buildLayerPage();

    // ---------------- pagina MOD (LFO 1 e LFO 2 completos)
    {
        auto& pg = pages[size_t(pageMod)];
        for (int k = 0; k < 2; ++k) {
            const int b = k == 0 ? P::l1Shape : P::l2Shape;
            const int y = 8 + k * 122;
            auto* lbl = own(new juce::Label("", k == 0 ? "LFO 1" : "LFO 2"));
            lbl->setFont(uiFont(13.0f, true, 0.2f));
            lbl->setBounds(10, y, 70, 22);
            pg.addAndMakeVisible(lbl);
            choice(pg, b, "Forma de onda", {10, y + 26, 150, 24});
            toggle(pg, b + 1, "SYNC", "Sincroniza com o BPM", {10, y + 56, 72, 24});
            choice(pg, b + 3, "Divisao (com SYNC)", {88, y + 56, 72, 24});
            toggle(pg, b + 9, "RETRIG", "Recomeca a cada nota (quando nenhuma outra esta segurada)", {10, y + 86, 72, 24});
            toggle(pg, b + 10, "BIPOLAR", "Bipolar (-1..+1) ou unipolar (0..1)", {88, y + 86, 72, 24});
            const char* names[6] = {"RATE", "DEPTH", "PHASE", "FADE IN", "DELAY", "SMOOTH"};
            const int offs[6] = {2, 4, 5, 6, 7, 8};
            for (int j = 0; j < 6; ++j) knob(pg, b + offs[j], names[j], juce::String("LFO ") + juce::String(k + 1) + ": " + names[j], {176 + j * 84, y, 78, 110});
        }
    }
    // ---------------- pagina FX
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
            const int cx = (i % 2) * 344, cy = (i / 2) * 127;
            toggle(pg, cells[i].on, cells[i].name, juce::String("Liga/desliga o ") + cells[i].name, {cx + 6, cy + 4, 84, 22});
            if (cells[i].type >= 0) choice(pg, cells[i].type, "Tipo", {cx + 96, cy + 4, 128, 22});
            if (cells[i].on == P::dlOn) toggle(pg, P::dlSync, "SYNC", "Tempo sincronizado com o BPM", {cx + 230, cy + 4, 50, 22});
            if (cells[i].on == P::dlOn) choice(pg, P::dlDiv, "Divisao (com SYNC)", {cx + 284, cy + 4, 56, 22});
            const auto& ks = cells[i].knobs;
            const int kw = std::min(68, 340 / int(ks.size()));
            for (size_t j = 0; j < ks.size(); ++j) {
                auto* k = knob(pg, ks[j].first, ks[j].second, juce::String(cells[i].name) + ": " + ks[j].second, {cx + 4 + int(j) * kw, cy + 30, kw, 92});
                if (ks[j].first == P::dlTime) delayTimeKnob = k;
            }
        }
    }
    // ---------------- pagina VOICE
    {
        auto& pg = pages[size_t(pageVoice)];
        knob(pg, P::vGlide, "GLIDE", "Portamento (MONO/LEGATO)", {10, 8, 76, 104});
        knob(pg, P::vBend, "BEND", "Alcance do pitch bend", {90, 8, 76, 104});
        knob(pg, P::vLimit, "VOICES", "Limite de vozes (o modo de qualidade tambem limita: ECO 8, HIGH 12, ULTRA 16)", {170, 8, 76, 104});
        knob(pg, P::msTune, "TUNE", "Afinacao geral", {250, 8, 76, 104});
        knob(pg, P::stWidth, "WIDTH", "Largura estereo geral (0 = mono)", {330, 8, 76, 104});
        knob(pg, P::stLowFreq, "LOW MONO", "Abaixo desta frequencia o som fica mono", {410, 8, 76, 104});
        auto* ql = own(new juce::Label("", "QUALITY"));
        ql->setFont(uiFont(11.0f, true, 0.1f));
        ql->setBounds(500, 10, 180, 18);
        pg.addAndMakeVisible(ql);
        choice(pg, P::vQuality, "ECO: menos vozes e unison (CPU baixa) / HIGH / ULTRA: mais vozes e unison", {500, 30, 180, 24});
        toggle(pg, P::stLowMono, "LOW MONO", "Graves em mono (compatibilidade com sistemas mono e pistas)", {500, 60, 88, 24});
        toggle(pg, P::msProtect, "PROTECT", "Protecao de saida (limitador suave, nada passa de -0.2 dBFS)", {592, 60, 88, 24});
        auto* vq = own(new juce::ComboBox());
        vq->addItem("Visual: OFF", 1);
        vq->addItem("Visual: LOW", 2);
        vq->addItem("Visual: HIGH", 3);
        vq->setSelectedId(proc.visualQuality() + 1, juce::dontSendNotification);
        vq->onChange = [this, vq] { proc.setVisualQuality(vq->getSelectedId() - 1); };
        vq->setTooltip("Qualidade da animacao (OFF/LOW economizam CPU da interface)");
        vq->setBounds(500, 90, 180, 24);
        pg.addAndMakeVisible(vq);
    }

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

    // ---------------- direita: INFINITE MOTION
    moSync = std::make_unique<Toggle>(proc, P::moSync, "SYNC", "Movimento preso ao BPM (compassos) em vez de Hz");
    moSync->setBounds(1300, 304, 48, 20);
    root.addAndMakeVisible(*moSync);
    moBars = std::make_unique<Choice>(proc, P::moBars, "Velocidade em compassos (com SYNC)");
    moBars->setBounds(1352, 304, 62, 20);
    root.addAndMakeVisible(*moBars);
    moAmount = std::make_unique<Knob>(proc, P::moAmount, "AMOUNT", "Quanto o som se move sozinho (afinacao, filtro, pan, harmonicos, nivel)");
    moAmount->setBounds(1092, 328, 62, 96);
    root.addAndMakeVisible(*moAmount);
    moSpeed = std::make_unique<Knob>(proc, P::moSpeed, "SPEED", "Velocidade do movimento");
    moSpeed->setBounds(1154, 328, 62, 96);
    root.addAndMakeVisible(*moSpeed);
    moComplex = std::make_unique<Knob>(proc, P::moComplex, "COMPLEX", "Complexidade (camadas de movimento)");
    moComplex->setBounds(1216, 328, 62, 96);
    root.addAndMakeVisible(*moComplex);
    motionTrace.setBounds(1284, 330, 130, 62);
    motionTrace.setTooltip("Movimento de cada camada ligada");
    root.addAndMakeVisible(motionTrace);
    {
        auto* seedBar = own(new juce::Slider(juce::Slider::LinearBar, juce::Slider::TextBoxLeft));
        seedBar->setColour(juce::Slider::textBoxTextColourId, kText);
        seedBar->setTooltip("RANDOM SEED: o mesmo numero repete o mesmo movimento (salvo no preset)");
        struct AttHolder final : juce::Component { std::unique_ptr<SliderAtt> a; };
        auto* h = new AttHolder();
        h->a = std::make_unique<SliderAtt>(proc.apvts, "mo_seed", *seedBar);
        owned.emplace_back(h);
        seedBar->setBounds(1284, 398, 130, 22);
        seedBar->setTextValueSuffix("  seed");
        root.addAndMakeVisible(seedBar);
    }

    // ---------------- direita: GLOBAL FILTER
    gfType = std::make_unique<Choice>(proc, P::gfType, "Filtro global (depois da soma das camadas)");
    gfType->setBounds(1288, 442, 126, 22);
    root.addAndMakeVisible(*gfType);
    globalGraph = std::make_unique<FilterGraph>(proc, P::gfType, P::gfCutoff, P::gfReso);
    globalGraph->setBounds(1094, 472, 184, 86);
    globalGraph->setTooltip("Resposta real do filtro (impulso medido)");
    root.addAndMakeVisible(*globalGraph);
    gfCut = std::make_unique<Knob>(proc, P::gfCutoff, "CUTOFF", "Corte do filtro global");
    gfCut->setBounds(1284, 468, 64, 92);
    root.addAndMakeVisible(*gfCut);
    gfReso = std::make_unique<Knob>(proc, P::gfReso, "RESO", "Ressonancia do filtro global");
    gfReso->setBounds(1350, 468, 64, 92);
    root.addAndMakeVisible(*gfReso);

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
    // ---------------- baixo: MATRIZ
    matrix.setBounds(720, 574, 352, 146);
    root.addAndMakeVisible(matrix);
    // ---------------- baixo: FX
    fxPower.getProperties().set("power", true);
    fxPower.setClickingTogglesState(false);
    fxPower.setBounds(1094, 580, 24, 24);
    fxPower.setTooltip("Liga/desliga todos os efeitos (DRIVE, CHORUS, DELAY, REVERB)");
    fxPower.onClick = [this] {
        const bool any = proc.param(P::drOn)->getValue() > 0.5f || proc.param(P::chOn)->getValue() > 0.5f || proc.param(P::dlOn)->getValue() > 0.5f ||
                         proc.param(P::rvOn)->getValue() > 0.5f;
        for (int pi : {int(P::drOn), int(P::chOn), int(P::dlOn), int(P::rvOn)}) proc.setParamPlain(pi, any ? 0.0f : 1.0f);
    };
    root.addAndMakeVisible(fxPower);
    {
        auto* edit = own(new juce::TextButton("EDIT"));
        edit->setBounds(1362, 580, 50, 22);
        edit->setTooltip("Abre todos os parametros dos efeitos");
        edit->onClick = [this] { showPage(pageFx); };
        root.addAndMakeVisible(edit);
    }
    fxDrive = std::make_unique<Knob>(proc, P::drAmount, "DRIVE", "Saturacao (liga o DRIVE no FX)");
    fxChorus = std::make_unique<Knob>(proc, P::chMix, "CHORUS", "Chorus (mix)");
    fxDelay = std::make_unique<Knob>(proc, P::dlMix, "DELAY", "Delay (mix)");
    fxReverb = std::make_unique<Knob>(proc, P::rvMix, "REVERB", "Reverb (mix)");
    int fx = 1092;
    for (auto* k : {fxDrive.get(), fxChorus.get(), fxDelay.get(), fxReverb.get()}) { k->setBounds(fx, 608, 80, 106); root.addAndMakeVisible(k); fx += 81; }

    // ---------------- rodape
    abA.setBounds(34, 742, 46, 32);
    abB.setBounds(84, 742, 46, 32);
    abMenu.setBounds(134, 742, 26, 32);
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
    presetPrev.setBounds(298, 742, 30, 32);
    presetName.setBounds(332, 742, 280, 32);
    presetNext.setBounds(616, 742, 30, 32);
    presetSave.setBounds(654, 742, 34, 32);
    presetDup.setBounds(690, 742, 34, 32);
    presetDel.setBounds(726, 742, 30, 32);
    presetPrev.setTooltip("Preset anterior");
    presetNext.setTooltip("Proximo preset");
    presetName.setTooltip("Navegar por familia e categoria, favoritos, importar/exportar");
    presetSave.setTooltip("Salvar (preset do usuario)");
    presetDup.setTooltip("Salvar como copia (Save As / Duplicate)");
    presetDel.setTooltip("Apagar o preset do usuario atual");
    presetPrev.onClick = [this] { proc.stepPreset(-1); };
    presetNext.onClick = [this] { proc.stepPreset(1); };
    presetName.onClick = [this] { showPresetMenu(); };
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
    for (auto* b : {&presetPrev, &presetName, &presetNext, &presetSave, &presetDup, &presetDel}) root.addAndMakeVisible(b);
    vPoly.setBounds(788, 742, 56, 32);
    vMono.setBounds(848, 742, 56, 32);
    vLegato.setBounds(908, 742, 68, 32);
    vPoly.setTooltip("POLY: varias notas");
    vMono.setTooltip("MONO: uma nota por vez (redispara o envelope)");
    vLegato.setTooltip("LEGATO: transicao suave entre notas sobrepostas");
    vPoly.onClick = [this] { proc.setParamPlain(P::vMode, 0.0f); };
    vMono.onClick = [this] { proc.setParamPlain(P::vMode, 1.0f); };
    vLegato.onClick = [this] { proc.setParamPlain(P::vMode, 2.0f); };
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

    updateEnvLfoAttachments();
    selectLayer(0);
    showPage(pageNebula);
    matrix.refresh();

    setResizable(true, true);
    if (auto* c = getConstrainer()) {
        c->setFixedAspectRatio(double(kBaseW) / double(kBaseH));
        c->setSizeLimits(kBaseW * 55 / 100, kBaseH * 55 / 100, kBaseW * 3 / 2, kBaseH * 3 / 2);
    }
    setSize(kBaseW * 85 / 100, kBaseH * 85 / 100);
    startTimerHz(30);
}

AtmosEditor::~AtmosEditor() {
    stopTimer();
    setLookAndFeel(nullptr);
}

void AtmosEditor::buildLayerPage() {
    auto& pg = pages[size_t(pageLayer)];
    auto own = [this](auto* c) -> decltype(c) { owned.emplace_back(c); return c; };
    const int b = layerBase(layerSel);
    auto lknob = [&](int p, const char* name, const char* tip, juce::Rectangle<int> r) {
        auto* k = own(new Knob(proc, b + p, name, tip));
        k->setBounds(r);
        pg.addAndMakeVisible(k);
        layerKnobs.push_back(k);
        return k;
    };
    auto ltog = [&](int p, const char* txt, const char* tip, juce::Rectangle<int> r) {
        auto* t = own(new Toggle(proc, b + p, txt, tip));
        t->setBounds(r);
        pg.addAndMakeVisible(t);
        layerToggles.push_back(t);
        return t;
    };
    auto lchoice = [&](int p, const char* tip, juce::Rectangle<int> r) {
        auto* c = own(new Choice(proc, b + p, tip));
        c->setBounds(r);
        pg.addAndMakeVisible(c);
        layerChoices.push_back(c);
        return c;
    };
    // linha 1: motor
    synthOnly.push_back(lchoice(L::wave, "Forma de onda", {8, 6, 128, 24}));
    noiseOnly.push_back(lchoice(L::nType, "Tipo de ruido (basicos e processados)", {8, 6, 128, 24}));
    synthOnly.push_back(ltog(L::randPhase, "RAND PHASE", "Fase aleatoria a cada nota", {8, 34, 128, 22}));
    ltog(L::solo, "SOLO", "Ouve so esta camada", {8, 60, 62, 22});
    ltog(L::mute, "MUTE", "Cala esta camada", {74, 60, 62, 22});
    const int kw = 60, kh = 96, x0 = 142;
    const char* sn[9] = {"OCTAVE", "SEMI", "FINE", "HARMONIC", "UNISON", "DETUNE", "WIDTH", "DRIFT", "PHASE"};
    const int sp[9] = {L::oct, L::semi, L::fine, L::harmonic, L::unison, L::detune, L::width, L::drift, L::phase};
    const char* st[9] = {"Oitava", "Semitom", "Afinacao fina (cents)",
                         "Harmonic Amount: brilho (Saw/Square), largura do pulso, abertura do Super Saw, quadro da tabela (Harmonic/Spectral), "
                         "ressonancia (Noise Wave)",
                         "Vozes de unison (o modo de qualidade limita)", "Desafinacao entre as vozes de unison", "Abertura estereo do unison",
                         "Analog Drift: microvariacoes lentas de afinacao", "Fase inicial"};
    for (int i = 0; i < 9; ++i) synthOnly.push_back(lknob(sp[i], sn[i], st[i], {x0 + i * kw, 2, kw - 2, kh}));
    const char* nn[7] = {"COLOR", "DENSITY", "MOVE", "RESO", "RANDOM", "TEXTURE", "SPREAD"};
    const int np[7] = {L::nColor, L::nDensity, L::nMove, L::nReso, L::nRandom, L::nTexture, L::width};
    const char* nt[7] = {"Cor: escuro (-) ou claro (+)", "Densidade de rajadas, estalos e camadas internas", "Velocidade/profundidade da modulacao interna",
                         "Ressonancia dos filtros e ressonadores internos", "Quanto a modulacao interna e aleatoria", "Caracteristica secundaria do tipo",
                         "Descorrelacao estereo (0 = mono)"};
    for (int i = 0; i < 7; ++i) noiseOnly.push_back(lknob(np[i], nn[i], nt[i], {x0 + i * kw, 2, kw - 2, kh}));
    // linha 2: filtro e camada
    lchoice(L::fType, "Filtro da camada", {8, 108, 128, 24});
    layerFilterGraph = std::make_unique<FilterGraph>(proc, b + L::fType, b + L::cutoff, b + L::reso);
    layerFilterGraph->setBounds(8, 136, 128, 50);
    pg.addAndMakeVisible(*layerFilterGraph);
    const char* fn[9] = {"CUTOFF", "RESO", "DRIVE", "KEY", "ENV 2", "VEL", "PAN", "FX SEND", "ENV TIME"};
    const int fp[9] = {L::cutoff, L::reso, L::fDrive, L::keyTrack, L::fEnv, L::fVel, L::pan, L::send, L::envScale};
    const char* ft[9] = {"Corte (20 Hz a 20 kHz)", "Ressonancia", "Saturacao antes do filtro", "Key tracking do corte", "Quanto o ENV 2 abre/fecha o filtro",
                         "Quanto a velocidade abre o filtro", "Posicao estereo da camada", "Quanto vai para o DELAY e o REVERB",
                         "Envelope independente: multiplica os tempos do ENV 1 nesta camada"};
    for (int i = 0; i < 9; ++i) lknob(fp[i], fn[i], ft[i], {x0 + i * kw, 108, kw - 2, kh});
    // ranges (teclado e velocidade)
    auto range = [&](int p, const char* txt, juce::Rectangle<int> r) {
        auto* s = own(new juce::Slider(juce::Slider::LinearBar, juce::Slider::TextBoxLeft));
        s->setColour(juce::Slider::textBoxTextColourId, kText);
        s->setTextValueSuffix(juce::String(" ") + txt);
        s->getProperties().set("small", true);
        s->setTooltip(juce::String(txt) + ": a camada so toca dentro do KEY RANGE e do VELOCITY RANGE");
        s->setBounds(r);
        s->getProperties().set("layerParam", p);
        pg.addAndMakeVisible(s);
        return s;
    };
    range(L::keyLo, "key lo", {8, 192, 62, 20});
    range(L::keyHi, "key hi", {74, 192, 62, 20});
    range(L::velLo, "vel lo", {8, 214, 62, 18});
    range(L::velHi, "vel hi", {74, 214, 62, 18});
    selectLayer(layerSel);
}

void AtmosEditor::selectLayer(int layer) {
    layerSel = juce::jlimit(0, 3, layer);
    layers.selected = layerSel;
    const int b = layerBase(layerSel);
    for (auto* k : layerKnobs) k->attachTo(b + (k->paramIndex() - P::numGlobal) % L::count);
    for (auto* t : layerToggles) t->attachTo(b + (t->paramIndex() - P::numGlobal) % L::count);
    for (auto* c : layerChoices) c->attachTo(b + (c->paramIndex() - P::numGlobal) % L::count);
    if (layerFilterGraph) layerFilterGraph->setParams(b + L::fType, b + L::cutoff, b + L::reso);
    // sliders de range: reata
    struct RangeAtt final : juce::Component { std::unique_ptr<SliderAtt> a; };
    for (auto* c : pages[size_t(pageLayer)].getChildren())
        if (auto* s = dynamic_cast<juce::Slider*>(c))
            if (s->getProperties().contains("layerParam")) {
                const int p = int(s->getProperties()["layerParam"]);
                auto* holder = new RangeAtt();
                holder->a = std::make_unique<SliderAtt>(proc.apvts, paramId(b + p).s, *s);
                // o anexo antigo (se houver) e substituido
                const juce::String key = "att" + juce::String(p);
                for (auto it = owned.begin(); it != owned.end(); ++it)
                    if ((*it)->getProperties()["rangeKey"].toString() == key) { owned.erase(it); break; }
                holder->getProperties().set("rangeKey", key);
                owned.emplace_back(holder);
            }
    updateLayerPageVisibility();
    layers.repaint();
}

void AtmosEditor::updateLayerPageVisibility() {
    const bool noise = proc.param(layerBase(layerSel) + L::engine)->getValue() > 0.5f;
    for (auto* c : synthOnly) c->setVisible(!noise);
    for (auto* c : noiseOnly) c->setVisible(noise);
    engSynth.setToggleState(!noise, juce::dontSendNotification);
    engNoise.setToggleState(noise, juce::dontSendNotification);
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
    nebula.setVisible(page == pageNebula);
    for (int i = 1; i < numPages; ++i) pages[size_t(i)].setVisible(i == page);
    for (int i = 0; i < numPages; ++i) pageTabs[size_t(i)].setToggleState(i == page, juce::dontSendNotification);
    root.repaint();
}

void AtmosEditor::showPresetMenu() {
    juce::PopupMenu m;
    // fabrica por familia (e categoria entre parenteses)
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
        if (r >= 1 && r <= kNumFactoryPresets) proc.loadFactoryPreset(r - 1);
        else if (r >= 1000 && r < 1000 + users.size()) proc.loadUserPreset(users[r - 1000]);
        else if (r == 2001) proc.toggleFavourite(cur);
        else if (r == 2002) savePresetAs(cur);
        else if (r == 2003 || r == 2004) {
            auto chooser = std::make_shared<juce::FileChooser>(r == 2003 ? "Importar preset" : "Exportar preset", AtmosProcessor::userPresetDirectory(), "*.epxatmos");
            const int flags = r == 2003 ? juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
                                        : juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting;
            chooser->launchAsync(flags, [this, chooser, r](const juce::FileChooser& fc) {
                const auto f = fc.getResult();
                if (f == juce::File()) return;
                if (r == 2003) {
                    if (!proc.loadUserPreset(f)) juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "EPINOX ATMOS", "Arquivo invalido.");
                    else {   // copia para a pasta do usuario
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
    nebula.tick();
    static int n = 0;
    ++n;
    if (modes.shown != juce::roundToInt(proc.apvts.getRawParameterValue("mode")->load())) modes.repaint();
    layers.repaint();
    curve.repaint();
    lfoView.repaint();
    if ((n % 2) == 0) motionTrace.push();
    globalGraph->refresh();
    if (layerFilterGraph && page == pageLayer) layerFilterGraph->refresh();
    updateLayerPageVisibility();
    // sincronizado: troca RATE <-> DIVISAO e TIME <-> BARS
    const bool lsync = proc.apvts.getRawParameterValue(lfoSel == 0 ? "l1_sync" : "l2_sync")->load() > 0.5f;
    lfoDiv->setEnabled(lsync);
    if (delayTimeKnob) { delayTimeKnob->dimmed = proc.param(P::dlSync)->getValue() > 0.5f; if (page == pageFx) delayTimeKnob->repaint(); }
    lfoRate->dimmed = lsync;
    const bool esync = proc.apvts.getRawParameterValue("evo_sync")->load() > 0.5f;
    evoBars->setEnabled(esync);
    evoTime->dimmed = esync;
    const bool msync = proc.apvts.getRawParameterValue("mo_sync")->load() > 0.5f;
    moBars->setEnabled(msync);
    moSpeed->dimmed = msync;
    const bool on[4] = {proc.param(P::drOn)->getValue() > 0.5f, proc.param(P::chOn)->getValue() > 0.5f, proc.param(P::dlOn)->getValue() > 0.5f,
                        proc.param(P::rvOn)->getValue() > 0.5f};
    fxDrive->dimmed = !on[0]; fxChorus->dimmed = !on[1]; fxDelay->dimmed = !on[2]; fxReverb->dimmed = !on[3];
    fxPower.setToggleState(on[0] || on[1] || on[2] || on[3], juce::dontSendNotification);
    for (auto* k : {lfoRate.get(), evoTime.get(), moSpeed.get(), fxDrive.get(), fxChorus.get(), fxDelay.get(), fxReverb.get()}) k->repaint();
    // modo de voz, A/B, preset
    const int vm = juce::roundToInt(proc.apvts.getRawParameterValue("v_mode")->load());
    vPoly.setToggleState(vm == 0, juce::dontSendNotification);
    vMono.setToggleState(vm == 1, juce::dontSendNotification);
    vLegato.setToggleState(vm == 2, juce::dontSendNotification);
    abA.setToggleState(proc.abSlot() == 0, juce::dontSendNotification);
    abB.setToggleState(proc.abSlot() == 1, juce::dontSendNotification);
    const auto pn = proc.getPresetName() + (proc.isFavourite(proc.getPresetName()) ? "  *" : "");
    if (presetName.getButtonText() != pn) presetName.setButtonText(pn);
    presetDel.setEnabled(proc.currentUserPresetPath().isNotEmpty());
    if ((n % 8) == 0) matrix.refresh();
    // medidores
    meterL = std::max(proc.vis().peakL.load(), meterL * 0.85f);
    meterR = std::max(proc.vis().peakR.load(), meterR * 0.85f);
    if (proc.vis().clipped.load()) { clipHold = 45; const_cast<atmos::VisData&>(proc.vis()).clipped.store(false); }
    if (clipHold > 0) --clipHold;
    root.repaint(juce::Rectangle<int>(1144, 730, 276, 56));
    root.repaint(juce::Rectangle<int>(376, 184, 688, 254).withTrimmedTop(230));
    if (page == pageVoice) root.repaint(juce::Rectangle<int>(376, 184, 688, 254));
}

void AtmosEditor::paint(juce::Graphics& g) { g.fillAll(kBg); }

void AtmosEditor::resized() {
    root.setBounds(0, 0, kBaseW, kBaseH);
    root.setTransform(juce::AffineTransform::scale(float(getWidth()) / float(kBaseW), float(getHeight()) / float(kBaseH)));
}

void AtmosEditor::paintRoot(juce::Graphics& g) {
    g.fillAll(kBg);
    // texturas minerais discretas nos cantos
    {
        juce::Random r(77);
        for (int corner = 0; corner < 4; ++corner) {
            const float cx = corner % 2 == 0 ? 0.0f : float(kBaseW), cy = corner < 2 ? 0.0f : float(kBaseH);
            for (int i = 0; i < 90; ++i) {
                const float a = r.nextFloat() * 1.57f + (corner % 2 ? 1.57f : 0.0f) + (corner >= 2 ? (corner % 2 ? 1.57f : -1.57f) : 0.0f);
                const float d = 20.0f + r.nextFloat() * 150.0f;
                const float x = cx + std::cos(a) * d * (corner % 2 ? -1.0f : 1.0f) * 0.0f + (corner % 2 ? -1.0f : 1.0f) * r.nextFloat() * 170.0f;
                const float y = cy + (corner < 2 ? 1.0f : -1.0f) * r.nextFloat() * (110.0f - std::fabs(x - cx) * 0.45f);
                g.setColour(juce::Colour(0xff9aa5a0).withAlpha(0.03f + r.nextFloat() * 0.05f));
                g.drawLine(x, y, x + (r.nextFloat() - 0.5f) * 26.0f, y + (r.nextFloat() - 0.5f) * 12.0f, 0.6f + r.nextFloat());
            }
        }
    }
    // ---------------- cabecalho
    {
        const float lw = 330.0f, lh = lw / brand::kLogoAspect;
        const juce::Rectangle<float> la((float(kBaseW) - lw) * 0.5f, 2.0f, lw, lh);
        if (logo.isValid()) {
            g.setOpacity(1.0f);
            g.setColour(juce::Colours::white);
            g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
            g.drawImage(logo, la, juce::RectanglePlacement::stretchToFit);
        }
        // ATMOS (letras finas, espacadas, mesma largura das letras EPINOX x 0.62) e linhas laterais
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
    drawPanel(g, {1084, 298, 336, 130}, "INFINITE MOTION");
    drawPanel(g, {1084, 436, 336, 130}, "GLOBAL FILTER");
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
    // linha entre macros e display
    g.setGradientFill(juce::ColourGradient(kNeon.withAlpha(0.0f), 520, 444, kNeon.withAlpha(0.7f), 720, 444, true));
    g.fillRect(560.0f, 443.0f, 320.0f, 1.2f);
    // camada selecionada (rotulo das abas SYNTH/NOISE)
    g.setColour(kDim);
    g.setFont(uiFont(10.5f, true, 0.15f));
    g.drawText(juce::String("LAYER ") + juce::String::charToString(juce::juce_wchar('A' + layerSel)), 648, 150, 78, 26, juce::Justification::centred);
    // medidor de saida + clip
    {
        const float lvl = juce::jlimit(0.0f, 1.0f, std::max(meterL, meterR));
        const int segs = 16;
        for (int k = 0; k < segs; ++k) {
            const float t = (float(k) + 0.5f) / float(segs);
            const float db = -48.0f + 48.0f * t;
            const bool lit = gainToDb(lvl) >= db;
            g.setColour(lit ? (db > -3.0f ? juce::Colour(0xffffd23a) : kNeon) : kTrack);
            g.fillRect(1362.0f + float(k) * 3.2f, 750.0f, 2.2f, 16.0f);
        }
        g.setColour(clipHold > 0 ? juce::Colour(0xffff4a3a) : kTrack);
        g.fillEllipse(1362.0f, 770.0f, 6.0f, 6.0f);
        g.setColour(kDim);
        g.setFont(uiFont(9.5f));
        g.drawText(proc.param(P::msVolume)->getCurrentValueAsText(), 1372, 766, 46, 14, juce::Justification::centredLeft);
    }
    // VOICE: medidores ao vivo
    if (page == pageVoice) {
        const auto b = juce::Rectangle<float>(376 + 10, 184 + 128, 668, 116);
        g.setColour(kDim);
        g.setFont(uiFont(11.0f, true, 0.1f));
        const auto& v = proc.vis();
        const int voices = v.voices.load();
        const float corr = v.correlation.load();
        g.drawText("VOZES ATIVAS", b.getX(), b.getY(), 160, 16, juce::Justification::centredLeft);
        g.setColour(kText);
        g.setFont(uiFont(22.0f, true));
        g.drawText(juce::String(voices), b.getX(), b.getY() + 16, 160, 28, juce::Justification::centredLeft);
        g.setColour(kDim);
        g.setFont(uiFont(11.0f, true, 0.1f));
        g.drawText("CORRELACAO ESTEREO", b.getX() + 180, b.getY(), 200, 16, juce::Justification::centredLeft);
        const auto cb = juce::Rectangle<float>(b.getX() + 180, b.getY() + 24, 200, 10);
        g.setColour(kTrack);
        g.fillRoundedRectangle(cb, 3.0f);
        const float cx = cb.getX() + cb.getWidth() * (0.5f + 0.5f * corr);
        g.setColour(corr < 0.0f ? juce::Colour(0xffffa03a) : kNeon);
        g.fillRect(juce::Rectangle<float>(cx - 2.0f, cb.getY() - 3.0f, 4.0f, cb.getHeight() + 6.0f));
        g.setColour(kDim);
        g.setFont(uiFont(10.0f));
        g.drawText("-1", cb.getX(), cb.getBottom() + 2, 30, 12, juce::Justification::centredLeft);
        g.drawText("+1 (mono)", cb.getRight() - 60, cb.getBottom() + 2, 60, 12, juce::Justification::centredRight);
        g.setFont(uiFont(11.0f, true, 0.1f));
        g.drawText("CPU (ESTE PLUGIN)", b.getX() + 400, b.getY(), 160, 16, juce::Justification::centredLeft);
        g.setColour(kText);
        g.setFont(uiFont(22.0f, true));
        g.drawText(juce::String(juce::roundToInt(proc.cpuLoad() * 100.0f)) + "%", b.getX() + 400, b.getY() + 16, 160, 28, juce::Justification::centredLeft);
        g.setColour(kDim);
        g.setFont(uiFont(11.0f));
        g.drawText("PICO DE SAIDA: " + juce::String(gainToDb(std::max(meterL, meterR)), 1) + " dBFS", b.getX(), b.getY() + 60, 300, 16,
                   juce::Justification::centredLeft);
    }
}
