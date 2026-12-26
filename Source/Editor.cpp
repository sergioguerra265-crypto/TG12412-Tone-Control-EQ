#include "Editor.h"

namespace
{
    constexpr int W = 1596, H = 812, ox = 53, oy = 62;   // recorte del panel en la referencia
    const juce::Colour green (0xff22ee55), dark (0xff18191a), text (0xffe6e6e6);
    juce::Font font (float h, int style = juce::Font::plain) { return juce::Font (juce::FontOptions (h, style)); }
    juce::Rectangle<int> at (int x, int y, int w, int h) { return { x - ox, y - oy, w, h }; }

    // Ejes de la pantalla (posiciones medidas en la imagen)
    const float fx[] { 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000, 30000 };
    const float px[] { 171, 357, 496, 643, 800, 938, 1083, 1234, 1381, 1527, 1617 };
    float xFor (float f)
    {
        int i = 0; while (i < 9 && f > fx[i + 1]) ++i;
        return px[i] + (px[i + 1] - px[i]) * std::log (f / fx[i]) / std::log (fx[i + 1] / fx[i]);
    }
    float fFor (float x)
    {
        int i = 0; while (i < 9 && x > px[i + 1]) ++i;
        return fx[i] * std::pow (fx[i + 1] / fx[i], (x - px[i]) / (px[i + 1] - px[i]));
    }
    float yFor (float dB) { return 370.5f - dB * 148.0f / 12.0f; }
}

Look::Look()
{
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::PopupMenu::backgroundColourId, dark);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, green.darker (0.6f));
}

void Look::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&)
{
    const juce::Point<float> c ((float) x + (float) w * 0.5f, (float) y + (float) h * 0.5f);
    auto circle = [&c] (float r) { return juce::Rectangle<float> (r * 2, r * 2).withCentre (c); };

    g.setColour (juce::Colour (0xffbbbbbb));
    for (int i = 0; i <= 10; ++i)
    {
        const float a = start + (end - start) * (float) i / 10.0f;
        g.drawLine ({ c.getPointOnCircumference (61, a), c.getPointOnCircumference (71, a) }, 3.0f);
    }
    g.setColour (juce::Colour (0xff111111));
    g.fillEllipse (circle (56));

    juce::Path arc;
    arc.addCentredArc (c.x, c.y, 50, 50, 0, start, start + (end - start) * pos, true);
    g.setColour (green);
    g.strokePath (arc, juce::PathStrokeType (9.0f));

    g.setGradientFill ({ juce::Colour (0xff5c5e60), c.x, c.y - 42, juce::Colour (0xff2b2c2e), c.x, c.y + 42, false });
    g.fillEllipse (circle (42));
    g.setColour (text);
    const float a = start + (end - start) * pos;
    g.drawLine ({ c.getPointOnCircumference (8, a), c.getPointOnCircumference (41, a) }, 5.0f);
}

void Look::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.5f);
    g.setColour (down ? juce::Colour (0xff0c0c0c) : over ? juce::Colour (0xff292a2c) : dark);
    g.fillRoundedRectangle (r, 9.0f);
    const bool lit = b.getName() == "Analyzer" && b.getToggleState();
    g.setColour (lit ? green : juce::Colour (0xff626466));
    g.drawRoundedRectangle (r, 9.0f, 2.0f);
}

