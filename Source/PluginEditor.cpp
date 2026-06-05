#include "PluginEditor.h"
#include <cmath>

// ─── Palette ───────────────────────────────────────────────────────────────
static const juce::Colour BG_DARK   { 0xff0f0f1a };
static const juce::Colour BG_PANEL  { 0xff1a1a2e };
static const juce::Colour ACCENT    { 0xff00d4ff };
static const juce::Colour TEXT_DIM  { 0xff8888aa };
static const juce::Colour TEXT_MAIN { 0xffddddee };
static const juce::Colour GREEN     { 0xff00e676 };
static const juce::Colour YELLOW    { 0xffffeb3b };
static const juce::Colour RED_COL   { 0xffff5252 };

// ─── TuningMeter ───────────────────────────────────────────────────────────
static const char* NOTE_NAMES[] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };

juce::String TuningMeter::noteNameFromHz(float hz)
{
    if (hz <= 0.0f) return "--";
    float midi   = 69.0f + 12.0f * std::log2(hz / 440.0f);
    int   noteIdx = static_cast<int>(std::round(midi)) % 12;
    int   octave  = static_cast<int>(std::round(midi)) / 12 - 1;
    if (noteIdx < 0) noteIdx += 12;
    return juce::String(NOTE_NAMES[noteIdx]) + juce::String(octave);
}

float TuningMeter::hzToCents(float detected, float target)
{
    if (detected <= 0.0f || target <= 0.0f) return 0.0f;
    return 1200.0f * std::log2(detected / target);
}

void TuningMeter::update(float detected, float target)
{
    detectedHz = detected;
    targetHz   = target;
    repaint();
}

void TuningMeter::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Background
    g.setColour(BG_DARK);
    g.fillRoundedRectangle(bounds, 6.0f);
    g.setColour(ACCENT.withAlpha(0.15f));
    g.drawRoundedRectangle(bounds.reduced(1), 6.0f, 1.0f);

    const float cents = hzToCents(detectedHz, targetHz);
    const bool  active = detectedHz > 0.0f;

    // Note names
    juce::String detectedName = noteNameFromHz(detectedHz);
    juce::String targetName   = noteNameFromHz(targetHz);

    g.setFont(juce::FontOptions(13.0f));
    g.setColour(TEXT_DIM);
    g.drawText("IN",  bounds.removeFromLeft(36).withTrimmedTop(4), juce::Justification::centred);
    g.drawText("OUT", bounds.removeFromRight(36).withTrimmedTop(4), juce::Justification::centred);

    // Detected / target note names
    auto left  = getLocalBounds().toFloat().removeFromLeft(36);
    auto right = getLocalBounds().toFloat().removeFromRight(36);
    g.setFont(juce::FontOptions(juce::Font::bold).withHeight(16.0f));
    g.setColour(active ? TEXT_MAIN : TEXT_DIM);
    g.drawText(detectedName, left.withTrimmedTop(18),  juce::Justification::centred);
    g.setColour(active ? ACCENT : TEXT_DIM);
    g.drawText(targetName,   right.withTrimmedTop(18), juce::Justification::centred);

    // Cents bar
    auto barArea = getLocalBounds().toFloat().reduced(40, 8);
    barArea.removeFromTop(10);

    g.setColour(BG_PANEL);
    g.fillRoundedRectangle(barArea, 4.0f);

    if (active)
    {
        float absCents = std::abs(cents);
        juce::Colour barColour = absCents < 10.0f ? GREEN
                               : absCents < 30.0f ? YELLOW
                                                  : RED_COL;

        float centre = barArea.getCentreX();
        float maxW   = barArea.getWidth() * 0.5f;
        float barW   = std::min(absCents / 50.0f, 1.0f) * maxW;

        juce::Rectangle<float> bar;
        if (cents < 0.0f)
            bar = { centre - barW, barArea.getY(), barW, barArea.getHeight() };
        else
            bar = { centre, barArea.getY(), barW, barArea.getHeight() };

        g.setColour(barColour.withAlpha(0.85f));
        g.fillRoundedRectangle(bar, 3.0f);

        // Centre line
        g.setColour(TEXT_DIM);
        g.fillRect(centre - 1.0f, barArea.getY(), 2.0f, barArea.getHeight());

        // Cents label
        g.setFont(juce::FontOptions(11.0f));
        g.setColour(barColour);
        juce::String centsStr = (cents >= 0 ? "+" : "") + juce::String(static_cast<int>(cents)) + " ¢";
        g.drawText(centsStr, barArea, juce::Justification::centred);
    }
    else
    {
        g.setFont(juce::FontOptions(11.0f));
        g.setColour(TEXT_DIM);
        g.drawText("no signal", barArea, juce::Justification::centred);
    }
}

