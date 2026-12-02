#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <vector>

class SuperSidechainProcessor : public juce::AudioProcessor
{
public:
    SuperSidechainProcessor();
    ~SuperSidechainProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "SuperSidechain"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    void applyPreset (int index);
    static juce::StringArray getPresetNames();
    static juce::StringArray getRateNames();

    juce::AudioProcessorValueTreeState apvts;

    // Valores leídos por el editor para la visualización
    std::atomic<float> visPhase { 0.0f };
    std::atomic<float> visGain  { 1.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    double sampleRate = 44100.0;
    double internalBeat = 0.0;
    float smoothedGain = 1.0f;
    std::vector<float> gainCurve;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAKS_DETECTOR (SuperSidechainProcessor)
};