void Look::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    const auto id = b.getButtonText();
    const float cx = (float) b.getWidth() / 2, cy = (float) b.getHeight() / 2;
    juce::Path p;
    g.setColour (text);

    if (id == "prev") { p.addTriangle (cx - 13, cy, cx + 11, cy - 14, cx + 11, cy + 14); g.fillPath (p); }
    else if (id == "next") { p.addTriangle (cx + 13, cy, cx - 11, cy - 14, cx - 11, cy + 14); g.fillPath (p); }
    else if (id == "save")
    {
        g.drawRoundedRectangle (cx - 16, cy - 16, 32, 32, 3, 3.5f);
        g.fillRect (cx - 8, cy - 16, 17.0f, 11.0f);
        g.fillRect (cx - 10, cy + 3, 20.0f, 12.0f);
    }
    else if (id == "trash")
    {
        g.fillRect (cx - 15, cy - 13, 30.0f, 4.0f);
        g.fillRect (cx - 6, cy - 18, 12.0f, 5.0f);
        g.drawRect (cx - 11, cy - 7, 22.0f, 24.0f, 3.0f);
        g.fillRect (cx - 4, cy - 2, 2.5f, 14.0f);
        g.fillRect (cx + 2, cy - 2, 2.5f, 14.0f);
    }
    else if (id == "power")
    {
        g.setColour (b.getToggleState() ? green : juce::Colour (0xff666666));
        p.addCentredArc (cx, cy + 2, 20, 20, 0, 0.65f, juce::MathConstants<float>::twoPi - 0.65f, true);
        g.strokePath (p, juce::PathStrokeType (5.5f));
        g.fillRoundedRectangle (cx - 3, cy - 24, 6, 25, 3);
    }
    else
    {
        g.setFont (font (27));
        if (id == "Analyzer")
        {
            g.setColour (b.getToggleState() ? green : text);
            g.fillRect (26, 27, 8, 15); g.fillRect (38, 14, 8, 28); g.fillRect (50, 22, 8, 20);
        }
        else
        {
            p.addCentredArc (55, cy, 14, 14, 0, -0.8f, 4.3f, true);
            g.strokePath (p, juce::PathStrokeType (3.5f));
            juce::Path head; head.addTriangle (38, cy - 15, 52, cy - 17, 45, cy - 4); g.fillPath (head);
        }
        g.drawText (id, b.getLocalBounds().withTrimmedLeft (60), juce::Justification::centred);
    }
}

void Look::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    juce::Rectangle<float> r (1.5f, 1.5f, (float) w - 3, (float) h - 3);
    g.setColour (dark); g.fillRoundedRectangle (r, 9);
    g.setColour (juce::Colour (0xff626466)); g.drawRoundedRectangle (r, 9, 2);
    juce::Path p; const float x = (float) w - 24, y = (float) h / 2;
    p.addTriangle (x - 10, y - 6, x + 10, y - 6, x, y + 9);
    g.setColour (text); g.fillPath (p);
}

//==============================================================================
// Puntos: 0 = corte grave, 1..5 = bandas, 6 = corte agudo
juce::Point<float> Graph::node (int i, const tg::Settings& s) const
{
    if (i == 0) return { xFor ((float) s.lowCut), yFor (0) };
    if (i == 6) return { xFor ((float) s.highCut), yFor (0) };
    return { xFor ((float) s.freq[i - 1]), yFor ((float) s.gain[i - 1]) };
}

juce::StringArray Graph::paramsFor (int i) const
{
    if (i == 0) return { "lowcut" };
    if (i == 6) return { "highcut" };
    return { ids::freq (i - 1), ids::gain[i - 1] };
}

int Graph::hit (juce::Point<float> local) const
{
    const auto p = local + getPosition().toFloat() + juce::Point<float> (ox, oy);
    const auto s = proc.settings();
    for (int i = 0; i < 7; ++i)
        if (node (i, s).getDistanceFrom (p) < 22.0f) return i;
    return -1;
}

void Graph::mouseDown (const juce::MouseEvent& e)
{
    dragging = hit (e.position);
    if (dragging >= 0) for (auto& id : paramsFor (dragging)) proc.apvts.getParameter (id)->beginChangeGesture();
}

void Graph::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging < 0) return;
    const auto p = e.position + getPosition().toFloat() + juce::Point<float> (ox, oy);
    auto set = [this] (const juce::String& id, float v)
    { auto* q = proc.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (q->getNormalisableRange().getRange().clipValue (v))); };

    const float f = fFor (juce::jlimit (px[0], px[9], p.x));
    const auto list = paramsFor (dragging);
    set (list[0], f);
    if (list.size() > 1) set (list[1], (370.5f - p.y) * 12.0f / 148.0f);
}

void Graph::mouseUp (const juce::MouseEvent&)
{
    if (dragging >= 0) for (auto& id : paramsFor (dragging)) proc.apvts.getParameter (id)->endChangeGesture();
    dragging = -1;
}

void Graph::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int i = hit (e.position);
    if (i < 0) return;
    for (auto& id : paramsFor (i))
    {
        auto* p = proc.apvts.getParameter (id);
        p->setValueNotifyingHost (p->getDefaultValue());
    }
}

