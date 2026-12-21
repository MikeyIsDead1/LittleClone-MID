#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout LittleCloneProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "rate", 1 }, "Rate",
           NormalisableRange<float> (little_clone::Tuning::rateMin, little_clone::Tuning::rateMax, 0.01f, 0.5f), 1.0f,
           AudioParameterFloatAttributes().withLabel ("Hz")));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "depth", 1 }, "Depth",
           StringArray { "Low", "High" }, 1));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix",
           NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "output", 1 }, "Output",
           NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f,
           AudioParameterFloatAttributes().withLabel ("dB")));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "effect", 1 }, "Effect", true));
    return l;
}

LittleCloneProcessor::LittleCloneProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    pRate   = apvts.getRawParameterValue ("rate");
    pDepth  = apvts.getRawParameterValue ("depth");
    pMix    = apvts.getRawParameterValue ("mix");
    pOut    = apvts.getRawParameterValue ("output");
    pEffect = apvts.getRawParameterValue ("effect");
}

void LittleCloneProcessor::prepareToPlay (double sr, int)
{
    chorus.prepare (sr, juce::jmax (1, getTotalNumOutputChannels()));
}

bool LittleCloneProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto o = l.getMainOutputChannelSet();
    return (o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo())
           && o == l.getMainInputChannelSet();
}

void LittleCloneProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    chorus.setParams (pRate->load(), pDepth->load() > 0.5f, pMix->load(), pOut->load(), pEffect->load() > 0.5f);
    chorus.process (buffer.getArrayOfWritePointers(), buffer.getNumSamples(), buffer.getNumChannels());
}

juce::AudioProcessorEditor* LittleCloneProcessor::createEditor() { return new LittleCloneEditor (*this); }

void LittleCloneProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void LittleCloneProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType())) apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LittleCloneProcessor(); }
