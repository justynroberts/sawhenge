#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
#include "Presets.h"
#include "PresetTrim.h"

juce::String sawhengeFormat(int param, float value);
juce::String sawhengeHostName(int param);

class SawhengeProcessor : public juce::AudioProcessor {
public:
    SawhengeProcessor();
    ~SawhengeProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Sawhenge"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }

    int getNumPrograms() override { return (int) sawhenge::factoryPatches().size(); }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // ---- used by the editor, message thread only
    juce::AudioProcessorValueTreeState apvts;
    sawhenge::Engine engine;
    juce::RangedAudioParameter* param(int p) const { return params[p]; }
    float value(int p) const { return raw[p]->load(); }
    juce::String patchName { "Colossus" };
    juce::String theme { "auto" }; // light, dark, auto
    // output scope for the blade view: written on the audio thread, read on the message thread
    static constexpr int kScope = 1024;
    float scope[kScope] = {};
    std::atomic<int> scopeWrite { 0 };
    static juce::File userPatchFolder();
    bool savePatch(const juce::File&);
    bool loadPatch(const juce::File&);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    std::atomic<float>* raw[sawhenge::kNumParams] = {};
    juce::RangedAudioParameter* params[sawhenge::kNumParams] = {};
    int currentProgram = 1;
    std::vector<float> tmpL, tmpR;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SawhengeProcessor)
};
