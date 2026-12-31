#include "Themes.hpp"

namespace rf {

std::vector<AccentDef> const& accents() {
    static std::vector<AccentDef> const list = {
        {"flow", "Flow", {91, 124, 250}, {139, 92, 246}, "", ""},
        {"ocean", "Ocean", {34, 184, 230}, {56, 130, 246}, "", ""},
        {"emerald", "Emerald", {34, 197, 139}, {20, 160, 160}, "", ""},
        {"rose", "Rose", {240, 85, 138}, {168, 85, 247}, "", ""},
        {"sunset", "Sunset", {245, 139, 76}, {244, 90, 110}, "", ""},
        {"gold", "Gold", {242, 184, 75}, {230, 140, 50}, "finisher", "Complete any level"},
        {"ember", "Ember", {255, 106, 77}, {214, 48, 72}, "ninety", "Reach 90% on any level"},
        {"aurora", "Aurora", {76, 224, 195}, {96, 140, 255}, "steady", "Earn Steady Hands (85+ consistency in a session)"},
        {"platinum", "Platinum", {199, 210, 232}, {148, 163, 200}, "centurion", "Earn Centurion (25 personal bests)"},
    };
    return list;
}

AccentDef const* findAccent(std::string const& id) {
    for (auto const& a : accents()) {
        if (a.id == id) return &a;
    }
    return nullptr;
}

Palette makePalette(bool light, Rgb accent, Rgb accent2) {
    Palette p;
    p.light = light;
    p.accent = accent;
    p.accent2 = accent2;
    if (light) {
        p.bg = {236, 240, 248};
        p.bgTop = {214, 224, 246};
        p.panel = {250, 251, 254};
        p.panelAlt = {241, 244, 251};
        p.card = {255, 255, 255};
        p.cardHover = {244, 247, 253};
        p.border = {214, 221, 235};
        p.text = {18, 24, 38};
        p.muted = {86, 96, 118};
        p.faint = {140, 150, 170};
        p.onAccent = {255, 255, 255};
        p.good = {22, 163, 112};
        p.warn = {214, 140, 24};
        p.bad = {220, 68, 82};
        p.shadow = {24, 34, 60};
    } else {
        p.bg = {11, 13, 20};
        p.bgTop = {24, 30, 54};
        p.panel = {19, 22, 32};
        p.panelAlt = {15, 18, 27};
        p.card = {26, 30, 44};
        p.cardHover = {33, 38, 55};
        p.border = {44, 50, 70};
        p.text = {238, 242, 250};
        p.muted = {152, 162, 186};
        p.faint = {104, 114, 138};
        p.onAccent = {255, 255, 255};
        p.good = {52, 211, 153};
        p.warn = {251, 191, 36};
        p.bad = {248, 113, 113};
        p.shadow = {0, 0, 0};
    }
    return p;
}

} // namespace rf
