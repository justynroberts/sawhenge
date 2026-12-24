#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace sawhenge;

static juce::String withThousands(int v)
{
    juce::String s(std::abs(v)), out;
    for (int i = 0; i < s.length(); ++i) {
        if (i > 0 && (s.length() - i) % 3 == 0) out << ",";
        out << s[i];
    }
    return v < 0 ? "-" + out : out;
}

juce::String sawhengeFormat(int p, float v)
{
    const auto& d = def(p);
    if (d.kind == kChoice) {
        juce::StringArray c; c.addTokens(d.choices, "|", "");
        return c[juce::jlimit(0, c.size() - 1, juce::roundToInt(v))];
    }
    const juce::String u(d.unit);
    const bool bipolar = d.lo < 0;
    if (u == "%")  { const int n = juce::roundToInt(v * 100.0f); return (bipolar && n > 0 ? "+" : "") + juce::String(n); }
    if (u == "Hz") { if (d.hi < 100) return juce::String(v, 2) + " Hz"; return v >= 1000 ? juce::String(v / 1000.0f, 2) + " kHz" : juce::String(juce::roundToInt(v)) + " Hz"; }
    if (u == "s")  return v < 1.0f ? juce::String(juce::roundToInt(v * 1000.0f)) + " ms" : juce::String(v, 2) + " s";
    if (u == "dB") return (v > 0.05f ? "+" : "") + juce::String(v, 1) + " dB";
    if (u == "st" || u == "ct") { const int n = juce::roundToInt(v); return (bipolar && n > 0 ? "+" : "") + juce::String(n) + " " + u; }
    return withThousands(juce::roundToInt(v));
}

juce::String sawhengeHostName(int p)
{
    const char* prefix = "";
    if (p >= pF1Type && p <= pF1Lfo) prefix = "Filter 1 ";
    else if (p >= pF2Type && p <= pF2Lfo) prefix = "Filter 2 ";
    else if (p >= pAmpA && p <= pAmpR) prefix = "Amp ";
    else if (p >= pFltA && p <= pFltR) prefix = "Filter env ";
    else if (p >= pLfoRate && p <= pLfoPitch) prefix = "LFO ";
    else if (p == pRevSize || p == pRevDamp) prefix = "Reverb ";
    else if (p == pDlyFb) prefix = "Delay ";
    return juce::String(prefix) + def(p).name;
}

juce::AudioProcessorValueTreeState::ParameterLayout SawhengeProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int p = 0; p < kNumParams; ++p) {
        const auto& d = def(p);
        const juce::ParameterID id { d.id, 1 };
        if (d.kind == kChoice) {
            juce::StringArray c; c.addTokens(d.choices, "|", "");
            layout.add(std::make_unique<juce::AudioParameterChoice>(id, sawhengeHostName(p), c, (int) d.def));
        } else {
            juce::NormalisableRange<float> range(d.lo, d.hi, d.kind == kInt ? 1.0f : 0.0f, d.skew);
            auto attr = juce::AudioParameterFloatAttributes()
                .withStringFromValueFunction([p](float v, int) { return sawhengeFormat(p, v); })
                .withValueFromStringFunction([p](const juce::String& s) {
                    float v = s.retainCharacters("0123456789.-").getFloatValue();
                    const juce::String u(def(p).unit);
                    if (u == "%") v *= 0.01f;
                    if (u == "Hz" && s.containsIgnoreCase("k")) v *= 1000.0f;
                    if (u == "s" && s.containsIgnoreCase("ms")) v *= 0.001f;
                    return v;
                });
            layout.add(std::make_unique<juce::AudioParameterFloat>(id, sawhengeHostName(p), range, d.def, attr));
        }
    }
    return layout;
}

SawhengeProcessor::SawhengeProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "SAWHENGE", createLayout())
{
    for (int p = 0; p < kNumParams; ++p) {
        raw[p] = apvts.getRawParameterValue(def(p).id);
        params[p] = apvts.getParameter(def(p).id);
    }
    setCurrentProgram(1);
}

bool SawhengeProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void SawhengeProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    for (int p = 0; p < kNumParams; ++p) engine.target[p] = raw[p]->load();
    engine.prepare((float) sampleRate);
    engine.reset();
    tmpL.assign((size_t) juce::jmax(16, samplesPerBlock), 0.0f);
    tmpR = tmpL;
}

void SawhengeProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if ((int) tmpL.size() < n) { tmpL.resize((size_t) n); tmpR.resize((size_t) n); }
    for (int p = 0; p < kNumParams; ++p) engine.target[p] = raw[p]->load(std::memory_order_relaxed);
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm()) engine.bpm = (float) *bpm;

    int done = 0;
    auto renderTo = [&](int until) {
        until = juce::jlimit(done, n, until);
        if (until > done) engine.render(tmpL.data() + done, tmpR.data() + done, until - done);
        done = until;
    };
    for (const auto meta : midi) {
        renderTo(meta.samplePosition);
        const auto m = meta.getMessage();
        if (m.isNoteOn()) engine.noteOn(m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff()) engine.noteOff(m.getNoteNumber());
        else if (m.isPitchWheel()) engine.setBend((float) (m.getPitchWheelValue() - 8192) / 8192.0f);
        else if (m.isSustainPedalOn()) engine.setPedal(true);
        else if (m.isSustainPedalOff()) engine.setPedal(false);
        else if (m.isControllerOfType(1)) engine.setWheel((float) m.getControllerValue() / 127.0f);
        else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
    }
    renderTo(n);
    int sw = scopeWrite.load(std::memory_order_relaxed);
    for (int i = 0; i < n; i += 2) { scope[sw] = 0.5f * (tmpL[(size_t) i] + tmpR[(size_t) i]); sw = (sw + 1) & (kScope - 1); }
    scopeWrite.store(sw, std::memory_order_relaxed);

    if (buffer.getNumChannels() >= 2) {
        buffer.copyFrom(0, 0, tmpL.data(), n);
        buffer.copyFrom(1, 0, tmpR.data(), n);
        for (int c = 2; c < buffer.getNumChannels(); ++c) buffer.clear(c, 0, n);
    } else if (buffer.getNumChannels() == 1) {
        auto* d = buffer.getWritePointer(0);
        for (int i = 0; i < n; ++i) d[i] = 0.5f * (tmpL[(size_t) i] + tmpR[(size_t) i]);
    }
}

void SawhengeProcessor::setCurrentProgram(int index)
{
    const auto& patches = factoryPatches();
    if (index < 0 || index >= (int) patches.size()) return;
    currentProgram = index;
    float v[kNumParams];
    setDefaults(v);
    for (auto& kv : patches[(size_t) index].v) v[kv.first] = kv.second;
    v[pVolume] += patchTrimDb(index);
    for (int p = 0; p < kNumParams; ++p)
        if (!isMachineParam(p)) params[p]->setValueNotifyingHost(params[p]->convertTo0to1(v[p]));
    patchName = patches[(size_t) index].name;
}

const juce::String SawhengeProcessor::getProgramName(int index)
{
    const auto& patches = factoryPatches();
    return (index >= 0 && index < (int) patches.size()) ? juce::String(patches[(size_t) index].name) : juce::String();
}

void SawhengeProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty("patchName", patchName, nullptr);
    state.setProperty("theme", theme, nullptr);
    state.setProperty("program", currentProgram, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary(*xml, destData);
}

void SawhengeProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes)) {
        auto state = juce::ValueTree::fromXml(*xml);
        if (!state.isValid() || !state.hasType(apvts.state.getType())) return;
        patchName = state.getProperty("patchName", patchName).toString();
        theme = state.getProperty("theme", theme).toString();
        currentProgram = juce::jlimit(0, getNumPrograms() - 1, (int) state.getProperty("program", currentProgram));
        apvts.replaceState(state);
    }
}

juce::File SawhengeProcessor::userPatchFolder()
{
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Fintonlabs").getChildFile("Sawhenge Patches");
}

bool SawhengeProcessor::savePatch(const juce::File& file)
{
    auto state = apvts.copyState();
    state.setProperty("patchName", file.getFileNameWithoutExtension(), nullptr);
    if (auto xml = state.createXml()) {
        file.getParentDirectory().createDirectory();
        if (xml->writeTo(file)) { patchName = file.getFileNameWithoutExtension(); return true; }
    }
    return false;
}

bool SawhengeProcessor::loadPatch(const juce::File& file)
{
    auto xml = juce::XmlDocument::parse(file);
    if (xml == nullptr) return false;
    auto state = juce::ValueTree::fromXml(*xml);
    if (!state.isValid() || !state.hasType(apvts.state.getType())) return false;
    const float eco = raw[pEco]->load(), cores = raw[pThreads]->load(); // machine settings stay as they are
    apvts.replaceState(state);
    params[pEco]->setValueNotifyingHost(params[pEco]->convertTo0to1(eco));
    params[pThreads]->setValueNotifyingHost(params[pThreads]->convertTo0to1(cores));
    patchName = file.getFileNameWithoutExtension();
    return true;
}

juce::AudioProcessorEditor* SawhengeProcessor::createEditor() { return new SawhengeEditor(*this); }

#ifndef SAWHENGE_NO_PLUGIN_ENTRY
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SawhengeProcessor(); }
#endif
