#include "Pages.hpp"

#include "../Runtime.hpp"
#include "../../core/Analytics.hpp"

#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace runflow::ui {

namespace {

void sectionTitle(CCNode* card, float w, float h, std::string const& iconName, std::string const& title, std::string const& note = "") {
    auto p = pal();
    if (auto* ic = icon(iconName, 16.0f, p.accent, 255)) {
        ic->setPosition({24.0f, h - 26.0f});
        card->addChild(ic, 2);
    }
    if (auto* l = label(title, 15.5f, p.text, true, 0.0f)) {
        l->setAnchorPoint({0.0f, 0.5f});
        l->setPosition({40.0f, h - 26.0f});
        card->addChild(l, 2);
    }
    if (!note.empty()) {
        if (auto* n = label(note, 11.0f, p.faint, false, w * 0.5f)) {
            n->setAnchorPoint({1.0f, 0.5f});
            n->setPosition({w - 22.0f, h - 26.0f});
            card->addChild(n, 2);
        }
    }
}

void rowTexts(CCNode* card, float x, float cy, float colW, std::string const& title, std::string const& desc) {
    auto p = pal();
    if (auto* t = label(title, 13.0f, p.text, false, colW - 150.0f)) {
        t->setAnchorPoint({0.0f, 0.5f});
        t->setPosition({x, cy + 7.0f});
        card->addChild(t, 2);
    }
    if (auto* d = label(desc, 10.6f, p.muted, false, colW - 150.0f)) {
        d->setAnchorPoint({0.0f, 0.5f});
        d->setPosition({x, cy - 9.0f});
        card->addChild(d, 2);
    }
}

std::string widgetIconOf(std::string const& id) {
    if (id == "stats") return "stats";
    if (id == "bests") return "trophy";
    if (id == "recent") return "clock";
    if (id == "session") return "bolt";
    if (id == "achievements") return "star";
    if (id == "goals") return "target";
    if (id == "milestones") return "flag";
    return "spark";
}

std::string prettyOption(std::string txt) {
    if (!txt.empty() && txt[0] >= 'a' && txt[0] <= 'z') txt[0] = static_cast<char>(txt[0] - 'a' + 'A');
    for (auto& ch : txt) {
        if (ch == '-') ch = ' ';
    }
    return txt;
}

// --------------------------------------------------------------------------- theme card

CCNode* makeThemeCard(bool darkMode, float w, float h, bool selected, std::function<void()> onClick) {
    auto p = pal();
    rf::Rgb bg = darkMode ? rf::Rgb{15, 18, 28} : rf::Rgb{248, 250, 254};
    rf::Rgb fg = darkMode ? rf::Rgb{238, 242, 250} : rf::Rgb{18, 24, 38};
    rf::Rgb muted = darkMode ? rf::Rgb{130, 140, 164} : rf::Rgb{110, 120, 140};
    auto* container = CCNode::create();
    container->setContentSize({w, h});
    container->setAnchorPoint({0.5f, 0.5f});
    if (selected) {
        if (auto* ring = roundRect({w + 2.0f, h + 2.0f}, p.accent, 255, true)) {
            ring->setPosition({w * 0.5f, h * 0.5f});
            container->addChild(ring, 0);
        }
    }
    if (auto* border = roundRect({w, h}, selected ? bg : p.border, 255, true)) {
        border->setPosition({w * 0.5f, h * 0.5f});
        container->addChild(border, 1);
    }
    if (auto* fill = roundRect({w - 2.0f, h - 2.0f}, bg, 255, true)) {
        fill->setPosition({w * 0.5f, h * 0.5f});
        container->addChild(fill, 2);
    }
    if (auto* swatch = roundRect({34.0f, 34.0f}, darkMode ? rf::Rgb{30, 35, 52} : rf::Rgb{224, 230, 242}, 255, true)) {
        swatch->setPosition({28.0f, h * 0.5f});
        container->addChild(swatch, 3);
    }
    if (auto* aa = label("Aa", 12.0f, fg, true, 0.0f)) {
        aa->setAnchorPoint({0.5f, 0.5f});
        aa->setPosition({28.0f, h * 0.5f});
        container->addChild(aa, 4);
    }
    if (auto* name = label(darkMode ? "Dark" : "Light", 13.5f, fg, true, w - 86.0f)) {
        name->setAnchorPoint({0.0f, 0.5f});
        name->setPosition({54.0f, h * 0.5f + 9.0f});
        container->addChild(name, 4);
    }
    if (auto* sub = label(darkMode ? "Deep slate" : "Soft daylight", 10.2f, muted, false, w - 86.0f)) {
        sub->setAnchorPoint({0.0f, 0.5f});
        sub->setPosition({54.0f, h * 0.5f - 8.0f});
        container->addChild(sub, 4);
    }
    if (selected) {
        if (auto* chk = icon("check", 14.0f, p.accent, 255)) {
            chk->setPosition({w - 16.0f, h * 0.5f});
            container->addChild(chk, 5);
        }
    }
    auto* item = CCMenuItemExt::createSpriteExtra(container, [onClick = std::move(onClick)](CCMenuItemSpriteExtra*) {
        if (onClick) onClick();
    });
#if defined(GEODE_IS_WINDOWS) || defined(GEODE_IS_MACOS)
    if (item) item->useAnimationType(runtime().cfg().b("hover-effects") ? MenuAnimationType::Scale : MenuAnimationType::Move);
#endif
    return item;
}

// --------------------------------------------------------------------------- widget row

CCNode* makeWidgetRow(CCNode* parent, CCMenu* menu, float x, float y, float w, std::string const& id, int index, int total,
                      PageHost const& host) {
    auto p = pal();
    auto& profile = runtime().store().profile;
    auto& cfg = runtime().cfg();
    const float h = 38.0f;
    float cy = y + h * 0.5f;
    if (auto* bg = roundRect({w, h}, p.light ? rf::Rgb{244, 247, 252} : rf::Rgb{22, 26, 38}, 210, true)) {
        bg->setPosition({x + w * 0.5f, cy});
        parent->addChild(bg, 1);
    }
    if (auto* ic = icon(widgetIconOf(id), 15.0f, p.accent, 255)) {
        ic->setPosition({x + 24.0f, cy});
        parent->addChild(ic, 2);
    }
    if (auto* l = label(widgetTitle(id), 13.0f, p.text, false, w - 220.0f)) {
        l->setAnchorPoint({0.0f, 0.5f});
        l->setPosition({x + 40.0f, cy});
        parent->addChild(l, 2);
    }
    bool hidden = std::find(profile.layout.hidden.begin(), profile.layout.hidden.end(), id) != profile.layout.hidden.end();
    if (auto* state = label(hidden ? "Hidden" : "Visible", 11.0f, hidden ? p.faint : p.good, false, 0.0f)) {
        state->setAnchorPoint({1.0f, 0.5f});
        state->setPosition({x + w - 118.0f, cy});
        parent->addChild(state, 2);
    }
    // up / down
    auto* up = iconButton(menu, "up", 24.0f, [host, id]() {
        auto& lay = runtime().store().profile.layout;
        auto it = std::find(lay.widgets.begin(), lay.widgets.end(), id);
        if (it == lay.widgets.end() || it == lay.widgets.begin()) return;
        std::iter_swap(it, it - 1);
        runtime().markDirty();
        deferRefresh(host);
    });
    if (up) {
        up->setPosition({x + w - 84.0f, cy});
        up->setOpacity(static_cast<GLubyte>(index == 0 ? 90 : 255));
    }
    auto* down = iconButton(menu, "down", 24.0f, [host, id]() {
        auto& lay = runtime().store().profile.layout;
        auto it = std::find(lay.widgets.begin(), lay.widgets.end(), id);
        if (it == lay.widgets.end() || it + 1 == lay.widgets.end()) return;
        std::iter_swap(it, it + 1);
        runtime().markDirty();
        deferRefresh(host);
    });
    if (down) {
        down->setPosition({x + w - 54.0f, cy});
        down->setOpacity(static_cast<GLubyte>(index == total - 1 ? 90 : 255));
    }
    // visibility toggle
    auto& hiddenRef = runtime().store().profile.layout.hidden;
    (void)cfg;
    auto* tg = toggleSwitch(menu, !hidden, [host, id](bool on) {
        auto& lay = runtime().store().profile.layout;
        auto it = std::find(lay.hidden.begin(), lay.hidden.end(), id);
        if (on) {
            if (it != lay.hidden.end()) lay.hidden.erase(it);
        } else if (it == lay.hidden.end()) {
            lay.hidden.push_back(id);
        }
        runtime().markDirty();
        deferRefresh(host);
    });
    if (tg) tg->setPosition({x + w - 27.0f, cy});
    (void)hiddenRef;
    return nullptr;
}

} // namespace

