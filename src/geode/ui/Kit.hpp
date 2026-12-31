#pragma once

#include "../../core/Themes.hpp"
#include "../Settings.hpp"

#include <Geode/Geode.hpp>
#include <functional>
#include <string>
#include <vector>

namespace runflow {

class RunflowHud;

namespace ui {

namespace cc = cocos2d;
using namespace cocos2d;
using namespace geode::prelude;

constexpr char const* kModId = "laithseeed.runflow";
constexpr float kFontPx = 40.0f;

std::string resPath(std::string const& file);
int64_t nowMs();

/// Snapshot of the current theme palette.
rf::Palette pal();

ccColor3B c3(rf::Rgb rgb);
ccColor4B c4(rf::Rgb rgb, int alpha);
rf::Rgb mix(rf::Rgb a, rf::Rgb b, float t);
rf::Rgb lighten(rf::Rgb c, float t);
rf::Rgb darken(rf::Rgb c, float t);

// --------------------------------------------------------------------------- surfaces

/// Rounded 9-slice. Small elements always use the compact corner texture so insets fit.
cocos2d::extension::CCScale9Sprite* roundRect(CCSize size, rf::Rgb color, int alpha, bool smallEl = false);
/// Panel opacity derived from the interface transparency setting.
int surfaceAlpha(float alpha = 1.0f);
/// Soft drop shadow sprite sized for a panel (centre anchored).
cocos2d::extension::CCScale9Sprite* shadowFor(CCSize size, int spread = 14);

// --------------------------------------------------------------------------- text

/// Inter label scaled to `pxSize` design pixels. Falls back to GD fonts for missing glyphs.
geode::Label* label(std::string const& text, float pxSize, rf::Rgb color, bool heading = false, float maxWidth = 0.0f);
/// Thin divider bar (left anchored).
cocos2d::CCNode* divider(CCSize size);

// --------------------------------------------------------------------------- icons

CCSprite* icon(std::string const& name, float sizePx, rf::Rgb color, int alpha = 255);
/// Icon tinted according to the icon style setting.
CCSprite* iconAccent(std::string const& name, float sizePx);

// --------------------------------------------------------------------------- controls

enum class Btn { Primary, Secondary, Ghost, Danger };

CCMenuItemSpriteExtra* button(CCMenu* menu, std::string const& text, Btn style, CCSize size, std::function<void()> onClick,
                              std::string iconName = "", float fontSize = 15.0f);
CCMenuItemSpriteExtra* iconButton(CCMenu* menu, std::string const& iconName, float sizePx, std::function<void()> onClick,
                                  bool danger = false);
CCMenuItemSpriteExtra* toggleSwitch(CCMenu* menu, bool initial, std::function<void(bool)> onChange);
CCMenuItemSpriteExtra* chipCycler(CCMenu* menu, std::vector<std::string> options, std::string current,
                                  std::function<void(std::string)> onChange, float width, float height = 26.0f);
geode::SliderNode* slider(CCNode* parent, float width, int value, int minV, int maxV, int step, std::function<void(int)> onChange,
                          std::function<void(int)> onRelease = {});

/// Scroll area. It is added to `parent`; position it by its centre.
geode::ScrollLayer* scrollArea(CCNode* parent, CCSize size);
/// Finalises a scroll area after children were placed with bottom-up coordinates.
void finishScroll(geode::ScrollLayer* scroll, CCSize viewSize, float contentHeight);

// --------------------------------------------------------------------------- composite blocks

/// Card container (anchored bottom-left) with background and optional shadow.
CCNode* card(CCSize size, bool highlight = false, bool withShadow = true);
/// Empty state block (icon, title, hint) inside the given box (anchored bottom-left).
CCNode* emptyState(std::string const& iconName, std::string const& title, std::string const& hint, CCSize box);
/// Subtle enter animation (scale + slight slide). Does nothing when animations are off.
void animateIn(CCNode* node, bool fromRight = false);
/// Soft accent glow behind hero elements.
CCNode* glowSprite(CCSize size, rf::Rgb color, int alpha);

// --------------------------------------------------------------------------- text metrics

/// Typography multiplier (compact / standard / large).
float pxMul();
/// Spacing multiplier (compact interface mode).
float density();

} // namespace ui
} // namespace runflow
