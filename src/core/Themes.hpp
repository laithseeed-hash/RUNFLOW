#pragma once

#include <string>
#include <vector>

namespace rf {

struct Rgb {
    int r = 255;
    int g = 255;
    int b = 255;
};

/// Everything the interface needs to draw one theme.
struct Palette {
    bool light = false;
    Rgb bg;          // window backdrop
    Rgb bgTop;       // gradient wash
    Rgb panel;       // main window panel
    Rgb panelAlt;    // sidebar / secondary panel
    Rgb card;        // cards inside the panel
    Rgb cardHover;
    Rgb border;
    Rgb text;
    Rgb muted;
    Rgb faint;
    Rgb accent;
    Rgb accent2;     // secondary accent (gradients)
    Rgb onAccent;    // text on accent fills
    Rgb good;
    Rgb warn;
    Rgb bad;
    Rgb shadow;
};

struct AccentDef {
    std::string id;
    std::string name;
    Rgb color;
    Rgb color2;
    std::string unlockAchievement; // empty = free
    std::string unlockHint;
};

std::vector<AccentDef> const& accents();
AccentDef const* findAccent(std::string const& id);
Palette makePalette(bool light, Rgb accent, Rgb accent2);

} // namespace rf
