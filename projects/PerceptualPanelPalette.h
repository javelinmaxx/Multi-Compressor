#pragma once

#include <juce_graphics/juce_graphics.h>

// Main editor surfaces selected in OKLCH. Nian anchors the common L=0.375,
// C=0.05 palette; Ren, Zao, Xuan and Qin use their requested variations.
namespace perceptualPanel
{
inline const auto shun = juce::Colour (0xff31425c);
inline const auto kuo = juce::Colour (0xff214a3f);
inline const auto zao = juce::Colour (0xff665045);
inline const auto ren = juce::Colour (0xff773737);
inline const auto xuan = juce::Colour (0xff14171b);
inline const auto lan = juce::Colour (0xff4c3953);
inline const auto nian = juce::Colour (0xff29445a);
inline const auto qin = juce::Colour (0xff69283a);
}
