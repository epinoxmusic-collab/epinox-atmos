#include "PluginProcessor.h"

#include "PluginEditor.h"

using namespace atmos;

namespace {
juce::StringArray splitChoices(const char* s) { return juce::StringArray::fromTokens(juce::String(s), "|", ""); }

juce::String valueText(const ParamSpec& s, float v) {
    const juce::String u = s.unit;
    if (u == "%") {
        if (s.min < 0.0f) return (v >= 0 ? "+" : "") + juce::String(juce::roundToInt(v * 100.0f)) + "%";
        return juce::String(juce::roundToInt(v * 100.0f)) + "%";
    }
    if (u == "s") return v < 1.0f ? juce::String(juce::roundToInt(v * 1000.0f)) + " ms" : juce::String(v, v < 10.0f ? 2 : 1) + " s";
    if (u == "Hz") return v >= 1000.0f ? juce::String(v / 1000.0f, 1) + " kHz" : juce::String(v, v < 1.0f ? 3 : (v < 10.0f ? 2 : 0)) + " Hz";
    if (u == "dB") return v <= -59.9f ? "-inf dB" : juce::String(v, 1) + " dB";
    if (u == "ct") return (v >= 0 ? "+" : "") + juce::String(juce::roundToInt(v)) + " ct";
    if (u == "st") return juce::String(juce::roundToInt(v)) + " st";
    if (u == "ms") return juce::String(juce::roundToInt(v)) + " ms";
    if (u == "x") return juce::String(v, 2) + "x";
    if (s.type == PType::Int) return juce::String(juce::roundToInt(v));
    return juce::String(v, 2);
}
}  // namespace

juce::AudioProcessorValueTreeState::ParameterLayout AtmosProcessor::createLayout() {
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int i = 0; i < kNumParams; ++i) {
        const auto& s = spec(i);
        const juce::String id = paramId(i).s;
        juce::String name = s.name;
        if (i >= P::numGlobal) name = "Layer " + juce::String::charToString(juce::juce_wchar('A' + (i - P::numGlobal) / L::count)) + " " + name;
        const juce::ParameterID pid{id, 1};
        switch (s.type) {
            case PType::Float: {
                juce::NormalisableRange<float> r(s.min, s.max);
                if (s.skewCentre > s.min && s.skewCentre < s.max) r.setSkewForCentre(s.skewCentre);
                const ParamSpec sc = s;
                layout.add(std::make_unique<juce::AudioParameterFloat>(
                    pid, name, r, s.def,
                    juce::AudioParameterFloatAttributes().withLabel(s.unit).withStringFromValueFunction([sc](float v, int) { return valueText(sc, v); })));
                break;
            }
            case PType::Int: {
                const ParamSpec sc = s;
                layout.add(std::make_unique<juce::AudioParameterInt>(pid, name, int(s.min), int(s.max), int(s.def),
                                                                     juce::AudioParameterIntAttributes().withStringFromValueFunction(
                                                                         [sc](int v, int) { return valueText(sc, float(v)); })));
                break;
            }
            case PType::Bool: layout.add(std::make_unique<juce::AudioParameterBool>(pid, name, s.def > 0.5f)); break;
            case PType::Choice: layout.add(std::make_unique<juce::AudioParameterChoice>(pid, name, splitChoices(s.choices), int(s.def))); break;
        }
    }
    return layout;
}

AtmosProcessor::AtmosProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "ATMOS", createLayout()) {
    for (int i = 0; i < kNumParams; ++i) {
        const juce::String id = paramId(i).s;
        params[size_t(i)] = apvts.getParameter(id);
        raw[size_t(i)] = apvts.getRawParameterValue(id);
        jassert(params[size_t(i)] != nullptr && raw[size_t(i)] != nullptr);
    }
    midiEvents.reserve(4096);
    engine.prepare(48000.0, 512);
    loadFavourites();
    loadFactoryPreset(0);
    abState[0] = snapshotState();
    abState[1] = snapshotState();
}

AtmosProcessor::~AtmosProcessor() { stopTimer(); }

bool AtmosProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void AtmosProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    engine.prepare(sampleRate, std::max(samplesPerBlock, 32));
    engine.setEvolutionCurve(curve);
}

void AtmosProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals noDenormals;
    const auto t0 = juce::Time::getHighResolutionTicks();
    const int n = buffer.getNumSamples();
    for (int i = 0; i < kNumParams; ++i) engine.params[i] = raw[size_t(i)]->load(std::memory_order_relaxed);

    midiEvents.clear();
    for (const auto meta : midi) {
        if (midiEvents.size() >= midiEvents.capacity()) break;   // nunca aloca na thread de audio
        const auto* d = meta.data;
        if (meta.numBytes < 1 || meta.numBytes > 3) continue;
        midiEvents.push_back({juce::jlimit(0, n - 1, meta.samplePosition), d[0], meta.numBytes > 1 ? d[1] : uint8_t(0),
                              meta.numBytes > 2 ? d[2] : uint8_t(0)});
    }
    midi.clear();

    Transport tr;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition()) {
            if (auto b = pos->getBpm()) tr.bpm = *b;
            if (auto p = pos->getPpqPosition()) { tr.ppq = *p; tr.hasPpq = true; }
            tr.playing = pos->getIsPlaying();
            if (auto ts = pos->getTimeSignature()) tr.beatsPerBar = double(ts->numerator) * 4.0 / double(std::max(1, ts->denominator));
        }

    float* l = buffer.getWritePointer(0);
    float* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;
    if (r == nullptr) {
        // saida mono: processa em blocos com um canal temporario na pilha
        float tmp[256];
        int done = 0;
        int ei = 0;
        while (done < n) {
            const int m = std::min(256, n - done);
            int ej = ei;
            while (ej < int(midiEvents.size()) && midiEvents[size_t(ej)].pos < done + m) ++ej;
            for (int k = ei; k < ej; ++k) midiEvents[size_t(k)].pos -= done;
            engine.process(l + done, tmp, m, midiEvents.data() + ei, ej - ei, tr);
            for (int k = 0; k < m; ++k) l[done + k] = 0.5f * (l[done + k] + tmp[k]);
            ei = ej;
            done += m;
            tr.ppq += double(m) / getSampleRate() * tr.bpm / 60.0;
        }
        return;
    }
    engine.process(l, r, n, midiEvents.data(), int(midiEvents.size()), tr);
    for (int c = 2; c < buffer.getNumChannels(); ++c) buffer.clear(c, 0, n);
    // CPU: tempo de processamento / duracao do bloco (medido de verdade, suavizado)
    const double used = juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t0);
    const double avail = double(n) / std::max(1.0, getSampleRate());
    const float load = float(used / std::max(1.0e-9, avail));
    cpu.store(cpu.load(std::memory_order_relaxed) * 0.95f + load * 0.05f, std::memory_order_relaxed);
}

void AtmosProcessor::setParamPlain(int index, float plain) {
    auto* p = params[size_t(index)];
    const float norm = p->convertTo0to1(clampToSpec(index, plain));
    if (std::abs(p->getValue() - norm) > 1.0e-7f) p->setValueNotifyingHost(norm);
}

void AtmosProcessor::setCurve(const EvoCurveData& c) {
    curve = c;
    curve.sanitize();
    engine.setEvolutionCurve(curve);
}

const juce::String AtmosProcessor::getProgramName(int index) {
    return index >= 0 && index < kNumFactoryPresets ? juce::String(kFactoryPresets[index].name) : juce::String();
}

// ------------------------------------------------------------------ estado
void AtmosProcessor::writeCurve(juce::ValueTree& st) const {
    juce::ValueTree c("EVOCURVE");
    for (int i = 0; i < curve.n; ++i) {
        juce::ValueTree p("PT");
        p.setProperty("x", curve.pts[size_t(i)].x, nullptr);
        p.setProperty("y", curve.pts[size_t(i)].y, nullptr);
        p.setProperty("t", curve.pts[size_t(i)].tension, nullptr);
        c.appendChild(p, nullptr);
    }
    st.appendChild(c, nullptr);
}

void AtmosProcessor::readCurve(const juce::ValueTree& st) {
    const auto c = st.getChildWithName("EVOCURVE");
    if (!c.isValid() || c.getNumChildren() < 2) return;
    EvoCurveData cd;
    cd.n = std::min(c.getNumChildren(), EvoCurveData::kMax);
    for (int i = 0; i < cd.n; ++i) {
        const auto p = c.getChild(i);
        cd.pts[size_t(i)] = {float(p.getProperty("x")), float(p.getProperty("y")), float(p.getProperty("t"))};
    }
    setCurve(cd);
}

juce::ValueTree AtmosProcessor::snapshotState() {
    auto st = apvts.copyState();
    for (int i = st.getNumChildren(); --i >= 0;)
        if (!st.getChild(i).hasType("PARAM")) st.removeChild(i, nullptr);
    writeCurve(st);
    st.setProperty("presetName", presetName, nullptr);
    return st;
}

