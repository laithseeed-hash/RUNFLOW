#pragma once

#include "Kit.hpp"

#include <vector>

namespace runflow::ui {

/// Progress line / area chart. Values are percents (0..maxValue).
CCNode* progressChart(std::vector<int> const& values, CCSize size, bool area, int maxValue = 100);
/// Vertical bars for a list of percents; `highlight` is drawn in the accent colour.
CCNode* sessionBars(std::vector<int> const& values, CCSize size, int highlight, bool showLabels = true);
/// Compact strip of attempt percents.
CCNode* miniBarStrip(std::vector<int> const& values, CCSize size);
/// Horizontal meter (track + fill), fraction 0..1.
CCNode* meterBar(CCSize size, float fraction, rf::Rgb fill);

} // namespace runflow::ui