void Graph::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const int i = hit (e.position);
    if (i >= 1 && i <= 5)
        proc.setValue (ids::q (i - 1), juce::jlimit (0.2f, 8.0f, proc.value (ids::q (i - 1)) * std::pow (2.0f, w.deltaY)));
}

void Graph::updateSpectrum()
{
    for (auto& v : spectrum) v = juce::jmax (-100.0f, v - 3.0f);    // caída suave
    if (! proc.scopeReady.load (std::memory_order_acquire)) return;
    data.fill (0);
    std::copy (proc.scope.begin(), proc.scope.end(), data.begin());
    proc.scopeReady.store (false, std::memory_order_release);
    window.multiplyWithWindowingTable (data.data(), TGProcessor::fftSize);
    fft.performFrequencyOnlyForwardTransform (data.data());
    for (size_t i = 0; i < spectrum.size(); ++i)
        spectrum[i] = juce::jmax (spectrum[i], juce::Decibels::gainToDecibels (data[i] * 4.0f / TGProcessor::fftSize, -100.0f));
}

void Graph::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::translation ((float) -(getX() + ox), (float) -(getY() + oy)));

    g.setColour (juce::Colour (0xff121314));
    g.fillRoundedRectangle (75, 201, 1552, 375, 12);

    g.setColour (juce::Colour (0xff3a3c3e));
    for (float x : { 261.f, 314.f, 357.f, 393.f, 422.f, 450.f, 474.f, 496.f, 643.f, 751.f, 796.f, 835.f, 862.f, 892.f,
                     916.f, 925.f, 938.f, 1083.f, 1192.f, 1234.f, 1273.f, 1303.f, 1333.f, 1358.f, 1381.f, 1527.f, 1617.f })
        g.fillRect (x, 222.0f, 1.5f, 297.0f);
    for (float dB : { 12.f, 6.f, 0.f, -6.f, -12.f }) g.fillRect (170.0f, yFor (dB), 1447.0f, 1.5f);
    g.setColour (juce::Colour (0xff999999));
    g.fillRect (170.0f, 222.0f, 2.5f, 297.0f);

    g.setColour (text);
    g.setFont (font (26, juce::Font::bold));
    const char* dbs[] { "+12", "+6", "0 dB", "-6", "-12" };
    const float dy[] { 236, 305, 374, 443, 512 };
    for (int i = 0; i < 5; ++i) g.drawText (dbs[i], 84, (int) dy[i] - 16, 74, 32, juce::Justification::centred);
    const char* hz[] { "20", "50", "100", "200", "500", "1k", "2k", "5k", "10k", "20k" };
    for (int i = 0; i < 10; ++i) g.drawText (hz[i], (int) px[i] - 40, 534, 80, 32, juce::Justification::centred);

    juce::Graphics::ScopedSaveState state (g);
    g.reduceClipRegion (150, 210, 1470, 320);
    const double sr = proc.rate.load();

    if (proc.analyzerOn)
    {
        juce::Path p; p.startNewSubPath (171, 519);
        for (float x = 171; x <= 1527; x += 3)
        {
            const auto bin = (size_t) juce::jlimit (1, (int) spectrum.size() - 1, juce::roundToInt (fFor (x) * TGProcessor::fftSize / (float) sr));
            p.lineTo (x, juce::jmap (juce::jlimit (-90.0f, 0.0f, spectrum[bin]), -90.0f, 0.0f, 519.0f, 222.0f));
        }
        p.lineTo (1527, 519); p.closeSubPath();
        g.setColour (green.withAlpha (0.18f)); g.fillPath (p);
    }

    const auto s = proc.settings();
    tg::Chain chain; chain.update (sr, s);
    const bool on = proc.value ("bypass") < 0.5f;
    juce::Path curve;
    for (float x = 171; x <= 1617; x += 2)
    {
        const double f = juce::jmin ((double) fFor (x), sr * 0.49);
        const float y = yFor ((float) juce::Decibels::gainToDecibels (chain.magnitude (f, sr), -60.0));
        if (x == 171) curve.startNewSubPath (x, y); else curve.lineTo (x, y);
    }
    g.setColour (on ? green : juce::Colour (0xff777777));
    g.strokePath (curve, juce::PathStrokeType (4.5f));
    for (int i = 0; i < 7; ++i)
    {
        const auto n = node (i, s);
        g.fillEllipse (n.x - 12, n.y - 12, 24, 24);
    }
}

