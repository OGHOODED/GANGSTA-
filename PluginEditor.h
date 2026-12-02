#pragma once

#include "PluginProcessor.h"

namespace Palette
{
    inline juce::Colour bgTop()    { return juce::Colour (0xff0B0F1A); }
    inline juce::Colour bgBottom() { return juce::Colour (0xff151B2E); }
    inline juce::Colour panel()    { return juce::Colour (0xff0A0E18); }
    inline juce::Colour border()   { return juce::Colour (0xff1F2A44); }
    inline juce::Colour knobBody() { return juce::Colour (0xff121A2C); }
    inline juce::Colour track()    { return juce::Colour (0xff1B2338); }
    inline juce::Colour cyan()     { return juce::Colour (0xff22D3EE); }
    inline juce::Colour magenta()  { return juce::Colour (0xffE879F9); }
    inline juce::Colour text()     { return juce::Colour (0xffE6EDFF); }
    inline juce::Colour dim()      { return juce::Colour (0xff7C8BB0); }
}

class SuperSidechainLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SuperSidechainLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;

    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool isMouseOverButton, bool isButtonDown) override;

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox&) override;

    juce::Font getComboBoxFont (juce::ComboBox&) override;
};

class SuperSidechainEditor : public juce::AudioProcessorEditor,
                             private juce::Timer
{
public:
    explicit SuperSidechainEditor (SuperSidechainProcessor&);
    ~SuperSidechainEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override { repaint(); }
    void drawEnvelope (juce::Graphics&, juce::Rectangle<float>);

    SuperSidechainProcessor& processor;
    SuperSidechainLookAndFeel laf;   // primero: se destruye el último

    juce::ComboBox rateBox, presetBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" };

    juce::OwnedArray<juce::Slider> knobs;
    juce::OwnedArray<juce::Label>  knobLabels;
    juce::Slider outputFader;
    juce::Label  outputLabel;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    // Declarados al final: se destruyen antes que los componentes que enlazan
    std::unique_ptr<ComboAttachment> rateAttachment;
    std::vector<std::unique_ptr<SliderAttachment>> sliderAttachments;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAKS_DETECTOR (SuperSidechainEditor)
};
