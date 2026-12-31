#include "Settings.hpp"

#include <Geode/Geode.hpp>

#include <algorithm>

using namespace geode::prelude;

namespace runflow {

namespace {

std::vector<SettingDef> buildDefs() {
    std::vector<SettingDef> defs;

    auto t = [&](char const* key, char const* cat, char const* label, char const* desc, bool def) {
        SettingDef d;
        d.key = key;
        d.category = cat;
        d.label = label;
        d.description = desc;
        d.widget = WidgetKind::Toggle;
        d.defBool = def;
        defs.push_back(std::move(d));
    };
    auto sl = [&](char const* key, char const* cat, char const* label, char const* desc, int def, int mn, int mx, int step) {
        SettingDef d;
        d.key = key;
        d.category = cat;
        d.label = label;
        d.description = desc;
        d.widget = WidgetKind::Slider;
        d.defInt = def;
        d.minInt = mn;
        d.maxInt = mx;
        d.stepInt = step;
        defs.push_back(std::move(d));
    };
    auto ch = [&](char const* key, char const* cat, char const* label, char const* desc, char const* def,
                  std::vector<std::string> options) {
        SettingDef d;
        d.key = key;
        d.category = cat;
        d.label = label;
        d.description = desc;
        d.widget = WidgetKind::Choice;
        d.defStr = def;
        d.options = std::move(options);
        defs.push_back(std::move(d));
    };

    char const* G = "General";
    char const* A = "Appearance";
    char const* AN = "Animations";
    char const* GP = "Gameplay";
    char const* OV = "Overlay";
    char const* ST = "Statistics";
    char const* NO = "Notifications";
    char const* PF = "Performance";
    char const* AD = "Advanced";

    t("enabled", G, "Enable RUNFLOW", "Turn all tracking, notifications and the overlay on or off. Your saved data is kept.", true);
    t("launch-open-dashboard", G, "Open dashboard on launch", "Open the RUNFLOW dashboard automatically when the main menu loads.", false);
    ch("default-menu", G, "Default menu", "Which page the dashboard opens on.", "home", {"home", "statistics", "activity", "customize", "settings"});
    sl("ui-scale", G, "Interface scale", "Size of the RUNFLOW interface in percent.", 100, 70, 130, 5);

    ch("theme", A, "Theme", "Dark or light interface colours.", "dark", {"dark", "light"});
    ch("accent", A, "Accent colour", "Highlight colour used across the interface. Some accents unlock through achievements.", "flow",
       {"flow", "ocean", "emerald", "rose", "sunset", "gold", "ember", "aurora", "platinum"});
    ch("background-style", A, "Background style", "How panels and the window backdrop are drawn.", "gradient", {"solid", "gradient", "glass"});
    sl("panel-opacity", A, "Interface transparency", "Opacity of RUNFLOW panels in percent (lower is more transparent).", 94, 60, 100, 2);
    ch("corners", A, "Rounded corners", "Corner radius style for panels, cards and buttons.", "rounded", {"sharp", "rounded", "soft"});
    t("compact-mode", A, "Compact interface", "Reduce spacing and paddings to fit more content on screen.", false);
    ch("icon-style", A, "Icon style", "Tint used for interface icons.", "accent", {"accent", "mono", "soft"});
    ch("typography", A, "Typography", "Text sizing across RUNFLOW menus.", "standard", {"compact", "standard", "large"});

    t("animations-enabled", AN, "Enable animations", "Master switch for RUNFLOW animations.", true);
    sl("animation-speed", AN, "Animation speed", "Speed of RUNFLOW animations in percent.", 100, 50, 150, 10);
    t("menu-transitions", AN, "Menu transitions", "Animate page changes inside the dashboard.", true);
    t("panel-transitions", AN, "Panel transitions", "Animate opening panels and popups.", true);
    t("hover-effects", AN, "Hover and press effects", "Highlight buttons when hovered or pressed.", true);
    t("notification-animations", AN, "Notification animations", "Animate in-game notifications when they appear.", true);
    t("reduced-motion", AN, "Reduced motion", "Use minimal motion. Overrides the other animation settings.", false);

    t("track-attempts", GP, "Automatic attempt tracking", "Count every attempt in normal and practice mode.", true);
    t("track-progress", GP, "Automatic progress tracking", "Record personal bests, milestones and progress history.", true);
    t("pb-notifications", GP, "Personal best notifications", "Show a notification when you beat a personal best.", true);
    t("track-sessions", GP, "Session tracking", "Group attempts into sessions and keep session history.", true);
    t("track-practice", GP, "Practice tracking", "Track practice attempts, practice bests and checkpoints.", true);
    t("collect-stats", GP, "Statistics collection", "Save new gameplay data to your profile. Turn off to browse existing data without collecting more.", true);
    t("overlay-in-gameplay", GP, "Gameplay overlay", "Show the RUNFLOW overlay while you play.", true);

    t("overlay-enabled", OV, "Enable overlay", "Master switch for the in-game overlay.", true);
    ch("overlay-position", OV, "Overlay position", "Where the overlay sits on screen.", "top-left",
       {"top-left", "top-right", "top-center", "bottom-left", "bottom-right"});
    sl("overlay-scale", OV, "Overlay scale", "Size of the overlay in percent.", 100, 70, 130, 5);
    sl("overlay-opacity", OV, "Overlay transparency", "Opacity of the overlay in percent.", 88, 30, 100, 2);
    t("overlay-show-level", OV, "Show level name", "Show the level name in the overlay.", true);
    t("overlay-show-pb", OV, "Show personal best", "Show your personal best for the level.", true);
    t("overlay-show-session", OV, "Show session stats", "Show session best and attempt count.", true);
    t("overlay-show-consistency", OV, "Show consistency", "Show the live consistency score.", true);
    t("overlay-show-practice", OV, "Show practice info", "Show practice mode status and practice best.", true);
    t("overlay-hide-in-play", OV, "Auto-hide while playing", "Hide the overlay while actively playing. It appears again when you pause.", false);
    t("overlay-hide-in-menus", OV, "Auto-hide in menus", "Hide the overlay while the pause menu is open.", false);

    sl("history-max-sessions", ST, "Sessions to keep", "How many past sessions are stored.", 200, 50, 500, 25);
    sl("history-max-days", ST, "Days of history to keep", "How many days of daily statistics are stored.", 180, 30, 365, 5);
    t("session-comparisons", ST, "Session comparisons", "Compare sessions with the previous session on the same level.", true);
    ch("graph-style", ST, "Graph style", "How the progress graph is drawn.", "area", {"area", "line"});
    t("stats-include-practice", ST, "Include practice in statistics", "Include practice attempts in charts and totals.", true);

    t("notifications-enabled", NO, "Enable notifications", "Show RUNFLOW notifications for bests, milestones and achievements.", true);
    ch("notification-position", NO, "Notification position", "Where notifications appear on screen.", "top-right",
       {"top-right", "top-left", "top-center", "bottom-left", "bottom-right"});
    sl("notification-duration", NO, "Notification duration", "How long a notification stays on screen in seconds.", 4, 2, 8, 1);
    t("milestone-notifications", NO, "Milestone notifications", "Notify when you reach 10%, 20% ... 90% for the first time.", true);
    t("achievement-notifications", NO, "Achievement notifications", "Notify when you unlock a RUNFLOW achievement.", true);
    t("completion-notifications", NO, "Completion notifications", "Notify when you complete a level for the first time.", true);
    t("goal-notifications", NO, "Goal notifications", "Notify when a personal goal is reached.", true);
    t("notification-sound", NO, "Notification sounds", "Play a sound effect with notifications.", true);

    ch("performance-preset", PF, "Performance preset", "Apply a group of performance settings at once.", "auto", {"auto", "low", "medium", "high"});
    t("lightweight-mode", PF, "Lightweight rendering", "Simpler charts and panels with fewer nodes and no shadows.", false);
    t("reduce-effects", PF, "Reduce visual effects", "Turn off glow, gradients and glass effects.", false);
    ch("update-frequency", PF, "Overlay update frequency", "How often the overlay refreshes while playing.", "normal", {"low", "normal", "high"});
    ch("autosave-mode", PF, "Autosave timing", "When RUNFLOW writes your profile to disk.", "balanced", {"instant", "balanced", "lazy"});
    t("overlay-lite", PF, "Performance overlay mode", "Compact overlay that only shows your best and session best.", false);

    t("debug-info", AD, "Show debug information", "Show diagnostic details on the Advanced settings page.", false);
    t("debug-logging", AD, "Debug logging", "Write detailed RUNFLOW events to the Geode log.", false);

    return defs;
}

} // namespace

std::vector<SettingDef> const& settingDefs() {
    static std::vector<SettingDef> const defs = buildDefs();
    return defs;
}

SettingDef const* findSetting(std::string const& key) {
    for (auto const& d : settingDefs()) {
        if (d.key == key) return &d;
    }
    return nullptr;
}

std::vector<std::string> const& settingCategories() {
    static std::vector<std::string> const cats = {
        "General", "Appearance", "Animations", "Gameplay", "Overlay", "Statistics", "Notifications", "Performance", "Advanced",
    };
    return cats;
}

void Config::reload() {
    m_bools.clear();
    m_ints.clear();
    m_strs.clear();
    auto* mod = Mod::get();
    for (auto const& d : settingDefs()) {
        switch (d.widget) {
            case WidgetKind::Toggle:
                m_bools[d.key] = mod->getSettingValue<bool>(d.key);
                break;
            case WidgetKind::Slider:
                m_ints[d.key] = static_cast<int>(mod->getSettingValue<int64_t>(d.key));
                break;
            case WidgetKind::Choice:
                m_strs[d.key] = mod->getSettingValue<std::string>(d.key);
                break;
        }
    }
    bump();
}

bool Config::b(std::string const& key) const {
    auto it = m_bools.find(key);
    if (it != m_bools.end()) return it->second;
    if (auto* d = findSetting(key)) return d->defBool;
    return false;
}

int Config::i(std::string const& key) const {
    auto it = m_ints.find(key);
    if (it != m_ints.end()) return it->second;
    if (auto* d = findSetting(key)) return d->defInt;
    return 0;
}

std::string const& Config::s(std::string const& key) const {
    static std::string const empty;
    auto it = m_strs.find(key);
    if (it != m_strs.end()) return it->second;
    if (auto* d = findSetting(key)) return d->defStr;
    return empty;
}

void Config::setBool(std::string const& key, bool value) {
    if (auto* d = findSetting(key); !d || d->widget != WidgetKind::Toggle) return;
    (void)Mod::get()->setSettingValue<bool>(key, value);
    m_bools[key] = value;
    bump();
}

void Config::setInt(std::string const& key, int value) {
    auto* d = findSetting(key);
    if (!d || d->widget != WidgetKind::Slider) return;
    value = std::clamp(value, d->minInt, d->maxInt);
    if (d->stepInt > 0) {
        int steps = (value - d->minInt + d->stepInt / 2) / d->stepInt;
        value = std::clamp(d->minInt + steps * d->stepInt, d->minInt, d->maxInt);
    }
    (void)Mod::get()->setSettingValue<int64_t>(key, value);
    m_ints[key] = value;
    bump();
}

void Config::setString(std::string const& key, std::string const& value) {
    auto* d = findSetting(key);
    if (!d || d->widget != WidgetKind::Choice) return;
    if (std::find(d->options.begin(), d->options.end(), value) == d->options.end()) return;
    (void)Mod::get()->setSettingValue<std::string>(key, value);
    m_strs[key] = value;
    bump();
}

void Config::cycleChoice(std::string const& key, int direction) {
    auto* d = findSetting(key);
    if (!d || d->widget != WidgetKind::Choice || d->options.empty()) return;
    auto const& cur = s(key);
    int idx = 0;
    for (size_t k = 0; k < d->options.size(); ++k) {
        if (d->options[k] == cur) {
            idx = static_cast<int>(k);
            break;
        }
    }
    int n = static_cast<int>(d->options.size());
    idx = ((idx + direction) % n + n) % n;
    setString(key, d->options[static_cast<size_t>(idx)]);
}

void Config::setIntStep(std::string const& key, int steps) {
    auto* d = findSetting(key);
    if (!d || d->widget != WidgetKind::Slider) return;
    setInt(key, i(key) + steps * d->stepInt);
}

void Config::resetSetting(std::string const& key) {
    auto* d = findSetting(key);
    if (!d) return;
    switch (d->widget) {
        case WidgetKind::Toggle: setBool(key, d->defBool); break;
        case WidgetKind::Slider: setInt(key, d->defInt); break;
        case WidgetKind::Choice: setString(key, d->defStr); break;
    }
}

void Config::resetAll() {
    for (auto const& d : settingDefs()) resetSetting(d.key);
}

bool Config::isDefault(std::string const& key) const {
    auto* d = findSetting(key);
    if (!d) return true;
    switch (d->widget) {
        case WidgetKind::Toggle: return b(key) == d->defBool;
        case WidgetKind::Slider: return i(key) == d->defInt;
        case WidgetKind::Choice: return s(key) == d->defStr;
    }
    return true;
}

float Config::animDuration(float base) const {
    if (!animated()) return 0.0f;
    float speed = static_cast<float>(std::clamp(i("animation-speed"), 50, 150)) / 100.0f;
    if (b("reduced-motion")) return std::min(base, 0.08f);
    return base / speed;
}

double Config::tickInterval() const {
    auto const& freq = s("update-frequency");
    if (freq == "low") return 1.0;
    if (freq == "high") return 0.25;
    return 0.5;
}

float Config::textMul() const {
    auto const& ty = s("typography");
    if (ty == "compact") return 0.92f;
    if (ty == "large") return 1.10f;
    return 1.0f;
}

} // namespace runflow
