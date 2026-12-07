#include "PluginEditor.h"
#include "../../EditorScaling.h"
#include "../../EditorTooltips.h"
#include "../../PerceptualPanelPalette.h"
using namespace stageStyle;
RenTransformerEditor::RenTransformerEditor (RenTransformerProcessor& p) : AudioProcessorEditor (&p)
{
    addAndMakeVisible (titleHint);
    setOpaque (true); setLookAndFeel (&look);
    look.setColour (juce::TooltipWindow::backgroundColourId, panel);
    look.setColour (juce::TooltipWindow::textColourId, foreground);
    look.setColour (juce::TooltipWindow::outlineColourId, grid);
    addAndMakeVisible (bypass);
    bypass.setTooltip ("Bypasses processing while preserving the plugin's latency.");
    bypassAttachment = std::make_unique<State::ButtonAttachment> (p.parameters, "bypass", bypass);
    constexpr std::array<const char*, 5> ids { "drive", "evenHarmonics", "response", "mix", "output" };
    constexpr std::array<const char*, 5> names { "CORE DRIVE", "DC BIAS", "RESPONSE", "MIX", "OUTPUT" };
    constexpr std::array<const char*, 5> units { " dB", " %", " %", " %", " dB" };
    constexpr std::array<const char*, 5> hints {
        "Increases saturation in Yinyang's oversampled transformer stage.",
        "Adds transformer asymmetry to increase even harmonics.",
        "Blends from drive-only saturation to the full filter and hysteresis response.",
        "Blends transformer coloration with the latency-aligned clean signal.",
        "Adjusts output gain before the transformer, also changing its input level." };
    for (size_t i = 0; i < sliders.size(); ++i)
    {
        auto& slider = sliders[i];
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 76, 18);
        slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        slider.setColour (juce::Slider::textBoxTextColourId, foreground);
        slider.setTextValueSuffix (units[i]); slider.setName (names[i]); slider.setTitle (names[i]);
        slider.setDoubleClickReturnValue (true, p.parameters.getParameter (ids[i])->convertFrom0to1 (
            p.parameters.getParameter (ids[i])->getDefaultValue()));
        labels[i].setText (names[i], juce::dontSendNotification);
        labels[i].setJustificationType (juce::Justification::centred);
        labels[i].setFont (juce::FontOptions (10.0f));
        labels[i].setColour (juce::Label::textColourId, secondary);
        addAndMakeVisible (slider); addAndMakeVisible (labels[i]);
        attachments[i] = std::make_unique<State::SliderAttachment> (p.parameters, ids[i], slider);
        editorTooltips::setHint (slider, labels[i], hints[i]);
    }
    editorScaling::enable (*this, designWidth, designHeight);
    gpu.attach (*this);
    dimmer.attach (*this, p.parameters, &bypass);
}
void RenTransformerEditor::resized()
{
    titleHint.setBounds (16, 30, 310, 36);
    bypass.setBounds (346, 30, 82, 28);
    for (size_t i = 0; i < sliders.size(); ++i)
    {
        const auto x = 24 + static_cast<int> (i) * 80;
        labels[i].setBounds (x, 140, 76, 16);
        sliders[i].setBounds (x, 156, 76, 76);
    }
    const auto scale = editorScaling::transform (*this, designWidth, designHeight);
    titleHint.setTransform (scale);
    bypass.setTransform (scale);
    for (auto& slider : sliders) slider.setTransform (scale);
    for (auto& label : labels) label.setTransform (scale);
}
void RenTransformerEditor::paint (juce::Graphics& g)
{
    g.fillAll (background);
    g.saveState();
    g.addTransform (editorScaling::transform (*this, designWidth, designHeight));
    g.setGradientFill (juce::ColourGradient (background.brighter (0.015f), 0, 0,
                                            background.darker (0.06f), 0, designHeight, false));
    g.fillRect (0, 0, designWidth, designHeight);
    g.setColour (secondary); g.setFont (juce::FontOptions (10.0f));
    g.drawText ("J-SONIC / TRANSFORMER COLOR", 16, 12, 310, 16, juce::Justification::centredLeft);
    g.setColour (foreground); g.setFont (juce::FontOptions (25.0f));
    g.drawText ("REN TRANSFORMER", 16, 30, 310, 36, juce::Justification::centredLeft);
    drawPanel (g, { 16, 82, 412, 162 }, perceptualPanel::ren);
    g.setColour (foreground); g.setFont (juce::FontOptions (13.0f).withStyle ("bold"));
    g.drawText ("TRANSFORMER", 28, 94, 380, 20, juce::Justification::centredLeft);
    g.setColour (secondary); g.setFont (juce::FontOptions (9.0f));
    g.drawText ("Magnetic coloration / 4x oversampling", 28, 116, 380, 16, juce::Justification::centredLeft);
    g.restoreState();
}
