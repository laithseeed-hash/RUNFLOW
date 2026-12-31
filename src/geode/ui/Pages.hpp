#pragma once

#include "Kit.hpp"

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace runflow::ui {

constexpr float kPageW = 812.0f;
constexpr float kPageH = 528.0f;

struct PageHost {
    std::function<void(std::string const&)> openPage;
    std::function<void()> rebuild; // rebuilds the whole dashboard (visual settings changed)
    std::function<void()> refresh; // rebuilds the current page
    std::weak_ptr<bool> alive;     // guards deferred work after the dashboard closed
};

/// Runs a callback on the main thread on the next tick (safe place to rebuild UI from a button handler).
void defer(std::function<void()> fn);
/// Rebuilds the whole dashboard after the current button handler returns.
void deferRebuild(PageHost const& host);
/// Rebuilds the current page after the current button handler returns.
void deferRefresh(PageHost const& host);
/// Call after changing a setting: notifies the runtime (HUD, store options) and, when the change
/// affects how the dashboard is drawn, rebuilds it on the next tick.
void settingChanged(PageHost const& host, bool visual);

/// IDs of the dashboard widgets, in default order.
std::vector<std::string> const& widgetIds();
std::string widgetTitle(std::string const& id);

void buildHomePage(CCNode* page, PageHost host);
void buildStatsPage(CCNode* page, PageHost host);
void buildActivityPage(CCNode* page, PageHost host);
void buildCustomizePage(CCNode* page, PageHost host);
void buildSettingsPage(CCNode* page, PageHost host);

} // namespace runflow::ui
