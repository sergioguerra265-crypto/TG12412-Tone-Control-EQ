#include "Plugin.h"

using APF = juce::AudioParameterFloat;

juce::AudioProcessorValueTreeState::ParameterLayout TGProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    const juce::StringArray names { "Low", "Low Mid", "Mid", "High Mid", "High" };
    const tg::Settings d;
    auto freqRange = [] (float a, float b) { juce::NormalisableRange<float> r (a, b); r.setSkewForCentre (std::sqrt (a * b)); return r; };
    auto add = [&l] (const juce::String& id, const juce::String& name, juce::NormalisableRange<float> r, float def)
    { l.add (std::make_unique<APF> (juce::ParameterID { id, 1 }, name, r, def)); };

    for (int i = 0; i < 5; ++i)
    {
        add (ids::gain[i], names[i] + " Gain", { -12.0f, 12.0f, 0.1f }, 0.0f);
        add (ids::freq (i), names[i] + " Freq", freqRange (20.0f, 20000.0f), (float) d.freq[i]);
        add (ids::q (i), names[i] + " Q", { 0.2f, 8.0f, 0.01f, 0.5f }, (float) d.q[i]);
    }
    add ("output", "Output", { -12.0f, 12.0f, 0.1f }, 0.0f);
    add ("lowcut", "Low Cut", freqRange (20.0f, 1000.0f), 20.0f);
    add ("highcut", "High Cut", freqRange (1000.0f, 20000.0f), 20000.0f);
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "mode", 1 }, "EQ Mode", juce::StringArray { "Analog", "Digital" }, 0));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "slope", 1 }, "Slope",
           juce::StringArray { "6 dB/Oct", "12 dB/Oct", "18 dB/Oct", "24 dB/Oct" }, 3));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bypass", 1 }, "Bypass", false));
    return l;
}

TGProcessor::TGProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TG12412", layout()) {}

bool TGProcessor::isBusesLayoutSupported (const BusesLayout& b) const
{
    const auto out = b.getMainOutputChannelSet();
    return out == b.getMainInputChannelSet()
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

tg::Settings TGProcessor::settings() const
{
    tg::Settings s;
    for (int i = 0; i < 5; ++i) { s.gain[i] = value (ids::gain[i]); s.freq[i] = value (ids::freq (i)); s.q[i] = value (ids::q (i)); }
    s.lowCut = value ("lowcut"); s.highCut = value ("highcut");
    s.slope = (int) value ("slope"); s.analog = value ("mode") < 0.5f;
    return s;
}

void TGProcessor::prepareToPlay (double sr, int)
{
    rate = sr;
    const auto s = settings();
    auto init = [sr] (juce::SmoothedValue<double>& v, double x) { v.reset (sr, 0.03); v.setCurrentAndTargetValue (x); };
    for (int i = 0; i < 5; ++i) { init (gainS[i], s.gain[i]); init (freqS[i], s.freq[i]); init (qS[i], s.q[i]); }
    init (lowS, s.lowCut); init (highS, s.highCut);
    init (outS, juce::Decibels::decibelsToGain ((double) value ("output")));
    init (mixS, value ("bypass") > 0.5f ? 0.0 : 1.0);
    init (satS, s.analog ? 1.0 : 0.0);
    chain = {};
    chain.update (sr, s);
}

void TGProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const double sr = rate.load();
    const int channels = juce::jmin (2, buffer.getNumChannels()), total = buffer.getNumSamples();
    const auto target = settings();

    for (int i = 0; i < 5; ++i) { gainS[i].setTargetValue (target.gain[i]); freqS[i].setTargetValue (target.freq[i]); qS[i].setTargetValue (target.q[i]); }
    lowS.setTargetValue (target.lowCut); highS.setTargetValue (target.highCut);
    outS.setTargetValue (juce::Decibels::decibelsToGain ((double) value ("output")));
    mixS.setTargetValue (value ("bypass") > 0.5f ? 0.0 : 1.0);
    satS.setTargetValue (target.analog ? 1.0 : 0.0);

    // Coeficientes cada 32 muestras: cambios suaves, sin clics
    for (int start = 0; start < total; start += 32)
    {
        const int n = juce::jmin (32, total - start);
        auto s = target;
        for (int i = 0; i < 5; ++i) { s.gain[i] = gainS[i].skip (n); s.freq[i] = freqS[i].skip (n); s.q[i] = qS[i].skip (n); }
        s.lowCut = lowS.skip (n); s.highCut = highS.skip (n);
        chain.update (sr, s);

        for (int j = start; j < start + n; ++j)
        {
            const double g = outS.getNextValue(), mix = mixS.getNextValue(), sat = satS.getNextValue();
            float mono = 0;
            for (int ch = 0; ch < channels; ++ch)
            {
                const double dry = buffer.getSample (ch, j);
                double wet = chain.process (dry, ch);
                wet += sat * (std::tanh (0.3 * wet) / 0.3 - wet);   // saturación suave (Analog)
                const float out = (float) (dry + mix * (wet * g - dry));
                buffer.setSample (ch, j, out);
                mono += out / (float) channels;
            }
            if (! scopeReady.load (std::memory_order_acquire))
            {
                scope[(size_t) scopePos] = mono;
                if (++scopePos == fftSize) { scopePos = 0; scopeReady.store (true, std::memory_order_release); }
            }
        }
    }
}

