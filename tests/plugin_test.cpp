#include "../Source/Plugin.h"
#include <cstdio>
int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    TGProcessor p;
    p.prepareToPlay (48000, 512);
    int fails = 0;
    auto rms = [&p]
    {
        juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; double phase = 0, out = 0;
        for (int k = 0; k < 40; ++k)
        {
            for (int i = 0; i < 512; ++i, phase += 2 * tg::pi * 1000 / 48000)
                for (int c = 0; c < 2; ++c) b.setSample (c, i, 0.1f * (float) std::sin (phase));
            p.processBlock (b, m);
            out = b.getRMSLevel (0, 0, 512);
        }
        return juce::Decibels::gainToDecibels (out / (0.1 / std::sqrt (2.0)));
    };
    auto check = [&] (const char* n, bool ok) { fails += ! ok; printf ("%s %s\n", ok ? "OK " : "MAL", n); };
    check ("plano", std::abs (rms()) < 0.1);
    p.setValue ("mid", 6); check ("MID +6 dB", std::abs (rms() - 6) < 0.3);
    p.setValue ("output", -6); check ("OUTPUT -6 dB", std::abs (rms()) < 0.3);
    p.setValue ("bypass", 1); check ("bypass", std::abs (rms()) < 0.1); p.setValue ("bypass", 0);
    for (auto& n : p.factoryNames()) p.loadPreset (n);
    p.loadPreset ("Deep Bass"); check ("preset de fabrica", std::abs (p.value ("low") - 5) < 0.01f);
    check ("guardar preset", p.savePreset ("__prueba"));
    p.resetAll(); p.loadPreset ("__prueba"); check ("cargar preset", std::abs (p.value ("low") - 5) < 0.01f);
    juce::MemoryBlock state; p.getStateInformation (state);
    TGProcessor q; q.setStateInformation (state.getData(), (int) state.getSize());
    check ("estado del proyecto", q.presetName == "__prueba" && std::abs (q.value ("low") - 5) < 0.01f);
    p.deletePreset ("__prueba"); check ("eliminar preset", ! p.userNames().contains ("__prueba"));

    p.resetAll();
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    ed->setSize (1596, 812);
    juce::FileOutputStream os (juce::File ("/tmp/ui.png"));
    juce::PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds()), os);
    return fails;
}
