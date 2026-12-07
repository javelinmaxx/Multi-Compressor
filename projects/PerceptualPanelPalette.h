#pragma once

#include <juce_graphics/juce_graphics.h>

// Main editor surfaces, normalized in OKLCH to about L=0.375 and C=0.05.
// The neutral Xuan panel keeps its near-zero chroma and only matches lightness.
namespace perceptualPanel
{
inline const auto shun = juce::Colour (0xff31425c);
inline const auto kuo = juce::Colour (0xff214a3f);
inline const auto zao = juce::Colour (0xff57392a);
inline const auto ren = juce::Colour (0xff58363a);
inline const auto xuan = juce::Colour (0xff3e4146);
inline const auto lan = juce::Colour (0xff4c3953);
inline const auto nian = juce::Colour (0xff29445a);
inline const auto qin = juce::Colour (0xff58363d);
}