void TGProcessor::setValue (const juce::String& id, float v)
{
    if (auto* p = apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (v));
        p->endChangeGesture();
    }
}

void TGProcessor::resetAll()
{
    for (auto* p : getParameters())
        if (p != getBypassParameter()) p->setValueNotifyingHost (p->getDefaultValue());
    presetName = "Flat (Default)";
}

namespace
{
    // nombre, ganancias (Low, LowMid, Mid, HighMid, High), corte grave, analog
    struct Factory { const char* name; float g[5]; float lowCut; bool analog; };
    const Factory factory[] {
        { "Flat (Default)",  {  0,    0,    0,    0,    0   },  20, true  },
        { "Warm Vocal",      {  1,    2,    0,   -1,    0.5f},  80, true  },
        { "Bright Vocal",    { -2,   -1.5f, 0.5f, 3,    3.5f},  90, true  },
        { "Smooth Vocal",    {  0,    0.5f,-1,   -2.5f, 1.5f},  80, true  },
        { "Deep Bass",       {  5,   -1,   -1,    0,    0   },  30, true  },
        { "Punchy Bass",     {  3,   -3,    1,    2,    0   },  35, true  },
        { "Clean Mix",       {  0,   -2,   -0.5f, 1,    1   },  30, false },
        { "Analog Warmth",   {  2,    1,    0,   -0.5f,-1   },  20, true  },
        { "Vintage Tone",    {  1.5f, 1,    2,   -1,   -3   },  40, true  },
        { "Air & Clarity",   {  0,   -1,    0,    1.5f, 4   },  20, false },
        { "Radio Voice",     { -6,   -2,    3,    4,   -4   }, 250, true  },
        { "Mastering Clean", {  0.8f,-0.8f, 0,    0.5f, 1   },  25, false },
    };
}

juce::StringArray TGProcessor::factoryNames() const { juce::StringArray a; for (auto& f : factory) a.add (f.name); return a; }

juce::File TGProcessor::presetFolder()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("TG12412").getChildFile ("Presets");
}

juce::StringArray TGProcessor::userNames() const
{
    juce::StringArray a;
    for (auto& f : presetFolder().findChildFiles (juce::File::findFiles, false, "*.xml")) a.add (f.getFileNameWithoutExtension());
    a.sortNatural();
    return a;
}

void TGProcessor::loadPreset (const juce::String& name)
{
    for (auto& f : factory)
        if (name == f.name)
        {
            resetAll();
            for (int i = 0; i < 5; ++i) setValue (ids::gain[i], f.g[i]);
            setValue ("lowcut", f.lowCut);
            setValue ("mode", f.analog ? 0.0f : 1.0f);
            presetName = name;
            return;
        }

    if (auto xml = juce::parseXML (presetFolder().getChildFile (name + ".xml")))
    {
        for (auto* e : xml->getChildIterator())
            if (e->getStringAttribute ("id") != "bypass")
                setValue (e->getStringAttribute ("id"), (float) e->getDoubleAttribute ("value"));
        presetName = name;
    }
}

bool TGProcessor::savePreset (const juce::String& raw)
{
    const auto name = juce::File::createLegalFileName (raw).trim();
    if (name.isEmpty() || factoryNames().contains (name, true) || presetFolder().createDirectory().failed()) return false;
    auto xml = apvts.copyState().createXml();
    if (xml == nullptr || ! xml->writeTo (presetFolder().getChildFile (name + ".xml"))) return false;
    presetName = name;
    return true;
}

void TGProcessor::deletePreset (const juce::String& name)
{
    if (userNames().contains (name)) { presetFolder().getChildFile (name + ".xml").deleteFile(); presetName = "Flat (Default)"; }
}

void TGProcessor::getStateInformation (juce::MemoryBlock& data)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", presetName, nullptr);
    state.setProperty ("analyzer", analyzerOn, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, data);
}

void TGProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto state = juce::ValueTree::fromXml (*xml);
            presetName = state.getProperty ("preset", "Flat (Default)").toString();
            analyzerOn = state.getProperty ("analyzer", false);
            apvts.replaceState (state);
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TGProcessor(); }
