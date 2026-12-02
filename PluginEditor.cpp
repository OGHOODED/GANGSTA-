#include "PluginEditor.h"

namespace
{
    juce::Rectangle<int> envelopeBounds() { return { 20, 70, 540, 170 }; }
}

//==============================================================================
// Look & feel
//==============================================================================
SuperSidechainLookAndFeel::SuperSidechainLookAndFeel()
{
    setColour (juce::ComboBox::backgroundColourId, Palette::knobBody());
    setColour (juce::ComboBox::textColourId, Palette::text());
    setColour (juce::ComboBox::outlineColourId, Palette::border());
    setColour (juce::PopupMenu::backgroundColourId, Palette::panel());
    setColour (juce::PopupMenu::textColourId, Palette::text());
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Palette::cyan().withAlpha (0.25f));
    setColour (juce::PopupMenu::highlightedTextColourId, Palette::text());
    setColour (juce::TextButton::textColourOffId, Palette::text());
    setColour (juce::TextButton::textColourOnId, Palette::cyan());
    setColour (juce::Label::textColourId, Palette::dim());
    setColour (juce::Slider::textBoxTextColourId, Palette::text());
    setColour (juce::Slider::textBoxBackgroundColourId, Palette::bgTop());
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
}

void SuperSidechainLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                                  float sliderPos, float startAngle, float endAngle,
                                                  juce::Slider&)
{
    auto area = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (6.0f);
    const float diameter = juce::jmin (area.getWidth(), area.getHeight());
    const auto  centre   = area.getCentre();
    const float radius   = diameter * 0.5f;
    const float angle    = startAngle + sliderPos * (endAngle - startAngle);
    const auto  stroke   = juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

    juce::Path track;
    track.addCentredArc (centre.x, centre.y, radius - 4.0f, radius - 4.0f, 0.0f, startAngle, endAngle, true);
    g.setColour (Palette::track());
    g.strokePath (track, stroke);

    juce::Path value;
    value.addCentredArc (centre.x, centre.y, radius - 4.0f, radius - 4.0f, 0.0f, startAngle, angle, true);
    g.setGradientFill (juce::ColourGradient (Palette::cyan(), centre.x - radius, centre.y,
                                             Palette::magenta(), centre.x + radius, centre.y, false));
    g.strokePath (value, stroke);

    auto body = juce::Rectangle<float> (diameter, diameter).withCentre (centre).reduced (12.0f);
    g.setColour (Palette::knobBody());
    g.fillEllipse (body);
    g.setColour (Palette::border());
    g.drawEllipse (body, 1.0f);

    juce::Path pointer;
    pointer.addRoundedRectangle (-1.5f, -body.getHeight() * 0.5f + 5.0f, 3.0f, body.getHeight() * 0.32f, 1.5f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
    g.setColour (Palette::text());
    g.fillPath (pointer);
}

void SuperSidechainLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                                  float sliderPos, float, float,
                                                  juce::Slider::SliderStyle style, juce::Slider&)
{
    if (style != juce::Slider::LinearVertical)
        return;

    const float cx = (float) x + (float) width * 0.5f;

    juce::Rectangle<float> trk (cx - 3.0f, (float) y, 6.0f, (float) height);
    g.setColour (Palette::track());
    g.fillRoundedRectangle (trk, 3.0f);

    juce::Rectangle<float> fill (trk.getX(), sliderPos, trk.getWidth(), trk.getBottom() - sliderPos);
    g.setGradientFill (juce::ColourGradient (Palette::cyan(), 0.0f, sliderPos,
                                             Palette::magenta(), 0.0f, (float) (y + height), false));
    g.fillRoundedRectangle (fill, 3.0f);

    juce::Rectangle<float> cap (cx - 20.0f, sliderPos - 7.0f, 40.0f, 14.0f);
    g.setColour (Palette::text());
    g.fillRoundedRectangle (cap, 4.0f);
    g.setColour (Palette::cyan());
    g.drawHorizontalLine ((int) cap.getCentreY(), cap.getX() + 8.0f, cap.getRight() - 8.0f);
}

void SuperSidechainLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                                      const juce::Colour&, bool isOver, bool isDown)
{
    auto r = button.getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (isDown ? Palette::cyan().withAlpha (0.35f)
                        : (isOver ? juce::Colour (0xff1E2740) : Palette::knobBody()));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (Palette::border());
    g.drawRoundedRectangle (r, 6.0f, 1.0f);
}

void SuperSidechainLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                              int, int, int, int, juce::ComboBox&)
{
    auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (0.5f);
    g.setColour (Palette::knobBody());
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (Palette::border());
    g.drawRoundedRectangle (r, 6.0f, 1.0f);

    const float cx = (float) width - 14.0f;
    const float cy = (float) height * 0.5f;
    juce::Path arrow;
    arrow.addTriangle (cx - 4.0f, cy - 2.0f, cx + 4.0f, cy - 2.0f, cx, cy + 3.0f);
    g.setColour (Palette::cyan());
    g.fillPath (arrow);
}

juce::Font SuperSidechainLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return juce::Font (juce::FontOptions (14.0f));
}

//==============================================================================
// Editor
//==============================================================================
SuperSidechainEditor::SuperSidechainEditor (SuperSidechainProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&laf);
    setSize (660, 430);

    // Rate
    rateBox.addItemList (SuperSidechainProcessor::getRateNames(), 1);
    rateBox.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (rateBox);
    rateAttachment = std::make_unique<ComboAttachment> (processor.apvts, "rate", rateBox);

    // Presets
    presetBox.addItemList (SuperSidechainProcessor::getPresetNames(), 1);
    presetBox.setTextWhenNothingSelected ("PRESET");
    presetBox.onChange = [this] { processor.applyPreset (presetBox.getSelectedItemIndex()); };
    addAndMakeVisible (presetBox);

    prevButton.onClick = [this]
    {
        const int i = juce::jmax (0, presetBox.getSelectedItemIndex() - 1);
        presetBox.setSelectedItemIndex (i, juce::sendNotificationSync);
    };
    nextButton.onClick = [this]
    {
        const int i = juce::jmin (presetBox.getNumItems() - 1, presetBox.getSelectedItemIndex() + 1);
        presetBox.setSelectedItemIndex (i, juce::sendNotificationSync);
    };
    addAndMakeVisible (prevButton);
    addAndMakeVisible (nextButton);

    // Knobs
    const std::pair<const char*, const char*> knobDefs[] = {
        { "depth", "DEPTH" }, { "shape", "SHAPE" }, { "attack", "ATTACK" },
        { "release", "RELEASE" }, { "offset", "OFFSET" }, { "mix", "MIX" }
    };

    for (const auto& [id, name] : knobDefs)
    {
        auto* knob = knobs.add (new juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag,
                                                  juce::Slider::TextBoxBelow));
        knob->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 18);
        knob->setColour (juce::Slider::rotarySliderFillColourId, Palette::cyan());
        knob->setColour (juce::Slider::rotarySliderOutlineColourId, Palette::track());
        addAndMakeVisible (knob);
        sliderAttachments.push_back (std::make_unique<SliderAttachment> (processor.apvts, id, *knob));

        auto* label = knobLabels.add (new juce::Label ({}, name));
        label->setJustificationType (juce::Justification::centred);
        label->setFont (juce::FontOptions (11.0f));
        addAndMakeVisible (label);
    }

    // Fader de salida
    outputFader.setSliderStyle (juce::Slider::LinearVertical);
    outputFader.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 18);
    addAndMakeVisible (outputFader);
    sliderAttachments.push_back (std::make_unique<SliderAttachment> (processor.apvts, "output", outputFader));

    outputLabel.setText ("OUTPUT", juce::dontSendNotification);
    outputLabel.setJustificationType (juce::Justification::centred);
    outputLabel.setFont (juce::FontOptions (11.0f));
    addAndMakeVisible (outputLabel);

    startTimerHz (30);
}

SuperSidechainEditor::~SuperSidechainEditor()
{
    setLookAndFeel (nullptr);
}