void buildCustomizePage(CCNode* page, PageHost host) {
    auto p = pal();
    auto& rt = runtime();
    auto& cfg = rt.cfg();
    auto& profile = rt.store().profile;
    const float M = 24.0f;
    const float W = kPageW - M * 2.0f;
    const float viewH = kPageH - 14.0f;

    auto* scroll = scrollArea(page, {W, viewH});
    if (!scroll) return;
    scroll->setPosition({M + W * 0.5f, 4.0f + viewH * 0.5f});

    std::vector<CCNode*> cards;
    std::vector<float> heights;
    const float gap = 14.0f;

    auto addCard = [&](float h) {
        auto* c = card({W, h}, false, true);
        cards.push_back(c);
        heights.push_back(h);
        return c;
    };

    auto* menu = CCMenu::create();
    menu->setPosition({0.0f, 0.0f});

    // ------------------------------------------------------------------ Theme
    {
        const float h = 232.0f;
        auto* c = addCard(h);
        sectionTitle(c, W, h, "customize", "Theme", "Preview updates instantly");
        bool light = cfg.s("theme") == "light";

        auto* darkItem = makeThemeCard(true, 150.0f, 66.0f, !light, [host]() {
            if (runtime().cfg().s("theme") == "dark") return;
            runtime().cfg().setString("theme", "dark");
            settingChanged(host, true);
        });
        auto* lightItem = makeThemeCard(false, 150.0f, 66.0f, light, [host]() {
            if (runtime().cfg().s("theme") == "light") return;
            runtime().cfg().setString("theme", "light");
            settingChanged(host, true);
        });
        if (darkItem) darkItem->setPosition({20.0f + 75.0f, h - 112.0f});
        if (lightItem) lightItem->setPosition({182.0f + 75.0f, h - 112.0f});
        if (darkItem) menu->addChild(darkItem);
        if (lightItem) menu->addChild(lightItem);

        auto const& accId = cfg.s("accent");
        auto const* accDef = rf::findAccent(accId);
        if (auto* al = label("Accent colour", 13.0f, p.text, false, 0.0f)) {
            al->setAnchorPoint({0.0f, 0.5f});
            al->setPosition({360.0f, h - 64.0f});
            c->addChild(al, 2);
        }
        if (auto* cur = label(accDef ? accDef->name : accId, 13.0f, p.accent, true, 0.0f)) {
            cur->setAnchorPoint({1.0f, 0.5f});
            cur->setPosition({W - 24.0f, h - 64.0f});
            c->addChild(cur, 2);
        }

        auto const& accs = rf::accents();
        float sx = 380.0f;
        const float step = 42.0f;
        const float sy = h - 100.0f;
        for (auto const& a : accs) {
            bool selected = a.id == accId;
            bool unlocked = rf::isAccentUnlocked(profile, a);
            auto* container = CCNode::create();
            container->setContentSize({38.0f, 38.0f});
            container->setAnchorPoint({0.5f, 0.5f});
            if (selected) {
                if (auto* ring = roundRect({38.0f, 38.0f}, p.text, 210, true)) {
                    ring->setPosition({19.0f, 19.0f});
                    container->addChild(ring, 0);
                }
            }
            if (auto* sw = roundRect({32.0f, 32.0f}, a.color, unlocked ? 255 : 80, true)) {
                sw->setPosition({19.0f, 19.0f});
                container->addChild(sw, 1);
            }
            if (auto* dot = roundRect({10.0f, 10.0f}, a.color2, unlocked ? 255 : 70, true)) {
                dot->setPosition({19.0f, 19.0f});
                container->addChild(dot, 2);
            }
            if (!unlocked) {
                if (auto* lk = icon("lock", 14.0f, rf::Rgb{255, 255, 255}, 235)) {
                    lk->setPosition({19.0f, 19.0f});
                    container->addChild(lk, 3);
                }
            } else if (selected) {
                if (auto* ck = icon("check", 14.0f, rf::Rgb{255, 255, 255}, 255)) {
                    ck->setPosition({19.0f, 19.0f});
                    container->addChild(ck, 3);
                }
            }
            std::string id = a.id;
            auto* item = CCMenuItemExt::createSpriteExtra(container, [host, id](CCMenuItemSpriteExtra*) {
                auto& profile2 = runtime().store().profile;
                auto const* def = rf::findAccent(id);
                if (!def) return;
                if (!rf::isAccentUnlocked(profile2, *def)) {
                    Notification::create(std::string("Locked accent: ") + def->unlockHint, NotificationIcon::Info, 2.4f)->show();
                    return;
                }
                runtime().cfg().setString("accent", id);
                settingChanged(host, true);
            });
            if (item) {
#if defined(GEODE_IS_WINDOWS) || defined(GEODE_IS_MACOS)
                item->useAnimationType(cfg.b("hover-effects") ? MenuAnimationType::Scale : MenuAnimationType::Move);
#endif
                item->setPosition({sx + static_cast<float>(&a - accs.data()) * step, sy});
                menu->addChild(item);
            }
        }

        std::string hint;
        rf::Rgb hintCol = p.muted;
        if (accDef) {
            if (accDef->unlockAchievement.empty()) {
                hint = std::string(accDef->name) + " is available to everyone.";
            } else {
                auto it = profile.achievements.find(accDef->unlockAchievement);
                bool got = it != profile.achievements.end() && it->second.unlocked;
                if (got) {
                    hint = std::string("Reward unlocked: ") + accDef->name + ".";
                    hintCol = p.good;
                } else {
                    hint = std::string("Locked. Unlock: ") + accDef->unlockHint + ".";
                    hintCol = p.warn;
                }
            }
        }
        if (auto* hl = label(hint, 11.0f, hintCol, false, W - 384.0f)) {
            hl->setAnchorPoint({0.0f, 0.5f});
            hl->setPosition({360.0f, h - 134.0f});
            c->addChild(hl, 2);
        }
        if (auto* nl = label("Dark and light themes use the same accent, so every colour combination works.", 11.0f, p.faint, false, W - 384.0f)) {
            nl->setAnchorPoint({0.0f, 0.5f});
            nl->setPosition({360.0f, h - 154.0f});
            c->addChild(nl, 2);
        }
    }

    // ------------------------------------------------------------------ Interface
    {
        const float h = 254.0f;
        auto* c = addCard(h);
        sectionTitle(c, W, h, "customize", "Interface");
        const float colW = (W - 40.0f - 24.0f) * 0.5f;
        const float x1 = 20.0f;
        const float x2 = 20.0f + colW + 24.0f;
        const float rowStart = h - 60.0f;
        const float rowStep = 54.0f;

        struct ChoiceRow {
            char const* key;
            char const* title;
            char const* desc;
            int col;
            int row;
        };
        ChoiceRow choiceRows[] = {
            {"background-style", "Background style", "Solid, gradient or glass panels.", 0, 0},
            {"corners", "Rounded corners", "Corner radius style.", 0, 1},
            {"icon-style", "Icon style", "How interface icons are tinted.", 0, 2},
            {"typography", "Typography", "Text size across the menus.", 0, 3},
        };
        for (auto const& r : choiceRows) {
            float x = r.col == 0 ? x1 : x2;
            float cy = rowStart - static_cast<float>(r.row) * rowStep;
            rowTexts(c, x, cy, colW, r.title, r.desc);
            auto* def = findSetting(r.key);
            if (!def) continue;
            std::string key = r.key;
            auto* chip = chipCycler(menu, def->options, cfg.s(key), [host, key](std::string val) {
                runtime().cfg().setString(key, val);
                settingChanged(host, true);
            }, 130.0f, 26.0f);
            if (chip) chip->setPosition({x + colW - 65.0f, cy});
        }

        // sliders, col 2
        struct SliderRow {
            char const* key;
            char const* title;
            char const* desc;
            int row;
            char const* suffix;
        };
        SliderRow sliderRows[] = {
            {"panel-opacity", "Interface transparency", "Panel opacity in percent.", 0, "%"},
            {"ui-scale", "Interface scale", "Overall size of RUNFLOW menus.", 1, "%"},
        };
        for (auto const& r : sliderRows) {
            float x = x2;
            float cy = rowStart - static_cast<float>(r.row) * rowStep;
            rowTexts(c, x, cy, colW, r.title, r.desc);
            std::string key = r.key;
            auto* val = label(std::to_string(cfg.i(key)) + r.suffix, 12.5f, p.accent, true, 40.0f);
            if (val) {
                val->setAnchorPoint({1.0f, 0.5f});
                val->setPosition({x + colW, cy});
                c->addChild(val, 3);
            }
            auto* def = findSetting(key);
            if (!def) continue;
            auto* sl = slider(c, 120.0f, cfg.i(key), def->minInt, def->maxInt, def->stepInt,
                              [key, val, suffix = r.suffix](int v) {
                                  runtime().cfg().setInt(key, v);
                                  if (val) val->setText(std::to_string(v) + suffix);
                              },
                              [host](int) { settingChanged(host, true); });
            if (sl) sl->setPosition({x + colW - 46.0f - 60.0f, cy});
        }

        // toggles, col 2
        {
            float x = x2;
            float cy = rowStart - 2.0f * rowStep;
            rowTexts(c, x, cy, colW, "Compact interface", "Tighter spacing in dense lists.");
            auto* tg = toggleSwitch(menu, cfg.b("compact-mode"), [host](bool on) {
                runtime().cfg().setBool("compact-mode", on);
                settingChanged(host, true);
            });
            if (tg) tg->setPosition({x + colW - 23.0f, cy});
        }
    }

    // ------------------------------------------------------------------ Animations
    {
        const float h = 254.0f;
        auto* c = addCard(h);
        sectionTitle(c, W, h, "bolt", "Animations");
        const float colW = (W - 40.0f - 24.0f) * 0.5f;
        const float x1 = 20.0f;
        const float x2 = 20.0f + colW + 24.0f;
        const float rowStart = h - 60.0f;
        const float rowStep = 54.0f;

        struct ToggleRow {
            char const* key;
            char const* title;
            char const* desc;
            int col;
            int row;
        };
        ToggleRow toggles[] = {
            {"animations-enabled", "Enable animations", "Master switch for all motion.", 0, 0},
            {"menu-transitions", "Menu transitions", "Slide pages in when you switch menus.", 0, 1},
            {"panel-transitions", "Panel transitions", "Animate panels and popups as they open.", 0, 2},
            {"hover-effects", "Hover and press effects", "Scale buttons on hover and press.", 0, 3},
            {"notification-animations", "Notification animations", "Slide notifications in game.", 1, 0},
            {"reduced-motion", "Reduced motion", "Minimal motion, overrides other options.", 1, 1},
        };
        for (auto const& r : toggles) {
            float x = r.col == 0 ? x1 : x2;
            float cy = rowStart - static_cast<float>(r.row) * rowStep;
            rowTexts(c, x, cy, colW, r.title, r.desc);
            std::string key = r.key;
            auto* tg = toggleSwitch(menu, cfg.b(key), [host, key](bool on) {
                runtime().cfg().setBool(key, on);
                settingChanged(host, true);
            });
            if (tg) tg->setPosition({x + colW - 23.0f, cy});
        }
        // animation speed slider (col 2, row 2)
        {
            float x = x2;
            float cy = rowStart - 2.0f * rowStep;
            rowTexts(c, x, cy, colW, "Animation speed", "Speed of all RUNFLOW animations.");
            auto* val = label(std::to_string(cfg.i("animation-speed")) + "%", 12.5f, p.accent, true, 40.0f);
            if (val) {
                val->setAnchorPoint({1.0f, 0.5f});
                val->setPosition({x + colW, cy});
                c->addChild(val, 3);
            }
            auto* sl = slider(c, 120.0f, cfg.i("animation-speed"), 50, 150, 10,
                              [val](int v) {
                                  runtime().cfg().setInt("animation-speed", v);
                                  if (val) val->setText(std::to_string(v) + "%");
                              },
                              [host](int) { settingChanged(host, true); });
            if (sl) sl->setPosition({x + colW - 46.0f - 60.0f, cy});
        }
        // reduced motion note (col 2, row 3)
        {
            float x = x2;
            float cy = rowStart - 3.0f * rowStep;
            if (auto* n = label("Reduced motion keeps only short fades. When animations are off, everything appears instantly.", 10.6f, p.faint, false, colW - 8.0f)) {
                n->setAnchorPoint({0.0f, 0.5f});
                n->setPosition({x, cy});
                c->addChild(n, 2);
            }
        }
    }

    // ------------------------------------------------------------------ Dashboard widgets
    {
        const int total = static_cast<int>(rt.store().profile.layout.widgets.size());
        const float presetH = 36.0f;
        const float rowH = 40.0f;
        const float h = 26.0f + 22.0f + presetH + 12.0f + static_cast<float>(total) * rowH + 10.0f;
        auto* c = addCard(h);
        sectionTitle(c, W, h, "home", "Dashboard widgets", "Order and visibility are saved to your profile");

        struct Preset {
            char const* label;
            std::vector<std::string> widgets;
            std::vector<std::string> hidden;
        };
        std::vector<Preset> presets = {
            {"Balanced", {"stats", "bests", "recent", "session", "achievements", "goals", "milestones", "shortcuts"}, {}},
            {"Minimal", {"stats", "session", "goals", "shortcuts"}, {"bests", "recent", "achievements", "milestones"}},
            {"Progress focus", {"stats", "bests", "recent", "milestones", "goals", "session", "achievements", "shortcuts"}, {}},
        };
        float py = h - 26.0f - 22.0f - presetH * 0.5f;
        float px = 20.0f;
        for (auto const& preset : presets) {
            std::vector<std::string> ws = preset.widgets;
            std::vector<std::string> hs = preset.hidden;
            auto* b = button(menu, preset.label, Btn::Secondary, {128.0f, 30.0f}, [host, ws, hs]() {
                auto& lay = runtime().store().profile.layout;
                lay.widgets = ws;
                lay.hidden = hs;
                runtime().markDirty();
                deferRefresh(host);
            });
            if (b) b->setPosition({px + 64.0f, py});
            px += 128.0f + 10.0f;
        }
        if (auto* pl = label("Presets replace the current widget layout.", 10.6f, p.faint, false, 220.0f)) {
            pl->setAnchorPoint({0.0f, 0.5f});
            pl->setPosition({px + 4.0f, py});
            c->addChild(pl, 2);
        }

        float ry = h - 26.0f - 22.0f - presetH - 12.0f;
        auto& widgets = rt.store().profile.layout.widgets;
        for (int i = 0; i < total; ++i) {
            std::string id = widgets[static_cast<size_t>(i)];
            makeWidgetRow(c, menu, 20.0f, ry - rowH, W - 40.0f, id, i, total, host);
            ry -= rowH;
        }
    }

    float contentH = 0.0f;
    for (size_t i = 0; i < heights.size(); ++i) contentH += heights[i] + (i + 1 < heights.size() ? gap : 0.0f);
    contentH = std::max(contentH + 8.0f, viewH);
    float cursor = contentH;
    for (size_t i = 0; i < cards.size(); ++i) {
        cursor -= heights[i];
        cards[i]->setPosition({0.0f, cursor});
        scroll->m_contentLayer->addChild(cards[i], 2);
        cursor -= gap;
    }
    scroll->m_contentLayer->addChild(menu, 20);
    finishScroll(scroll, {W, viewH}, contentH);
    (void)p;
}

} // namespace runflow::ui
