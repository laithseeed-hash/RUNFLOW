#pragma once

#include "../core/Themes.hpp"

#include <map>
#include <string>
#include <vector>

namespace runflow {

enum class WidgetKind { Toggle, Slider, Choice };

struct SettingDef {
    std::string key;
    std::string category;
    std::string label;
    std::string description;
    WidgetKind widget = WidgetKind::Toggle;
    bool defBool = false;
    int defInt = 0;
    int minInt = 0;
    int maxInt = 0;
    int stepInt = 1;
    std::string defStr;
    std::vector<std::string> options;
};

std::vector<SettingDef> const& settingDefs();
SettingDef const* findSetting(std::string const& key);
std::vector<std::string> const& settingCategories();

/// Live view of the Geode mod settings. Every value is read from / written to
/// Geode's settings store, so changes persist and also show up in Geode's mod
/// settings page.
class Config {
public:
    void reload();

    bool b(std::string const& key) const;
    int i(std::string const& key) const;
    std::string const& s(std::string const& key) const;

    void setBool(std::string const& key, bool value);
    void setInt(std::string const& key, int value);
    void setString(std::string const& key, std::string const& value);
    void setIntStep(std::string const& key, int steps); // cycle through options
    void cycleChoice(std::string const& key, int direction = 1);

    void resetSetting(std::string const& key);
    void resetAll();

    bool isDefault(std::string const& key) const;
    int revision() const { return m_revision; }

    // Derived helpers used across the mod.
    bool isEnabled() const { return b("enabled"); }
    bool animated() const { return b("animations-enabled") && !b("reduced-motion"); }
    /// base duration in seconds adjusted for the user's animation settings. 0 when animations are off.
    float animDuration(float base) const;
    double tickInterval() const;
    float textMul() const;
    std::string const& cornerKey() const { return s("corners"); }

private:
    std::map<std::string, bool> m_bools;
    std::map<std::string, int> m_ints;
    std::map<std::string, std::string> m_strs;
    int m_revision = 0;
    void bump() { ++m_revision; }
};

} // namespace runflow
