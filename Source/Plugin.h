#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "Dsp.h"

namespace ids
{
    inline const juce::StringArray gain { "low", "lowmid", "mid", "highmid", "high" };
    inline juce::String freq (int i) { return gain[i] + "_f"; }
    inline juce::String q (int i)    { return gain[i] + "_q"; }
}

class TGProcessor : public juce::AudioProcessor
{
public:
    TGProcessor();

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "TG12412 Tone Control EQ"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter ("bypass"); }

    tg::Settings settings() const;
    float value (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }
    void setValue (const juce::String& id, float v);

    // Presets
    juce::StringArray factoryNames() const;
    juce::StringArray userNames() const;
    static juce::File presetFolder();
    void loadPreset (const juce::String&);
    bool savePreset (const juce::String&);
    void deletePreset (const juce::String&);
    void resetAll();
    juce::String presetName { "Flat (Default)" };

    // Analizador: el hilo de audio llena el bloque, la interfaz lo lee
    static constexpr int fftSize = 2048;
    std::array<float, fftSize> scope {};
    std::atomic<bool> scopeReady { false };
    std::atomic<double> rate { 44100.0 };
    bool analyzerOn = false;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    tg::Chain chain;
    juce::SmoothedValue<double> gainS[5], freqS[5], qS[5], lowS, highS, outS, mixS, satS;
    int scopePos = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TGProcessor)
};
