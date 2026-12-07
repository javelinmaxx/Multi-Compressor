#pragma once

#include <juce_graphics/juce_graphics.h>
#include "PerceptualPanelPalette.h"

namespace kuoPalette
{
inline const auto panel = perceptualPanel::kuo;
inline const auto inset = juce::Colour (0xff102d28);
inline const auto label = juce::Colour (0xffd4e9de);
inline const auto header = juce::Colour (0xffc9e3d4);
inline const auto accent = juce::Colour (0xff9bd6b9);
inline const auto scope = juce::Colour (0xffa6dfc6);
inline const auto grid = juce::Colour (0xff466d62);
inline const auto dialTop = juce::Colour (0xff4c786a);
inline const auto dialBottom = juce::Colour (0xff24483f);
inline const auto button = juce::Colour (0xff1d3933);
}
