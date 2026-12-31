#include "Pages.hpp"

#include "../Runtime.hpp"
#include "../../core/Analytics.hpp"
#include "../../core/Format.hpp"

#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>

using namespace geode::prelude;

namespace runflow::ui {

namespace {

constexpr int kDataTab = 10; // index of the "Data and tools" entry in the category cycler

std::string g_search;
int g_catIdx = 0;

std::string lower(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

bool isVisualKey(std::string const& key) {
    return key == "theme" || key == "accent" || key == "background-style" || key == "panel-opacity" || key == "corners" ||
           key == "compact-mode" || key == "icon-style" || key == "typography" || key == "ui-scale";
}

std::vector<std::string> categoryOptions() {
    std::vector<std::string> out;
    out.push_back("All settings");
    for (auto const& c : settingCategories()) out.push_back(c);
    out.push_back("Data and tools");
    return out;
}

// --------------------------------------------------------------------------- confirm popup

class ConfirmPopup : public geode::Popup {
public:
    static ConfirmPopup* create(std::string const& title, std::string const& message, std::string const& confirmLabel, bool danger,
                                std::function<void()> onConfirm) {
        auto* ret = new ConfirmPopup();
        if (ret->init(title, message, confirmLabel, danger, std::move(onConfirm))) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

protected:
    geode::Label* m_message = nullptr;
    geode::Label* m_result = nullptr;
    std::function<void()> m_onConfirm;
    bool m_done = false;

    bool init(std::string const& title, std::string const& message, std::string const& confirmLabel, bool danger,
              std::function<void()> onConfirm) {
        m_onConfirm = std::move(onConfirm);
        const float w = 440.0f;
        const float h = 218.0f;
        if (!Popup::init(w, h)) return false;
        this->setTitle(title);
        auto p = pal();

        m_message = label(message, 13.0f, p.muted, false, w - 60.0f);
        if (m_message) {
            m_message->setAnchorPoint({0.5f, 0.5f});
            m_message->setAlignment(Label::Alignment::Center);
            m_message->setPosition({w * 0.5f, 116.0f});
            m_mainLayer->addChild(m_message, 4);
        }
        m_result = label("", 12.5f, p.warn, true, w - 60.0f);
        if (m_result) {
            m_result->setAnchorPoint({0.5f, 0.5f});
            m_result->setAlignment(Label::Alignment::Center);
            m_result->setPosition({w * 0.5f, 74.0f});
            m_result->setVisible(false);
            m_mainLayer->addChild(m_result, 4);
        }

        auto* confirm = button(m_buttonMenu, confirmLabel, danger ? Btn::Danger : Btn::Primary, {150.0f, 30.0f}, [this]() {
            if (m_done) return;
            m_done = true;
            if (m_onConfirm) m_onConfirm();
            this->onClose(nullptr);
        });
        auto* cancel = button(m_buttonMenu, "Cancel", Btn::Ghost, {110.0f, 30.0f}, [this]() { this->onClose(nullptr); });
        if (confirm) confirm->setPosition({w * 0.5f + 62.0f, 34.0f});
        if (cancel) cancel->setPosition({w * 0.5f - 68.0f, 34.0f});
        return true;
    }
};

void notify(std::string const& text, bool ok) {
    Notification::create(text, ok ? NotificationIcon::Success : NotificationIcon::Warning, 2.6f)->show();
}

// --------------------------------------------------------------------------- data and tools panel

std::vector<CCNode*> buildDataPanel(float listW, CCMenu* menu, PageHost const& host) {
    auto p = pal();
    auto& rt = runtime();
    std::vector<CCNode*> cards;

    // ---- backup and restore
    {
        const float h = 100.0f;
        auto* c = card({listW, h}, false, true);
        if (auto* t = label("Backup and restore", 14.5f, p.text, true, 0.0f)) {
            t->setAnchorPoint({0.0f, 0.5f});
            t->setPosition({18.0f, h - 24.0f});
            c->addChild(t, 2);
        }
        if (auto* d = label("A backup is a snapshot of your profile. Restoring replaces the current profile with the backup.", 11.0f, p.muted, false, listW - 36.0f)) {
            d->setAnchorPoint({0.0f, 0.5f});
            d->setPosition({18.0f, h - 46.0f});
            c->addChild(d, 2);
        }
        auto* b1 = button(menu, "Backup now", Btn::Primary, {118.0f, 28.0f}, [host]() {
            bool ok = runtime().backupNow();
            notify(ok ? "Backup saved." : "Could not write the backup file.", ok);
            deferRefresh(host);
        });
        if (b1) b1->setPosition({18.0f + 59.0f, 26.0f});
        bool has = rt.hasBackup();
        auto* b2 = button(menu, "Restore backup", has ? Btn::Secondary : Btn::Ghost, {132.0f, 28.0f}, [host]() {
            if (!runtime().hasBackup()) {
                notify("No backup found. Use Backup now first.", false);
                return;
            }
            if (auto* pop = ConfirmPopup::create("Restore backup", "Replace your current profile with the saved backup? Current data is lost.",
                                                 "Restore", false, [host]() {
                                                     bool ok = runtime().restoreBackup();
                                                     notify(ok ? "Backup restored." : "The backup could not be restored.", ok);
                                                     deferRefresh(host);
                                                 })) {
                pop->show();
            }
        });
        if (b2) b2->setPosition({18.0f + 118.0f + 8.0f + 66.0f, 26.0f});
        if (auto* s = label(has ? "A backup is available." : "No backup yet.", 11.0f, has ? p.good : p.faint, false, listW - 320.0f)) {
            s->setAnchorPoint({0.0f, 0.5f});
            s->setPosition({18.0f + 118.0f + 8.0f + 132.0f + 14.0f, 26.0f});
            c->addChild(s, 2);
        }
        cards.push_back(c);
    }

    // ---- export
    {
        const float h = 100.0f;
        auto* c = card({listW, h}, false, true);
        if (auto* t = label("Export and files", 14.5f, p.text, true, 0.0f)) {
            t->setAnchorPoint({0.0f, 0.5f});
            t->setPosition({18.0f, h - 24.0f});
            c->addChild(t, 2);
        }
        if (auto* d = label("Export writes a readable JSON copy of your profile to the exports folder inside the mod data folder.", 11.0f, p.muted, false, listW - 36.0f)) {
            d->setAnchorPoint({0.0f, 0.5f});
            d->setPosition({18.0f, h - 46.0f});
            c->addChild(d, 2);
        }
        auto* b1 = button(menu, "Export JSON", Btn::Primary, {118.0f, 28.0f}, [host]() {
            std::string outPath;
            bool ok = runtime().exportNow(outPath);
            if (ok) {
                notify("Profile exported to the exports folder.", true);
            } else {
                notify("Could not write the export file.", false);
            }
            deferRefresh(host);
        });
        if (b1) b1->setPosition({18.0f + 59.0f, 26.0f});
        auto* b2 = button(menu, "Open data folder", Btn::Secondary, {150.0f, 28.0f}, []() {
            auto dir = Mod::get()->getSaveDir();
            bool ok = geode::utils::file::openFolder(dir);
            if (!ok) notify("Could not open the data folder.", false);
        });
        if (b2) b2->setPosition({18.0f + 118.0f + 8.0f + 75.0f, 26.0f});
        if (auto* s = label("Data folder: " + Mod::get()->getSaveDir().string(), 10.5f, p.faint, false, listW - 340.0f)) {
            s->setAnchorPoint({0.0f, 0.5f});
            s->setPosition({18.0f + 118.0f + 8.0f + 150.0f + 14.0f, 26.0f});
            c->addChild(s, 2);
        }
        cards.push_back(c);
    }

    // ---- diagnostics
    {
        bool debug = rt.cfg().b("debug-info");
        std::string text = debug ? rt.diagnostics() : "Turn on \"Show debug information\" in Advanced to see diagnostics here.";
        const float h = debug ? 176.0f : 96.0f;
        auto* c = card({listW, h}, false, true);
        if (auto* t = label("Diagnostics", 14.5f, p.text, true, 0.0f)) {
            t->setAnchorPoint({0.0f, 0.5f});
            t->setPosition({18.0f, h - 24.0f});
            c->addChild(t, 2);
        }
        if (auto* d = label(text, 10.6f, debug ? p.muted : p.faint, false, listW - 36.0f)) {
            d->setAnchorPoint({0.0f, 1.0f});
            d->setPosition({18.0f, h - 42.0f});
            c->addChild(d, 2);
        }
        cards.push_back(c);
    }

    // ---- reset
    {
        const float h = 150.0f;
        auto* c = card({listW, h}, false, true);
        if (auto* t = label("Reset", 14.5f, p.text, true, 0.0f)) {
            t->setAnchorPoint({0.0f, 0.5f});
            t->setPosition({18.0f, h - 24.0f});
            c->addChild(t, 2);
        }
        if (auto* d1 = label("Restore every RUNFLOW setting to its default value. Your profile data is not touched.", 11.0f, p.muted, false, listW - 220.0f)) {
            d1->setAnchorPoint({0.0f, 0.5f});
            d1->setPosition({18.0f, h - 52.0f});
            c->addChild(d1, 2);
        }
        auto* b1 = button(menu, "Restore defaults", Btn::Secondary, {160.0f, 28.0f}, [host]() {
            if (auto* pop = ConfirmPopup::create("Restore default settings", "Reset all 57 RUNFLOW settings to their default values? Your profile data is kept.",
                                                 "Restore", false, [host]() {
                                                     runtime().cfg().resetAll();
                                                     runtime().onSettingsChanged();
                                                     notify("All settings restored to defaults.", true);
                                                     deferRebuild(host);
                                                 })) {
                pop->show();
            }
        });
        if (b1) b1->setPosition({listW - 18.0f - 80.0f, h - 52.0f});

        if (auto* d2 = label("Delete all tracked levels, sessions, milestones, goals and achievements. Settings are kept.", 11.0f, p.muted, false, listW - 220.0f)) {
            d2->setAnchorPoint({0.0f, 0.5f});
            d2->setPosition({18.0f, h - 98.0f});
            c->addChild(d2, 2);
        }
        auto* b2 = button(menu, "Reset profile data", Btn::Danger, {160.0f, 28.0f}, [host]() {
            if (auto* pop = ConfirmPopup::create("Reset profile data", "Delete all tracked levels, sessions, milestones, goals and achievements? This cannot be undone.",
                                                 "Delete data", true, [host]() {
                                                     runtime().clearHistory();
                                                     notify("Profile data deleted.", true);
                                                     deferRefresh(host);
                                                 })) {
                pop->show();
            }
        });
        if (b2) b2->setPosition({listW - 18.0f - 80.0f, h - 98.0f});
        cards.push_back(c);
    }

    return cards;
}

} // namespace

void buildSettingsPage(CCNode* page, PageHost host) {
    auto p = pal();
    auto& rt = runtime();
    auto& cfg = rt.cfg();
    const float M = 24.0f;
    const float W = kPageW - M * 2.0f;

    // ------------------------------------------------------------------ search + category row
    const float topCy = kPageH - 18.0f - 17.0f;
    auto* searchInput = TextInput::create(300.0f, "Search settings", "chatFont.fnt");
    if (searchInput) {
        searchInput->setScale(0.6f);
        searchInput->setCommonFilter(CommonFilter::Name);
        searchInput->setMaxCharCount(28);
        searchInput->setTextColor(c4(p.text, 255));
        searchInput->setPlaceholderColor(c4(p.muted, 255));
        searchInput->setString(g_search, false);
        searchInput->setAnchorPoint({0.0f, 0.5f});
        searchInput->setPosition({M, topCy});
        page->addChild(searchInput, 6);
    }

    auto* topMenu = CCMenu::create();
    topMenu->setPosition({0.0f, 0.0f});
    page->addChild(topMenu, 7);

    auto options = categoryOptions();
    g_catIdx = std::clamp(g_catIdx, 0, static_cast<int>(options.size()) - 1);
    auto rebuildRows = std::make_shared<std::function<void()>>();
    auto* countLabel = label("", 11.5f, p.muted, false, 0.0f);
    if (countLabel) {
        countLabel->setAnchorPoint({1.0f, 0.5f});
        countLabel->setPosition({M + W, topCy});
        page->addChild(countLabel, 5);
    }
    auto* catChip = chipCycler(topMenu, options, options[static_cast<size_t>(g_catIdx)], [rebuildRows, options](std::string val) {
        auto it = std::find(options.begin(), options.end(), val);
        if (it == options.end()) return;
        g_catIdx = static_cast<int>(it - options.begin());
        (*rebuildRows)();
    }, 190.0f, 30.0f);
    if (catChip) catChip->setPosition({M + 190.0f + 14.0f + 95.0f, topCy});

    if (searchInput) {
        searchInput->setCallback([rebuildRows](std::string const& value) {
            g_search = value;
            (*rebuildRows)();
        });
    }

    // ------------------------------------------------------------------ bottom bar
    const float barH = 34.0f;
    if (auto* bar = roundRect({W, barH}, p.card, surfaceAlpha(0.96f))) {
        bar->setPosition({M + W * 0.5f, 6.0f + barH * 0.5f});
        page->addChild(bar, 1);
    }
    if (auto* note = label("Changes are saved automatically.", 11.0f, p.muted, false, W - 330.0f)) {
        note->setAnchorPoint({0.0f, 0.5f});
        note->setPosition({M + 16.0f, 6.0f + barH * 0.5f});
        page->addChild(note, 3);
    }
    auto* bottomMenu = CCMenu::create();
    bottomMenu->setPosition({0.0f, 0.0f});
    page->addChild(bottomMenu, 7);
    auto* restoreBtn = button(bottomMenu, "Restore defaults", Btn::Ghost, {126.0f, 26.0f}, [host]() {
        if (auto* pop = ConfirmPopup::create("Restore default settings", "Reset all 57 RUNFLOW settings to their default values? Your profile data is kept.",
                                             "Restore", false, [host]() {
                                                 runtime().cfg().resetAll();
                                                 runtime().onSettingsChanged();
                                                 notify("All settings restored to defaults.", true);
                                                 deferRebuild(host);
                                             })) {
            pop->show();
        }
    });
    auto* resetBtn = button(bottomMenu, "Reset profile data", Btn::Danger, {140.0f, 26.0f}, [host]() {
        if (auto* pop = ConfirmPopup::create("Reset profile data", "Delete all tracked levels, sessions, milestones, goals and achievements? This cannot be undone.",
                                             "Delete data", true, [host]() {
                                                 runtime().clearHistory();
                                                 notify("Profile data deleted.", true);
                                                 deferRefresh(host);
                                             })) {
            pop->show();
        }
    });
    if (resetBtn) resetBtn->setPosition({M + W - 14.0f - 70.0f, 6.0f + barH * 0.5f});
    if (restoreBtn) restoreBtn->setPosition({M + W - 14.0f - 140.0f - 8.0f - 63.0f, 6.0f + barH * 0.5f});

    // ------------------------------------------------------------------ scroll area holder (rows rebuild without touching the search box)
    const float viewY = 46.0f;
    const float viewH = 470.0f - viewY;
    auto* holder = CCNode::create();
    holder->setContentSize({W, viewH});
    holder->setAnchorPoint({0.0f, 0.0f});
    holder->setPosition({M, viewY});
    page->addChild(holder, 2);

    std::weak_ptr<std::function<void()>> selfWeak = rebuildRows;
    *rebuildRows = [holder, host, selfWeak, countLabel, p, W, viewH]() {
        auto& rt2 = runtime();
        auto& cfg2 = rt2.cfg();
        auto& profile = rt2.store().profile;
        holder->removeAllChildrenWithCleanup(true);

        auto* scroll = scrollArea(holder, {W, viewH});
        if (!scroll) return;
        scroll->setPosition({W * 0.5f, viewH * 0.5f});

        std::vector<CCNode*> nodes;
        std::vector<float> heights;
        std::vector<float> gaps;
        auto* menu = CCMenu::create();
        menu->setPosition({0.0f, 0.0f});

        const float listW = W - 10.0f;
        const float rowH = 62.0f;
        const float rowGap = 6.0f;
        auto const& category = g_catIdx;

        if (category == kDataTab && g_search.empty()) {
            auto cards = buildDataPanel(listW, menu, host);
            for (auto* c : cards) {
                nodes.push_back(c);
                heights.push_back(c->getContentSize().height);
                gaps.push_back(12.0f);
            }
            if (countLabel) countLabel->setText("Data and tools");
        } else {
            std::string query = lower(g_search);
            std::vector<SettingDef const*> defs;
            for (auto const& d : settingDefs()) {
                if (!query.empty()) {
                    std::string hay = lower(d.label + " " + d.description + " " + d.key + " " + d.category);
                    if (hay.find(query) == std::string::npos) continue;
                } else if (category > 0 && d.category != settingCategories()[static_cast<size_t>(category - 1)]) {
                    continue;
                }
                defs.push_back(&d);
            }
            bool showCategory = query.empty() ? (category == 0) : true;
            if (countLabel) countLabel->setText(std::to_string(defs.size()) + (defs.size() == 1 ? " setting" : " settings"));

            for (auto const* def : defs) {
                std::string key = def->key;
                auto* rowNode = card({listW, rowH}, false, false);
                std::string desc = def->description + (showCategory ? "  |  " + def->category : "");
                if (auto* t = label(def->label, 13.5f, p.text, true, listW - 250.0f)) {
                    t->setAnchorPoint({0.0f, 0.5f});
                    t->setPosition({18.0f, 43.0f});
                    rowNode->addChild(t, 2);
                }
                if (auto* d = label(desc, 10.6f, p.muted, false, listW - 250.0f)) {
                    d->setAnchorPoint({0.0f, 0.5f});
                    d->setPosition({18.0f, 22.0f});
                    rowNode->addChild(d, 2);
                }

                const float cy = rowH * 0.5f;
                const float resetCx = listW - 18.0f - 27.0f;
                const float ctrlRight = resetCx - 27.0f - 10.0f;

                // reset button for this option
                auto* reset = button(menu, "Reset", cfg2.isDefault(key) ? Btn::Ghost : Btn::Secondary, {54.0f, 24.0f}, [host, key, selfWeak]() {
                    auto& c = runtime().cfg();
                    c.resetSetting(key);
                    runtime().onSettingsChanged();
                    if (isVisualKey(key)) {
                        deferRebuild(host);
                    } else {
                        auto alive = host.alive;
                        auto rb = selfWeak.lock();
                        defer([alive, rb]() {
                            if (alive.expired() || !*alive.lock()) return;
                            if (rb && *rb) (*rb)();
                        });
                    }
                }, "", 11.5f);
                if (reset) {
                    reset->setPosition({resetCx, cy});
                    if (cfg2.isDefault(key)) reset->setOpacity(130);
                }

                if (def->widget == WidgetKind::Toggle) {
                    auto* tg = toggleSwitch(menu, cfg2.b(key), [host, key](bool on) {
                        runtime().cfg().setBool(key, on);
                        runtime().onSettingsChanged();
                        if (isVisualKey(key)) deferRebuild(host);
                    });
                    if (tg) tg->setPosition({ctrlRight - 23.0f, cy});
                } else if (def->widget == WidgetKind::Choice) {
                    auto* chip = chipCycler(menu, def->options, cfg2.s(key), [host, key](std::string val) {
                        runtime().cfg().setString(key, val);
                        runtime().onSettingsChanged();
                        if (isVisualKey(key)) deferRebuild(host);
                    }, 128.0f, 26.0f);
                    if (chip) chip->setPosition({ctrlRight - 64.0f, cy});
                } else {
                    auto* val = label(std::to_string(cfg2.i(key)), 12.5f, p.accent, true, 44.0f);
                    if (val) {
                        val->setAnchorPoint({1.0f, 0.5f});
                        val->setPosition({ctrlRight, cy});
                        rowNode->addChild(val, 3);
                    }
                    auto* sl = slider(rowNode, 110.0f, cfg2.i(key), def->minInt, def->maxInt, def->stepInt,
                                      [key, val](int v) {
                                          runtime().cfg().setInt(key, v);
                                          if (val) val->setText(std::to_string(v));
                                      },
                                      [](int) { runtime().onSettingsChanged(); });
                    if (sl) sl->setPosition({ctrlRight - 48.0f - 6.0f - 55.0f, cy});
                }

                nodes.push_back(rowNode);
                heights.push_back(rowH);
                gaps.push_back(rowGap);
            }
            if (defs.empty()) {
                auto* empty = emptyState("gear", "No settings found", "Try another word or choose a different category", {listW, viewH - 140.0f});
                empty->setPosition({0.0f, 120.0f});
                scroll->m_contentLayer->addChild(empty, 2);
                finishScroll(scroll, {W, viewH}, std::max(viewH, 1.0f));
                return;
            }
        }

        if (!gaps.empty()) gaps.back() = 6.0f;
        float contentH = 0.0f;
        for (size_t i = 0; i < heights.size(); ++i) contentH += heights[i] + gaps[i];
        contentH = std::max(contentH + 2.0f, viewH);
        float cursor = contentH;
        for (size_t i = 0; i < nodes.size(); ++i) {
            cursor -= heights[i];
            nodes[i]->setPosition({0.0f, cursor});
            scroll->m_contentLayer->addChild(nodes[i], 2);
            cursor -= gaps[i];
        }
        scroll->m_contentLayer->addChild(menu, 20);
        finishScroll(scroll, {W, viewH}, contentH);
        (void)profile;
    };

    (*rebuildRows)();
    (void)cfg;
}

} // namespace runflow::ui
