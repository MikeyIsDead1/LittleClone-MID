#include "PluginEditor.h"

LittleCloneEditor::LittleCloneEditor (LittleCloneProcessor& p) : AudioProcessorEditor (&p)
{
    setupKnob (rate,   lRate, "RATE");
    setupKnob (mix,    lMix,  "MIX");
    setupKnob (output, lOut,  "OUTPUT");

    depth.addItemList ({ "Low", "High" }, 1);
    addAndMakeVisible (depth);
    lDepth.setText ("DEPTH", juce::dontSendNotification);
    lDepth.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (lDepth);
    addAndMakeVisible (effect);

    aRate   = std::make_unique<SliderAtt> (p.apvts, "rate", rate);
    aMix    = std::make_unique<SliderAtt> (p.apvts, "mix", mix);
    aOut    = std::make_unique<SliderAtt> (p.apvts, "output", output);
    aDepth  = std::make_unique<ComboAtt>  (p.apvts, "depth", depth);
    aEffect = std::make_unique<ButtonAtt> (p.apvts, "effect", effect);

    setSize (420, 280);
}

void LittleCloneEditor::setupKnob (juce::Slider& s, juce::Label& l, const juce::String& name)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 20);
    addAndMakeVisible (s);
    l.setText (name, juce::dontSendNotification);
    l.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (l);
}

void LittleCloneEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1d6fb8));
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    g.drawText ("LITTLE CLONE", getLocalBounds().removeFromTop (50), juce::Justification::centred);
    g.setFont (juce::FontOptions (11.0f));
    g.drawText ("MikeyIsDead DSP U.K.", getLocalBounds().removeFromBottom (18), juce::Justification::centred);
}

void LittleCloneEditor::resized()
{
    auto r = getLocalBounds().reduced (14);
    r.removeFromTop (44);
    r.removeFromBottom (14);
    auto top = r.removeFromTop (r.getHeight() * 3 / 4);
    const int w = top.getWidth() / 3;
    auto place = [&] (juce::Slider& s, juce::Label& l, juce::Rectangle<int> b)
    {
        l.setBounds (b.removeFromTop (18));
        s.setBounds (b);
    };
    place (rate,   lRate, top.removeFromLeft (w));
    place (mix,    lMix,  top.removeFromLeft (w));
    place (output, lOut,  top);

    auto bottom = r;
    auto left = bottom.removeFromLeft (bottom.getWidth() / 2);
    lDepth.setBounds (left.removeFromTop (16));
    depth.setBounds (left.reduced (30, 2));
    effect.setBounds (bottom.reduced (40, 10));
}
