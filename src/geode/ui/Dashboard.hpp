#pragma once

#include <Geode/Geode.hpp>
#include <functional>
#include <string>

namespace runflow::ui {

/// Opens the RUNFLOW dashboard on the given page
/// ("home", "statistics", "activity", "customize", "settings").
void openDashboard(std::string const& page);

/// Small pill button in RUNFLOW's style for the main menu and pause menu.
CCMenuItemSpriteExtra* makeSmallGameButton(std::string const& label, std::function<void()> onClick);

} // namespace runflow::ui