//==============================================================================
Panel::Panel (TGProcessor& p) : proc (p), graph (p)
{
    setLookAndFeel (&look);
    setSize (W, H);
    graph.setBounds (at (75, 201, 1552, 375));
    addAndMakeVisible (graph);

    const int cx[] { 205, 474, 731, 990, 1243, 1511 };
    for (int i = 0; i < 6; ++i)
    {
        auto& k = knobs[i];
        const auto id = i < 5 ? ids::gain[i] : juce::String ("output");
        k.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        k.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        k.setBounds (at (cx[i] - 72, 583, 144, 144));
        addAndMakeVisible (k);
        knobLinks[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k);
        k.setDoubleClickReturnValue (true, 0.0);
    }

    auto place = [this] (juce::Component& c, juce::Rectangle<int> r) { c.setBounds (r); addAndMakeVisible (c); };
    place (presets, at (825, 99, 310, 60));
    place (prev, at (1159, 99, 66, 60));
    place (next, at (1227, 99, 66, 60));
    place (save, at (1327, 93, 80, 70));
    place (trash, at (1432, 93, 80, 70));
    place (power, at (1540, 89, 82, 79));
    place (analyzer, at (102, 807, 206, 56));
    place (mode, at (530, 811, 189, 50));
    place (slope, at (891, 811, 220, 50));
    place (reset, at (1393, 807, 206, 56));
    analyzer.setName ("Analyzer");

    mode.addItemList ({ "Analog", "Digital" }, 1);
    slope.addItemList ({ "6 dB/Oct", "12 dB/Oct", "18 dB/Oct", "24 dB/Oct" }, 1);
    modeLink = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "mode", mode);
    slopeLink = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "slope", slope);

    presets.onChange = [this] { const int i = presets.getSelectedItemIndex(); if (i >= 0) proc.loadPreset (names[i]); };
    prev.onClick = [this] { step (-1); };
    next.onClick = [this] { step (1); };
    save.onClick = [this] { askSave(); };
    trash.onClick = [this] { askDelete(); };
    power.onClick = [this] { proc.setValue ("bypass", proc.value ("bypass") > 0.5f ? 0.0f : 1.0f); };
    analyzer.onClick = [this] { proc.analyzerOn = ! proc.analyzerOn; };
    reset.onClick = [this] { proc.resetAll(); refreshPresets(); };

    refreshPresets();
    timerCallback();
    startTimerHz (30);
}

void Panel::refreshPresets()
{
    names = proc.factoryNames();
    const int numFactory = names.size();
    names.addArray (proc.userNames());
    presets.clear (juce::dontSendNotification);
    for (int i = 0; i < names.size(); ++i)
    {
        if (i == numFactory) presets.addSeparator();
        presets.addItem (names[i], i + 1);
    }
    presets.setSelectedId (names.indexOf (proc.presetName) + 1, juce::dontSendNotification);
}

void Panel::step (int d)
{
    const int i = juce::jmax (0, names.indexOf (proc.presetName));
    proc.loadPreset (names[(i + d + names.size()) % names.size()]);
    refreshPresets();
}