// ─── Editor ────────────────────────────────────────────────────────────────
PerfectAutotuneAudioProcessorEditor::PerfectAutotuneAudioProcessorEditor(
    PerfectAutotuneAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setSize(520, 340);

    addAndMakeVisible(tuningMeter);

    // Knobs
    setupKnob(retuneSpeedKnob, "Retune Speed (ms) — 0=T-Pain, 200=natural");
    setupKnob(thresholdKnob,   "Detection threshold (dBFS)");
    setupKnob(mixKnob,         "Wet/Dry mix — 0=dry, 1=full correction");

    retuneSpeedAtt = std::make_unique<SliderAttachment>(audioProcessor.parameters, "retuneSpeed", retuneSpeedKnob);
    thresholdAtt   = std::make_unique<SliderAttachment>(audioProcessor.parameters, "threshold",   thresholdKnob);
    mixAtt         = std::make_unique<SliderAttachment>(audioProcessor.parameters, "mix",         mixKnob);

    // Key selector
    for (auto& note : { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" })
        keySelector.addItem(note, keySelector.getNumItems() + 1);
    addAndMakeVisible(keySelector);
    keyAtt = std::make_unique<ComboAttachment>(audioProcessor.parameters, "key", keySelector);

    // Scale selector
    scaleSelector.addItem("Major",     1);
    scaleSelector.addItem("Minor",     2);
    scaleSelector.addItem("Chromatic", 3);
    addAndMakeVisible(scaleSelector);
    scaleAtt = std::make_unique<ComboAttachment>(audioProcessor.parameters, "scale", scaleSelector);

    // Formant toggle
    formantButton.setColour(juce::ToggleButton::textColourId,   TEXT_MAIN);
    formantButton.setColour(juce::ToggleButton::tickColourId,   ACCENT);
    formantButton.setColour(juce::ToggleButton::tickDisabledColourId, TEXT_DIM);
    addAndMakeVisible(formantButton);
    formantAtt = std::make_unique<ButtonAttachment>(audioProcessor.parameters, "formantCorrection", formantButton);

    // Refresh tuning meter at 30fps
    startTimerHz(30);
}

PerfectAutotuneAudioProcessorEditor::~PerfectAutotuneAudioProcessorEditor()
{
    stopTimer();
}

void PerfectAutotuneAudioProcessorEditor::setupKnob(juce::Slider& s, const juce::String& tooltip)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 58, 18);
    s.setTooltip(tooltip);
    s.setColour(juce::Slider::rotarySliderFillColourId,   ACCENT);
    s.setColour(juce::Slider::rotarySliderOutlineColourId, BG_PANEL);
    s.setColour(juce::Slider::thumbColourId,              ACCENT);
    s.setColour(juce::Slider::textBoxTextColourId,        TEXT_MAIN);
    s.setColour(juce::Slider::textBoxBackgroundColourId,  BG_DARK);
    s.setColour(juce::Slider::textBoxOutlineColourId,     juce::Colours::transparentBlack);
    addAndMakeVisible(s);
}

void PerfectAutotuneAudioProcessorEditor::timerCallback()
{
    tuningMeter.update(audioProcessor.lastDetectedPitch.load(),
                       audioProcessor.lastTargetPitch.load());
}

void PerfectAutotuneAudioProcessorEditor::drawLabel(juce::Graphics& g,
                                                     const juce::String& text,
                                                     juce::Rectangle<int> area)
{
    g.setFont(juce::FontOptions(11.0f));
    g.setColour(TEXT_DIM);
    g.drawText(text, area, juce::Justification::centredTop);
}

void PerfectAutotuneAudioProcessorEditor::paint(juce::Graphics& g)
{
    // Background gradient
    g.fillAll(BG_DARK);

    // Header
    auto header = getLocalBounds().removeFromTop(46).toFloat();
    g.setColour(BG_PANEL);
    g.fillRect(header);
    g.setColour(ACCENT.withAlpha(0.4f));
    g.fillRect(header.removeFromBottom(2.0f));

    g.setFont(juce::FontOptions(juce::Font::bold).withHeight(20.0f));
    g.setColour(TEXT_MAIN);
    g.drawText("PerfectAutotune", getLocalBounds().removeFromTop(46), juce::Justification::centred);

    // Section divider between meter and controls
    g.setColour(ACCENT.withAlpha(0.08f));
    g.fillRect(juce::Rectangle<int>(0, 152, getWidth(), 1));

    // Control labels (drawn in paint, not as child components)
    drawLabel(g, "RETUNE",    { 20,  230, 110, 14 });
    drawLabel(g, "THRESHOLD", { 150, 230, 110, 14 });
    drawLabel(g, "MIX",       { 280, 230, 110, 14 });
    drawLabel(g, "KEY",       { 405, 162, 100, 14 });
    drawLabel(g, "SCALE",     { 405, 215, 100, 14 });
}

void PerfectAutotuneAudioProcessorEditor::resized()
{
    // Tuning meter — full width below header
    tuningMeter.setBounds(10, 52, getWidth() - 20, 90);

    // Three knobs
    retuneSpeedKnob.setBounds(20,  155, 110, 110);
    thresholdKnob  .setBounds(150, 155, 110, 110);
    mixKnob        .setBounds(280, 155, 110, 110);

    // Key / Scale selectors (right column)
    keySelector  .setBounds(405, 178, 100, 26);
    scaleSelector.setBounds(405, 230, 100, 26);

    // Formant toggle
    formantButton.setBounds(405, 278, 100, 26);
}
