#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <array>
#include <cmath>

namespace
{
    // 0:1/1  1:1/2  2:1/4  3:1/8  4:1/16  5:1/32  6:1/4T  7:1/8T  8:1/16T
    const juce::StringArray rateNames { "1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/4T", "1/8T", "1/16T" };
    constexpr std::array<double, 9> beatsPerCycle { 4.0, 2.0, 1.0, 0.5, 0.25, 0.125, 2.0 / 3.0, 1.0 / 3.0, 1.0 / 6.0 };

    struct Preset
    {
        const char* name;
        int   rate;
        float depth, shape, attack, release, offset, mix;
    };

    const std::array<Preset, 5> presets {{
        { "Kick Pump",    2, 0.85f, 2.5f,   5.0f, 120.0f, 0.00f, 1.0f },
        { "Trance Gate",  4, 1.00f, 0.4f,   1.0f,  30.0f, 0.00f, 1.0f },
        { "Soft Duck",    3, 0.50f, 1.2f,  20.0f, 250.0f, 0.00f, 0.9f },
        { "Wobble 1/8T",  7, 0.70f, 3.5f,   8.0f,  80.0f, 0.25f, 1.0f },
        { "Hard Chop",    5, 1.00f, 0.2f,   0.5f,  15.0f, 0.00f, 1.0f }
    }};
}

juce::StringArray SuperSidechainProcessor::getRateNames()    { return rateNames; }

juce::StringArray SuperSidechainProcessor::getPresetNames()
{
    juce::StringArray names;
    for (const auto& p : presets)
        names.add (p.name);
    return names;
}

SuperSidechainProcessor::SuperSidechainProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createLayout())
{
}

void SuperSidechainProcessor::prepareToPlay (double sr, int samplesPerBlock)
{
    sampleRate = sr;
    smoothedGain = 1.0f;
    internalBeat = 0.0;
    gainCurve.assign ((size_t) juce::jmax (1, samplesPerBlock), 1.0f);
}

bool SuperSidechainProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void SuperSidechainProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples  = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    if ((int) gainCurve.size() < numSamples)
        gainCurve.resize ((size_t) numSamples, 1.0f);

    // Tempo y posición: del host si existe, si no el BPM manual
    double bpm = (double) apvts.getRawParameterValue ("bpm")->load();
    bool   hostPlaying = false;
    double hostBeat = -1.0;

    if (auto* playHead = getPlayHead())
    {
        if (auto pos = playHead->getPosition())
        {
            if (auto hostBpm = pos->getBpm())      bpm = *hostBpm;
            hostPlaying = pos->getIsPlaying();
            if (auto ppq = pos->getPpqPosition())  hostBeat = *ppq;
        }
    }

    if (hostPlaying && hostBeat >= 0.0)
        internalBeat = hostBeat;

    const int rateIdx = juce::jlimit (0, (int) beatsPerCycle.size() - 1,
                                      (int) apvts.getRawParameterValue ("rate")->load());
    const double cycleBeats = beatsPerCycle[(size_t) rateIdx];

    const float depth   = apvts.getRawParameterValue ("depth")->load();
    const float shape   = apvts.getRawParameterValue ("shape")->load();
    const float attack  = apvts.getRawParameterValue ("attack")->load();
    const float release = apvts.getRawParameterValue ("release")->load();
    const float offset  = apvts.getRawParameterValue ("offset")->load();
    const float mix     = apvts.getRawParameterValue ("mix")->load();
    const float outLin  = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("output")->load());

    const float atkCoef = 1.0f - std::exp (-1.0f / (attack  * 0.001f * (float) sampleRate));
    const float relCoef = 1.0f - std::exp (-1.0f / (release * 0.001f * (float) sampleRate));
    const double beatsPerSample = (bpm / 60.0) / sampleRate;

    float lastPhase = 0.0f;

    // 1) Curva de ganancia por muestra (ducking / gate tempo-sincronizado)
    for (int i = 0; i < numSamples; ++i)
    {
        const double beat  = internalBeat + i * beatsPerSample;
        const float  phase = (float) std::fmod (beat / cycleBeats + offset, 1.0);

        // Inicio del ciclo = máxima reducción, después recupera según "shape"
        const float target = 1.0f - depth * std::pow (1.0f - phase, shape);

        // Attack/Release sobre el seguidor de ganancia
        const float coef = (target < smoothedGain) ? atkCoef : relCoef;
        smoothedGain += coef * (target - smoothedGain);

        gainCurve[(size_t) i] = smoothedGain;
        lastPhase = phase;
    }

    // 2) Aplicar a los canales con mix y output
    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto* data = buffer.getWritePointer (ch);

        for (int i = 0; i < numSamples; ++i)
        {
            const float dry = data[i];
            const float wet = dry * gainCurve[(size_t) i];
            data[i] = (dry * (1.0f - mix) + wet * mix) * outLin;
        }
    }

    internalBeat += numSamples * beatsPerSample;
    visPhase.store (lastPhase);
    visGain.store (smoothedGain);
}

void SuperSidechainProcessor::applyPreset (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) presets.size()))
        return;

    const auto& p = presets[(size_t) index];

    auto set = [this] (const char* id, float value)
    {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (value));
    };

    set ("rate",    (float) p.rate);
    set ("depth",   p.depth);
    set ("shape",   p.shape);
    set ("attack",  p.attack);
    set ("release", p.release);
    set ("offset",  p.offset);
    set ("mix",     p.mix);
}

void SuperSidechainProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void SuperSidechainProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));

    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorValueTreeState::ParameterLayout SuperSidechainProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> params;

    params.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "rate", 1 }, "Rate", getRateNames(), 2));
    params.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "depth", 1 }, "Depth",
                      NormalisableRange<float> (0.0f, 1.0f), 0.85f));
    params.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "shape", 1 }, "Shape",
                      NormalisableRange<float> (0.2f, 6.0f, 0.0f, 0.5f), 2.5f));
    params.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "attack", 1 }, "Attack",
                      NormalisableRange<float> (0.5f, 200.0f, 0.0f, 0.4f), 5.0f));
    params.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "release", 1 }, "Release",
                      NormalisableRange<float> (1.0f, 500.0f, 0.0f, 0.4f), 120.0f));
    params.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "offset", 1 }, "Offset",
                      NormalisableRange<float> (0.0f, 1.0f), 0.0f));
    params.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix",
                      NormalisableRange<float> (0.0f, 1.0f), 1.0f));
    params.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "output", 1 }, "Output",
                      NormalisableRange<float> (-24.0f, 6.0f), 0.0f));
    params.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "bpm", 1 }, "Fallback BPM",
                      NormalisableRange<float> (40.0f, 240.0f), 120.0f));

    return { params.begin(), params.end() };
}

juce::AudioProcessorEditor* SuperSidechainProcessor::createEditor()
{
    return new SuperSidechainEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SuperSidechainProcessor();
}
