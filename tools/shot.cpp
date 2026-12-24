// Offline harness: plays a chord into the processor, optionally writes a WAV, and saves an editor screenshot.
//   SawhengeShot --out shot.png --theme dark|light --program 1 [--wav out.wav] [--scale 1]
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <juce_audio_formats/juce_audio_formats.h>

int main(int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    juce::StringArray args(argv + 1, argc - 1);
    auto opt = [&](const char* k, const char* d) { const int i = args.indexOf(k); return i >= 0 && i + 1 < args.size() ? args[i + 1] : juce::String(d); };
    SawhengeProcessor proc;
    proc.theme = opt("--theme", "dark");
    proc.setCurrentProgram(opt("--program", "1").getIntValue());
    proc.setPlayConfigDetails(0, 2, 48000, 512);
    proc.prepareToPlay(48000, 512);
    juce::AudioBuffer<float> buf(2, 512), all(2, 0);
    const int blocks = opt("--seconds", "2").getIntValue() * 48000 / 512;
    for (int b = 0; b < blocks; ++b) {
        juce::MidiBuffer midi;
        if (b == 0) for (int n : { 45, 57, 60, 64 }) midi.addEvent(juce::MidiMessage::noteOn(1, n, (juce::uint8) 100), 0);
        proc.processBlock(buf, midi);
        all.setSize(2, all.getNumSamples() + 512, true, false, true);
        for (int c = 0; c < 2; ++c) all.copyFrom(c, all.getNumSamples() - 512, buf, c, 0, 512);
    }
    std::printf("program %d %s: peak %.3f rms %.3f\n", proc.getCurrentProgram(), proc.patchName.toRawUTF8(),
                all.getMagnitude(0, all.getNumSamples()), all.getRMSLevel(0, 0, all.getNumSamples()));
    const auto wav = opt("--wav", "");
    if (wav.isNotEmpty()) {
        juce::WavAudioFormat fmt; juce::File f(wav); f.deleteFile();
        if (auto out = f.createOutputStream())
            if (std::unique_ptr<juce::AudioFormatWriter> w { fmt.createWriterFor(out.get(), 48000, 2, 16, {}, 0) }) { out.release(); w->writeFromAudioSampleBuffer(all, 0, all.getNumSamples()); }
    }
    std::unique_ptr<juce::AudioProcessorEditor> ed(proc.createEditor());
    const float scale = opt("--scale", "1").getFloatValue();
    ed->setSize((int) (1120 * scale), (int) (760 * scale));
    auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f);
    juce::File out(opt("--out", "shot.png")); out.deleteFile();
    if (auto s = out.createOutputStream()) { juce::PNGImageFormat png; png.writeImageToStream(img, *s); }
    ed.reset();
    return 0;
}
