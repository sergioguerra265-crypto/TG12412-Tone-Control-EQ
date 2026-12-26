#pragma once
#include "Plugin.h"

// Todo se dibuja en las coordenadas de la imagen de referencia y luego se escala.
class Look : public juce::LookAndFeel_V4
{
public:
    Look();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return juce::Font (juce::FontOptions (27.0f)); }
    void positionComboBoxText (juce::ComboBox& c, juce::Label& l) override
    { l.setBounds (6, 1, c.getWidth() - 50, c.getHeight() - 2); l.setFont (getComboBoxFont (c)); }
};

class Graph : public juce::Component
{
public:
    explicit Graph (TGProcessor& p) : proc (p) { spectrum.fill (-100.0f); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void updateSpectrum();

private:
    int hit (juce::Point<float>) const;
    juce::Point<float> node (int, const tg::Settings&) const;
    juce::StringArray paramsFor (int) const;
    TGProcessor& proc;
    int dragging = -1;
    juce::dsp::FFT fft { 11 };
    juce::dsp::WindowingFunction<float> window { TGProcessor::fftSize, juce::dsp::WindowingFunction<float>::hann, false };
    std::array<float, TGProcessor::fftSize * 2> data {};
    std::array<float, TGProcessor::fftSize / 2> spectrum {};
};

class Panel : public juce::Component, private juce::Timer
{
public:
    explicit Panel (TGProcessor&);
    ~Panel() override { setLookAndFeel (nullptr); }
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;
    void refreshPresets();
    void step (int);
    void askSave();
    void askDelete();

    TGProcessor& proc;
    Look look;
    Graph graph;
    juce::Slider knobs[6];
    juce::TextButton prev { "prev" }, next { "next" }, save { "save" }, trash { "trash" }, power { "power" },
                     analyzer { "Analyzer" }, reset { "Reset" };
    juce::ComboBox presets, mode, slope;
    std::unique_ptr<juce::AlertWindow> dialog;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> knobLinks[6];
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeLink, slopeLink;
    juce::StringArray names;
};

class TGEditor : public juce::AudioProcessorEditor
{
public:
    explicit TGEditor (TGProcessor&);
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::black); }

private:
    Panel panel;
};
