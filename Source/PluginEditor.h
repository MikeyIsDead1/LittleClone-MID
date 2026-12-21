#pragma once
#include "PluginProcessor.h"

class LittleCloneEditor : public juce::AudioProcessorEditor
{
public:
    explicit LittleCloneEditor (LittleCloneProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    juce::Slider rate, mix, output;
    juce::ComboBox depth;
    juce::ToggleButton effect { "EFFECT" };
    juce::Label lRate, lMix, lOut, lDepth;

    std::unique_ptr<SliderAtt> aRate, aMix, aOut;
    std::unique_ptr<ComboAtt> aDepth;
    std::unique_ptr<ButtonAtt> aEffect;

    void setupKnob (juce::Slider&, juce::Label&, const juce::String&);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LittleCloneEditor)
};