void AtmosProcessor::applyState(const juce::ValueTree& st, bool smooth) {
    std::array<float, kNumParams> target{};
    // valores nao listados voltam ao padrao (projeto antigo abre com os padroes das novidades)
    ParamValues def;
    for (int i = 0; i < kNumParams; ++i) target[size_t(i)] = def[i];
    for (int c = 0; c < st.getNumChildren(); ++c) {
        const auto ch = st.getChild(c);
        if (!ch.hasType("PARAM")) continue;
        const int idx = findParam(ch.getProperty("id").toString().toStdString());
        if (idx >= 0) target[size_t(idx)] = clampToSpec(idx, float(ch.getProperty("value")));
    }
    readCurve(st);
    if (st.hasProperty("presetName")) presetName = st.getProperty("presetName").toString();
    if (!smooth) {
        stopTimer();
        morphSteps = 0;
        for (int i = 0; i < kNumParams; ++i) setParamPlain(i, target[size_t(i)]);
        return;
    }
    for (int i = 0; i < kNumParams; ++i) {
        morphFrom[size_t(i)] = params[size_t(i)]->convertFrom0to1(params[size_t(i)]->getValue());
        morphTo[size_t(i)] = target[size_t(i)];
    }
    morphStep = 0;
    morphSteps = 9;   // ~300 ms a 30 Hz
    startTimerHz(30);
}

void AtmosProcessor::timerCallback() { abTransitionStep(); }

bool AtmosProcessor::abTransitionStep() {
    if (morphSteps <= 0) { stopTimer(); return false; }
    ++morphStep;
    const float t = float(morphStep) / float(morphSteps);
    for (int i = 0; i < kNumParams; ++i) {
        const auto& s = spec(i);
        float v;
        if (s.type == PType::Float) v = morphFrom[size_t(i)] + (morphTo[size_t(i)] - morphFrom[size_t(i)]) * t;
        else v = t >= 0.5f ? morphTo[size_t(i)] : morphFrom[size_t(i)];   // escolhas trocam no meio da transicao
        setParamPlain(i, v);
    }
    if (morphStep >= morphSteps) { morphSteps = 0; stopTimer(); }
    return morphSteps > 0;
}