void SuperSidechainEditor::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    g.setGradientFill (juce::ColourGradient (Palette::bgTop(), 0.0f, 0.0f,
                                             Palette::bgBottom(), 0.0f, bounds.getBottom(), false));
    g.fillRect (bounds);

    // Título con degradado
    g.setFont (juce::FontOptions (20.0f).withStyle ("Bold"));
    g.setGradientFill (juce::ColourGradient (Palette::cyan(), 20.0f, 0.0f,
                                             Palette::magenta(), 280.0f, 0.0f, false));
    g.drawText ("SUPERSIDECHAIN", 20, 14, 270, 28, juce::Justification::centredLeft);

    // Panel del visualizador
    auto env = envelopeBounds().toFloat();
    g.setColour (Palette::panel());
    g.fillRoundedRectangle (env, 12.0f);
    g.setColour (Palette::border());
    g.drawRoundedRectangle (env, 12.0f, 1.0f);
    drawEnvelope (g, env.reduced (14.0f));

    // Panel del fader
    juce::Rectangle<float> faderPanel (584.0f, 86.0f, 72.0f, 316.0f);
    g.setColour (Palette::panel());
    g.fillRoundedRectangle (faderPanel, 12.0f);
    g.setColour (Palette::border());
    g.drawRoundedRectangle (faderPanel, 12.0f, 1.0f);

    // Pie
    g.setColour (Palette::dim());
    g.setFont (juce::FontOptions (10.0f));
    g.drawText ("SuperSidechain v1.0  -  VST3", 20, 408, 400, 16, juce::Justification::centredLeft);
}

void SuperSidechainEditor::drawEnvelope (juce::Graphics& g, juce::Rectangle<float> r)
{
    const float depth = processor.apvts.getRawParameterValue ("depth")->load();
    const float shape = processor.apvts.getRawParameterValue ("shape")->load();

    auto yFor = [&r] (float gain) { return r.getBottom() - gain * r.getHeight(); };

    // Rejilla
    g.setColour (Palette::border().withAlpha (0.6f));
    for (int i = 1; i < 4; ++i)
        g.drawHorizontalLine ((int) (r.getY() + r.getHeight() * (float) i / 4.0f), r.getX(), r.getRight());

    // Curva del ciclo: fuerte al inicio, recupera según "shape"
    juce::Path curve;
    const int steps = 200;
    for (int i = 0; i <= steps; ++i)
    {
        const float ph   = (float) i / (float) steps;
        const float gain = 1.0f - depth * std::pow (1.0f - ph, shape);
        const float x    = r.getX() + ph * r.getWidth();
        if (i == 0) curve.startNewSubPath (x, yFor (gain));
        else        curve.lineTo (x, yFor (gain));
    }

    juce::Path area = curve;
    area.lineTo (r.getRight(), r.getBottom());
    area.lineTo (r.getX(), r.getBottom());
    area.closeSubPath();

    g.setGradientFill (juce::ColourGradient (Palette::cyan().withAlpha (0.35f), 0.0f, r.getY(),
                                             Palette::cyan().withAlpha (0.0f), 0.0f, r.getBottom(), false));
    g.fillPath (area);

    g.setColour (Palette::cyan());
    g.strokePath (curve, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Cabezal de reproducción en vivo
    const float ph   = processor.visPhase.load();
    const float gain = processor.visGain.load();
    const float px   = r.getX() + ph * r.getWidth();
    const float py   = yFor (gain);

    g.setColour (Palette::magenta().withAlpha (0.6f));
    g.drawLine (px, r.getY(), px, r.getBottom(), 1.5f);
    g.setColour (Palette::magenta());
    g.fillEllipse (px - 5.0f, py - 5.0f, 10.0f, 10.0f);
}

void SuperSidechainEditor::resized()
{
    rateBox.setBounds (300, 20, 110, 28);
    prevButton.setBounds (430, 20, 28, 28);
    presetBox.setBounds (462, 20, 150, 28);
    nextButton.setBounds (616, 20, 28, 28);

    outputLabel.setBounds (590, 70, 60, 18);
    outputFader.setBounds (590, 92, 60, 300);

    for (int i = 0; i < knobs.size(); ++i)
    {
        const int x = 20 + i * 90;
        knobLabels[i]->setBounds (x, 262, 90, 18);
        knobs[i]->setBounds (x, 282, 90, 130);
    }
}