void Panel::askSave()
{
    dialog = std::make_unique<juce::AlertWindow> ("Guardar preset", "Nombre del preset:", juce::MessageBoxIconType::NoIcon);
    dialog->addTextEditor ("n", proc.factoryNames().contains (proc.presetName) ? "Mi preset" : proc.presetName);
    dialog->addButton ("Guardar", 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog->addButton ("Cancelar", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    getParentComponent()->addAndMakeVisible (*dialog);
    dialog->centreAroundComponent (getParentComponent(), dialog->getWidth(), dialog->getHeight());
    dialog->enterModalState (true, juce::ModalCallbackFunction::create (
        [safe = juce::Component::SafePointer<Panel> (this)] (int r)
        {
            if (safe == nullptr) return;
            if (r == 1 && ! safe->proc.savePreset (safe->dialog->getTextEditorContents ("n")))
                juce::NativeMessageBox::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "TG12412",
                    "No se pudo guardar. Usa un nombre distinto a los de fábrica.");
            safe->dialog.reset();
            safe->refreshPresets();
        }));
}

void Panel::askDelete()
{
    const auto name = proc.presetName;
    if (! proc.userNames().contains (name)) return;
    juce::NativeMessageBox::showOkCancelBox (juce::MessageBoxIconType::QuestionIcon, "Eliminar preset",
        "¿Eliminar \"" + name + "\"?", this, juce::ModalCallbackFunction::create (
        [safe = juce::Component::SafePointer<Panel> (this), name] (int r)
        { if (safe != nullptr && r == 1) { safe->proc.deletePreset (name); safe->refreshPresets(); } }));
}

void Panel::timerCallback()
{
    power.setToggleState (proc.value ("bypass") < 0.5f, juce::dontSendNotification);
    analyzer.setToggleState (proc.analyzerOn, juce::dontSendNotification);
    trash.setEnabled (proc.userNames().contains (proc.presetName));
    const int i = names.indexOf (proc.presetName);
    if (! presets.isPopupActive() && presets.getSelectedItemIndex() != i)
        presets.setSelectedId (i + 1, juce::dontSendNotification);
    if (proc.analyzerOn) graph.updateSpectrum();
    repaint();
}

void Panel::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::translation (-ox, -oy));
    g.setGradientFill ({ juce::Colour (0xff55575a), 0, 62, juce::Colour (0xff414345), 0, 874, false });
    g.fillRoundedRectangle (53, 62, W, H, 16);
    g.setColour (juce::Colour (0xff77797c));
    g.drawRoundedRectangle (54, 63, W - 2, H - 2, 16, 2);

    const float wave[] { 95,131, 115,131, 122,118, 130,152, 146,82, 156,178, 168,112, 176,143, 184,123, 191,131, 209,131 };
    juce::Path p; p.startNewSubPath (wave[0], wave[1]);
    for (int i = 2; i < 22; i += 2) p.lineTo (wave[i], wave[i + 1]);
    g.setColour (text);
    g.strokePath (p, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setFont (font (66, juce::Font::bold));
    g.drawText ("TG12412", 255, 74, 390, 66, juce::Justification::centredLeft);
    g.setFont (font (39, juce::Font::italic));
    g.drawText ("Tone Control EQ", 258, 138, 390, 44, juce::Justification::centredLeft);
    g.setFont (font (31));
    g.drawText ("Presets:", 692, 109, 130, 40, juce::Justification::centredLeft);
    g.setFont (font (27));
    g.drawText ("EQ Mode:", 395, 816, 130, 40, juce::Justification::centredLeft);
    g.drawText ("Slope:", 800, 816, 90, 40, juce::Justification::centredLeft);

    g.setColour (juce::Colour (0xff1c1d1e));
    g.fillRect (660, 77, 3, 106); g.fillRect (1525, 87, 3, 88);
    g.fillRect (75, 790, 1552, 3); g.fillRect (375, 808, 3, 56); g.fillRect (777, 808, 3, 56);

    const int cx[] { 205, 474, 731, 990, 1243, 1511 };
    const char* label[] { "LOW", "LOW MID", "MID", "HIGH MID", "HIGH", "OUTPUT" };
    for (int i = 0; i < 6; ++i)
    {
        g.setColour (text);
        g.setFont (font (25, juce::Font::bold));
        g.drawText (label[i], cx[i] - 90, 719, 180, 28, juce::Justification::centred);
        g.setFont (font (25));
        g.drawText (juce::String (knobs[i].getValue(), 1) + " dB", cx[i] - 90, 751, 180, 28, juce::Justification::centred);
    }
}

//==============================================================================
TGEditor::TGEditor (TGProcessor& p) : AudioProcessorEditor (p), panel (p)
{
    addAndMakeVisible (panel);
    setResizable (true, true);
    setResizeLimits (800, 407, W, H);
    getConstrainer()->setFixedAspectRatio ((double) W / H);
    setSize (800, 407);
}

void TGEditor::resized() { panel.setTransform (juce::AffineTransform::scale ((float) getWidth() / W)); }

juce::AudioProcessorEditor* TGProcessor::createEditor() { return new TGEditor (*this); }