void AtmosProcessor::getStateInformation(juce::MemoryBlock& destData) {
    auto st = snapshotState();
    st.setProperty("pluginVersion", JucePlugin_VersionString, nullptr);
    st.setProperty("visQuality", visQuality, nullptr);
    st.setProperty("abActive", activeAB, nullptr);
    st.setProperty("userPreset", userPresetPath, nullptr);
    st.setProperty("factory", currentFactory, nullptr);
    juce::ValueTree other("AB_OTHER");
    other.appendChild(abState[size_t(1 - activeAB)].createCopy(), nullptr);
    st.appendChild(other, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary(*xml, destData);
}

void AtmosProcessor::setStateInformation(const void* data, int sizeInBytes) {
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (!xml) return;
    const auto st = juce::ValueTree::fromXml(*xml);
    if (!st.hasType(apvts.state.getType())) return;
    applyState(st, false);
    visQuality = juce::jlimit(0, 2, int(st.getProperty("visQuality", 2)));
    activeAB = juce::jlimit(0, 1, int(st.getProperty("abActive", 0)));
    userPresetPath = st.getProperty("userPreset", "").toString();
    currentFactory = juce::jlimit(0, kNumFactoryPresets - 1, int(st.getProperty("factory", 0)));
    abState[size_t(activeAB)] = snapshotState();
    const auto other = st.getChildWithName("AB_OTHER");
    abState[size_t(1 - activeAB)] = other.isValid() && other.getNumChildren() > 0 ? other.getChild(0).createCopy() : snapshotState();
}

// ------------------------------------------------------------------ presets
void AtmosProcessor::loadFactoryPreset(int index) {
    if (index < 0 || index >= kNumFactoryPresets) return;
    ParamValues pv;
    EvoCurveData c;
    applyFactoryPreset(index, pv, c);
    stopTimer();
    morphSteps = 0;
    for (int i = 0; i < kNumParams; ++i) setParamPlain(i, pv[i]);
    setCurve(c);
    presetName = kFactoryPresets[index].name;
    currentFactory = index;
    userPresetPath.clear();
}

juce::File AtmosProcessor::userPresetDirectory() {
    auto base = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
#if JUCE_MAC
    base = base.getChildFile("Application Support");
#endif
    return base.getChildFile("EPINOX MUSIC").getChildFile("ATMOS").getChildFile("Presets");
}

juce::Array<juce::File> AtmosProcessor::userPresetFiles() const {
    auto files = userPresetDirectory().findChildFiles(juce::File::findFiles, false, "*.epxatmos");
    files.sort();
    return files;
}

bool AtmosProcessor::exportPreset(const juce::File& f) {
    auto st = snapshotState();
    juce::ValueTree root("EPINOX_ATMOS_PRESET");
    root.setProperty("version", 1, nullptr);
    root.setProperty("name", f.getFileNameWithoutExtension(), nullptr);
    root.appendChild(st, nullptr);
    if (auto xml = root.createXml()) return xml->writeTo(f);
    return false;
}

bool AtmosProcessor::saveUserPreset(const juce::String& name, juce::String& error) {
    const auto clean = juce::File::createLegalFileName(name.trim());
    if (clean.isEmpty()) { error = "Nome vazio"; return false; }
    const auto dir = userPresetDirectory();
    if (!dir.createDirectory()) { error = "Nao foi possivel criar " + dir.getFullPathName(); return false; }
    const auto f = dir.getChildFile(clean + ".epxatmos");
    presetName = clean;
    if (!exportPreset(f)) { error = "Nao foi possivel gravar " + f.getFullPathName(); return false; }
    userPresetPath = f.getFullPathName();
    return true;
}

bool AtmosProcessor::loadUserPreset(const juce::File& f) {
    std::unique_ptr<juce::XmlElement> xml(juce::XmlDocument::parse(f));
    if (!xml || !xml->hasTagName("EPINOX_ATMOS_PRESET")) return false;
    const auto root = juce::ValueTree::fromXml(*xml);
    const auto st = root.getChildWithName(apvts.state.getType());
    if (!st.isValid()) return false;
    applyState(st, false);
    presetName = f.getFileNameWithoutExtension();
    userPresetPath = f.getFullPathName();
    return true;
}

bool AtmosProcessor::deleteUserPreset(const juce::File& f) {
    if (!f.existsAsFile() || !f.isAChildOf(userPresetDirectory())) return false;
    const bool ok = f.deleteFile();
    if (ok && f.getFullPathName() == userPresetPath) userPresetPath.clear();
    return ok;
}

void AtmosProcessor::stepPreset(int delta) {
    const auto users = userPresetFiles();
    const int total = kNumFactoryPresets + users.size();
    int cur = currentFactory;
    if (userPresetPath.isNotEmpty())
        for (int i = 0; i < users.size(); ++i) if (users[i].getFullPathName() == userPresetPath) cur = kNumFactoryPresets + i;
    const int next = ((cur + delta) % total + total) % total;
    if (next < kNumFactoryPresets) loadFactoryPreset(next);
    else loadUserPreset(users[next - kNumFactoryPresets]);
}

void AtmosProcessor::loadFavourites() {
    const auto f = userPresetDirectory().getParentDirectory().getChildFile("favourites.txt");
    favs.clear();
    if (f.existsAsFile()) favs.addLines(f.loadFileAsString());
    favs.removeEmptyStrings();
}
void AtmosProcessor::saveFavourites() const {
    const auto f = userPresetDirectory().getParentDirectory().getChildFile("favourites.txt");
    f.getParentDirectory().createDirectory();
    f.replaceWithText(favs.joinIntoString("\n"));
}
bool AtmosProcessor::isFavourite(const juce::String& name) const { return favs.contains(name); }
void AtmosProcessor::toggleFavourite(const juce::String& name) {
    if (favs.contains(name)) favs.removeString(name);
    else favs.add(name);
    saveFavourites();
}

// ------------------------------------------------------------------ A/B
void AtmosProcessor::switchAB(int slot) {
    slot = juce::jlimit(0, 1, slot);
    if (slot == activeAB) return;
    abState[size_t(activeAB)] = snapshotState();
    activeAB = slot;
    applyState(abState[size_t(slot)], true);
}
void AtmosProcessor::copyAB(int from, int to) {
    from = juce::jlimit(0, 1, from);
    to = juce::jlimit(0, 1, to);
    if (from == to) return;
    if (from == activeAB) abState[size_t(from)] = snapshotState();
    abState[size_t(to)] = abState[size_t(from)].createCopy();
    if (to == activeAB) applyState(abState[size_t(to)], true);
}
void AtmosProcessor::resetAB() {
    abState[size_t(1 - activeAB)] = snapshotState();
}

juce::AudioProcessorEditor* AtmosProcessor::createEditor() { return new AtmosEditor(*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AtmosProcessor(); }
