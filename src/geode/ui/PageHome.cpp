#include "Pages.hpp"

#include "Charts.hpp"
#include "../Runtime.hpp"
#include "../../core/Analytics.hpp"
#include "../../core/Format.hpp"

#include <Geode/ui/Popup.hpp>

#include <algorithm>
#include <cmath>
#include <map>

using namespace geode::prelude;

namespace runflow::ui {

std::vector<std::string> const& widgetIds() {
    static std::vector<std::string> const ids = {
        "stats", "bests", "recent", "session", "achievements", "goals", "milestones", "shortcuts",
    };
    return ids;
}

std::string widgetTitle(std::string const& id) {
    if (id == "stats") return "Quick Stats";
    if (id == "bests") return "Personal Bests";
    if (id == "recent") return "Recent Levels";
    if (id == "session") return "Session Summary";
    if (id == "achievements") return "Achievements";
    if (id == "goals") return "Goals";
    if (id == "milestones") return "Milestones";
    if (id == "shortcuts") return "Shortcuts";
    return id;
}

namespace {

float widgetHeight(std::string const& id) {
    if (id == "stats") return 140.0f;
    if (id == "bests") return 176.0f;
    if (id == "recent") return 172.0f;
    if (id == "session") return 150.0f;
    if (id == "achievements") return 144.0f;
    if (id == "goals") return 178.0f;
    if (id == "milestones") return 156.0f;
    if (id == "shortcuts") return 110.0f;
    return 140.0f;
}

std::string widgetIcon(std::string const& id) {
    if (id == "stats") return "stats";
    if (id == "bests") return "trophy";
    if (id == "recent") return "clock";
    if (id == "session") return "bolt";
    if (id == "achievements") return "star";
    if (id == "goals") return "target";
    if (id == "milestones") return "flag";
    return "spark";
}

void ensureWidgetLayout(rf::DashboardLayout& layout) {
    auto const& ids = widgetIds();
    auto isKnown = [&](std::string const& id) {
        return std::find(ids.begin(), ids.end(), id) != ids.end();
    };
    layout.widgets.erase(std::remove_if(layout.widgets.begin(), layout.widgets.end(),
                                        [&](std::string const& s) { return !isKnown(s); }),
                         layout.widgets.end());
    // remove duplicates
    std::vector<std::string> unique;
    for (auto const& w : layout.widgets) {
        if (std::find(unique.begin(), unique.end(), w) == unique.end()) unique.push_back(w);
    }
    layout.widgets = unique;
    for (auto const& id : ids) {
        if (std::find(layout.widgets.begin(), layout.widgets.end(), id) == layout.widgets.end()) {
            layout.widgets.push_back(id);
        }
    }
    layout.hidden.erase(std::remove_if(layout.hidden.begin(), layout.hidden.end(),
                                       [&](std::string const& s) { return !isKnown(s); }),
                        layout.hidden.end());
}

bool isHidden(rf::DashboardLayout const& layout, std::string const& id) {
    return std::find(layout.hidden.begin(), layout.hidden.end(), id) != layout.hidden.end();
}

double overallConsistency(rf::Profile const& profile) {
    double sum = 0.0;
    int count = 0;
    for (auto it = profile.sessions.rbegin(); it != profile.sessions.rend() && count < 8; ++it) {
        if (it->attempts < 3) continue;
        sum += rf::consistency(it->attemptPercents);
        ++count;
    }
    if (count == 0) return 0.0;
    return sum / count;
}

void header(CCNode* card, float w, float h, std::string const& iconName, std::string const& title, std::string const& link,
            PageHost const& host) {
    auto p = pal();
    if (auto* ic = icon(iconName, 16.0f, p.accent, 255)) {
        ic->setPosition({22.0f, h - 24.0f});
        card->addChild(ic, 2);
    }
    if (auto* l = label(title, 15.5f, p.text, true, 0.0f)) {
        l->setAnchorPoint({0.0f, 0.5f});
        l->setPosition({38.0f, h - 24.0f});
        card->addChild(l, 2);
    }
    if (!link.empty()) {
        auto* menu = CCMenu::create();
        menu->setPosition({0.0f, 0.0f});
        card->addChild(menu, 5);
        std::string page = link == "Achievements" ? "activity" : (link == "Levels" ? "statistics" : "statistics");
        auto* b = button(menu, "View", Btn::Ghost, {52.0f, 22.0f}, [host, page]() { if (host.openPage) host.openPage(page); });
        if (b) b->setPosition({w - 38.0f, h - 24.0f});
    }
}

CCNode* inlineHint(CCNode* card, float w, float h, std::string const& iconName, std::string const& title, std::string const& hint) {
    auto* e = emptyState(iconName, title, hint, {w, h - 42.0f});
    e->setPosition({0.0f, 0.0f});
    card->addChild(e, 1);
    return e;
}

// --------------------------------------------------------------------------- add goal popup

class AddGoalPopup : public geode::Popup {
public:
    static AddGoalPopup* create(PageHost host) {
        auto* ret = new AddGoalPopup();
        if (ret->init(std::move(host))) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

protected:
    PageHost m_host;
    std::vector<rf::LevelRecord const*> m_levels;
    int m_levelIdx = 0;
    int m_target = 50;
    geode::Label* m_levelLabel = nullptr;
    geode::Label* m_targetLabel = nullptr;
    geode::Label* m_bestLabel = nullptr;

    bool init(PageHost host) {
        m_host = std::move(host);
        m_levels = rf::recentLevels(runtime().store().profile, 10);
        if (!m_levels.empty()) {
            int best = m_levels[0]->bestPercent;
            m_target = std::min(100, ((best / 10) + 1) * 10);
        }
        if (!Popup::init(400.0f, 250.0f)) return false;
        this->setTitle("Add a goal");
        auto p = pal();

        auto labelAt = [&](std::string const& txt, float x, float y, float pxSize, rf::Rgb col, bool heading, float maxW) {
            auto* l = label(txt, pxSize, col, heading, maxW);
            if (l) {
                l->setAnchorPoint({0.5f, 0.5f});
                l->setAlignment(Label::Alignment::Center);
                l->setPosition({x, y});
                m_mainLayer->addChild(l, 4);
            }
            return l;
        };

        labelAt("Level", 200.0f, 186.0f, 12.5f, p.muted, true, 0.0f);
        m_levelLabel = labelAt("", 200.0f, 160.0f, 16.0f, p.text, true, 320.0f);
        labelAt("Target", 200.0f, 122.0f, 12.5f, p.muted, true, 0.0f);
        m_targetLabel = labelAt("", 200.0f, 96.0f, 20.0f, p.accent, true, 0.0f);
        m_bestLabel = labelAt("", 200.0f, 68.0f, 12.0f, p.muted, false, 340.0f);

        auto* menu = m_buttonMenu;
        auto addArrow = [&](std::string const& iconName, bool right, float x, float y, std::function<void()> cb) {
            auto* b = iconButton(menu, iconName, 26.0f, std::move(cb));
            if (b) {
                b->setPosition({x, y});
                auto* bg = b->getChildByType<CCNode>(0);
                (void)bg;
            }
        };
        // left / right buttons on either side of the values
        auto* l1 = button(menu, "<", Btn::Secondary, {30.0f, 26.0f}, [this]() { changeLevel(-1); });
        auto* r1 = button(menu, ">", Btn::Secondary, {30.0f, 26.0f}, [this]() { changeLevel(1); });
        auto* l2 = button(menu, "<", Btn::Secondary, {30.0f, 26.0f}, [this]() { changeTarget(-5); });
        auto* r2 = button(menu, ">", Btn::Secondary, {30.0f, 26.0f}, [this]() { changeTarget(5); });
        (void)addArrow;
        if (l1) l1->setPosition({58.0f, 160.0f});
        if (r1) r1->setPosition({342.0f, 160.0f});
        if (l2) l2->setPosition({58.0f, 96.0f});
        if (r2) r2->setPosition({342.0f, 96.0f});

        auto* add = button(menu, "Add goal", Btn::Primary, {132.0f, 30.0f}, [this]() {
            if (m_levels.empty()) return;
            auto info = *m_levels[static_cast<size_t>(m_levelIdx)];
            runtime().store().addGoal(info.key, m_target, nowMs());
            runtime().markDirty();
            Notification::create(fmt::format("Goal added: {} at {}%", info.name, m_target), NotificationIcon::Success, 2.2f)->show();
            if (m_host.refresh) m_host.refresh();
            this->onClose(nullptr);
        });
        auto* cancel = button(menu, "Cancel", Btn::Ghost, {100.0f, 30.0f}, [this]() { this->onClose(nullptr); });
        if (add) add->setPosition({236.0f, 30.0f});
        if (cancel) cancel->setPosition({118.0f, 30.0f});

        refreshLabels();
        return true;
    }

    void changeLevel(int delta) {
        if (m_levels.empty()) return;
        int n = static_cast<int>(m_levels.size());
        m_levelIdx = ((m_levelIdx + delta) % n + n) % n;
        int best = m_levels[static_cast<size_t>(m_levelIdx)]->bestPercent;
        m_target = std::min(100, ((best / 10) + 1) * 10);
        refreshLabels();
    }

    void changeTarget(int delta) {
        m_target = std::clamp(m_target + delta, 5, 100);
        refreshLabels();
    }

    void refreshLabels() {
        auto p = pal();
        if (m_levels.empty()) {
            if (m_levelLabel) m_levelLabel->setText("No tracked levels yet");
            if (m_bestLabel) m_bestLabel->setText("Play a level first, then add a goal here.");
            if (m_targetLabel) m_targetLabel->setText("-");
            return;
        }
        auto const* rec = m_levels[static_cast<size_t>(m_levelIdx)];
        if (m_levelLabel) m_levelLabel->setText(rec->name);
        if (m_targetLabel) m_targetLabel->setText(std::to_string(m_target) + "%");
        if (m_bestLabel) {
            std::string status = rec->completed ? "Completed" : ("Current best: " + std::to_string(rec->bestPercent) + "%");
            m_bestLabel->setText(status);
            m_bestLabel->setColor(c3(p.muted));
        }
    }
};

// --------------------------------------------------------------------------- widgets

CCNode* buildStatsWidget(float w, float h) {
    auto p = pal();
    auto* cardNode = card({w, h}, false, true);
    header(cardNode, w, h, "stats", "Quick Stats", "", {});

    auto& profile = runtime().store().profile;
    double cons = overallConsistency(profile);
    struct Tile {
        char const* value;
        std::string label;
    };
    std::vector<Tile> tiles = {
        {nullptr, "Total attempts"},
        {nullptr, "Completions"},
        {nullptr, "Play time"},
        {nullptr, "Consistency"},
    };
    auto valueFor = [&](int i) -> std::string {
        switch (i) {
            case 0: return rf::fmt::number(profile.counters.totalAttempts + (runtime().cfg().b("stats-include-practice") ? profile.counters.totalPracticeAttempts : 0));
            case 1: return std::to_string(rf::countCompletedLevels(profile)) + " / " + std::to_string(profile.levels.size());
            case 2: return rf::fmt::duration(profile.counters.totalSeconds);
            default: return cons > 0.0 ? std::to_string(static_cast<int>(std::lround(cons))) : "-";
        }
    };
    float colW = (w - 40.0f) * 0.5f;
    for (int i = 0; i < 4; ++i) {
        float x = 20.0f + static_cast<float>(i % 2) * (colW + 8.0f);
        float yTop = (h - 52.0f) - static_cast<float>(i / 2) * 44.0f;
        if (auto* v = label(valueFor(i), 19.0f, p.text, true, colW - 4.0f)) {
            v->setAnchorPoint({0.0f, 0.5f});
            v->setPosition({x, yTop});
            cardNode->addChild(v, 2);
        }
        if (auto* l = label(tiles[static_cast<size_t>(i)].label, 10.8f, p.muted, false, colW - 4.0f)) {
            l->setAnchorPoint({0.0f, 0.5f});
            l->setPosition({x, yTop - 19.0f});
            cardNode->addChild(l, 2);
        }
    }
    return cardNode;
}

CCNode* buildBestsWidget(float w, float h, PageHost const& host) {
    auto p = pal();
    auto* cardNode = card({w, h}, false, true);
    header(cardNode, w, h, "trophy", "Personal Bests", "View", host);
    auto const& profile = runtime().store().profile;
    auto levels = rf::bestLevels(profile, 4);
    if (levels.empty()) {
        inlineHint(cardNode, w, h, "trophy", "No bests yet", "Play a level and set a personal best");
        return cardNode;
    }
    float y = h - 54.0f;
    for (auto const* rec : levels) {
        std::string name = rec->name.size() > 26 ? rec->name.substr(0, 24) + ".." : rec->name;
        if (auto* n = label(name, 13.0f, p.text, false, w - 116.0f)) {
            n->setAnchorPoint({0.0f, 0.5f});
            n->setPosition({20.0f, y});
            cardNode->addChild(n, 2);
        }
        if (auto* pct = label(rec->completed ? "100%" : std::to_string(rec->bestPercent) + "%", 13.5f, p.accent, true, 0.0f)) {
            pct->setAnchorPoint({1.0f, 0.5f});
            pct->setPosition({w - 20.0f, y});
            cardNode->addChild(pct, 2);
        }
        auto* meter = meterBar({w - 40.0f, 4.0f}, static_cast<float>(rec->bestPercent) / 100.0f, p.accent);
        meter->setPosition({20.0f, y - 15.0f});
        cardNode->addChild(meter, 2);
        y -= 29.0f;
    }
    return cardNode;
}

CCNode* buildRecentWidget(float w, float h, PageHost const& host) {
    auto p = pal();
    auto* cardNode = card({w, h}, false, true);
    header(cardNode, w, h, "clock", "Recent Levels", "View", host);
    auto const& profile = runtime().store().profile;
    auto levels = rf::recentLevels(profile, 4);
    if (levels.empty()) {
        inlineHint(cardNode, w, h, "clock", "Nothing played yet", "Your recently played levels appear here");
        return cardNode;
    }
    int64_t now = nowMs();
    float y = h - 54.0f;
    for (auto const* rec : levels) {
        std::string name = rec->name.size() > 24 ? rec->name.substr(0, 22) + ".." : rec->name;
        if (auto* n = label(name, 13.0f, p.text, false, w - 116.0f)) {
            n->setAnchorPoint({0.0f, 0.5f});
            n->setPosition({20.0f, y});
            cardNode->addChild(n, 2);
        }
        std::string sub = std::string(rf::fmt::difficultyName(rec->difficulty)) + " | best " +
                          std::to_string(rec->bestPercent) + "% | " + rf::fmt::relative(rec->lastPlayedAt, now);
        if (auto* s = label(sub, 10.8f, p.muted, false, w - 116.0f)) {
            s->setAnchorPoint({0.0f, 0.5f});
            s->setPosition({20.0f, y - 15.0f});
            cardNode->addChild(s, 2);
        }
        if (rec->completed) {
            if (auto* chip = roundRect({44.0f, 18.0f}, p.good, 40, true)) {
                chip->setPosition({w - 42.0f, y});
                cardNode->addChild(chip, 2);
            }
            if (auto* t = label("Done", 10.5f, p.good, true, 0.0f)) {
                t->setAnchorPoint({0.5f, 0.5f});
                t->setPosition({w - 42.0f, y});
                cardNode->addChild(t, 3);
            }
        }
        y -= 29.0f;
    }
    return cardNode;
}

CCNode* buildSessionWidget(float w, float h) {
    auto p = pal();
    auto* cardNode = card({w, h}, false, true);
    header(cardNode, w, h, "bolt", "Session Summary", "", {});
    auto const& profile = runtime().store().profile;
    auto const* s = rf::lastSession(profile);
    if (!s) {
        inlineHint(cardNode, w, h, "bolt", "No sessions yet", "Your last session summary appears here");
        return cardNode;
    }
    auto& cfg = runtime().cfg();
    std::string name = s->levelName.size() > 32 ? s->levelName.substr(0, 30) + ".." : s->levelName;
    if (auto* n = label(name + (s->practice ? "  (Practice)" : ""), 14.0f, p.text, true, w - 40.0f)) {
        n->setAnchorPoint({0.0f, 0.5f});
        n->setPosition({20.0f, h - 52.0f});
        cardNode->addChild(n, 2);
    }
    std::string line = rf::fmt::number(s->attempts) + " attempts | best " + std::to_string(s->bestPercent) + "% | " +
                       rf::fmt::duration(s->activeSeconds);
    if (auto* l = label(line, 12.0f, p.muted, false, w - 40.0f)) {
        l->setAnchorPoint({0.0f, 0.5f});
        l->setPosition({20.0f, h - 74.0f});
        cardNode->addChild(l, 2);
    }
    double cons = rf::consistency(s->attemptPercents);
    rf::Rgb consCol = cons >= 85.0 ? p.good : (cons >= 65.0 ? p.text : p.warn);
    std::string consLine = (s->attempts >= 2 ? "Consistency " + std::to_string(static_cast<int>(std::lround(cons)))
                                              : std::string("Consistency needs 2+ deaths"));
    if (auto* l = label(consLine, 12.0f, s->attempts >= 2 ? consCol : p.muted, false, w - 40.0f)) {
        l->setAnchorPoint({0.0f, 0.5f});
        l->setPosition({20.0f, h - 94.0f});
        cardNode->addChild(l, 2);
    }
    if (cfg.b("session-comparisons")) {
        auto const* prevS = rf::previousSessionFor(profile, *s);
        if (prevS) {
            int delta = s->bestPercent - prevS->bestPercent;
            std::string txt = std::string("vs previous session: ") + (delta >= 0 ? "+" : "") + std::to_string(delta) + "%";
            rf::Rgb col = delta > 0 ? p.good : (delta < 0 ? p.muted : p.muted);
            if (auto* l = label(txt, 12.0f, col, delta > 0, w - 40.0f)) {
                l->setAnchorPoint({0.0f, 0.5f});
                l->setPosition({20.0f, h - 114.0f});
                cardNode->addChild(l, 2);
            }
        } else if (auto* l = label("First tracked session on this level", 11.5f, p.faint, false, w - 40.0f)) {
            l->setAnchorPoint({0.0f, 0.5f});
            l->setPosition({20.0f, h - 114.0f});
            cardNode->addChild(l, 2);
        }
    }
    return cardNode;
}

CCNode* buildAchievementsWidget(float w, float h, PageHost const& host) {
    auto p = pal();
    auto* cardNode = card({w, h}, false, true);
    header(cardNode, w, h, "star", "Achievements", "Achievements", host);
    auto const& profile = runtime().store().profile;
    auto const& defs = rf::achievements();
    int unlocked = 0;
    for (auto const& d : defs) {
        auto it = profile.achievements.find(d.id);
        if (it != profile.achievements.end() && it->second.unlocked) ++unlocked;
    }
    std::string count = std::to_string(unlocked) + " of " + std::to_string(defs.size()) + " unlocked";
    if (auto* l = label(count, 12.5f, p.text, false, w - 40.0f)) {
        l->setAnchorPoint({0.0f, 0.5f});
        l->setPosition({20.0f, h - 54.0f});
        cardNode->addChild(l, 2);
    }
    auto* meter = meterBar({w - 40.0f, 6.0f}, static_cast<float>(unlocked) / static_cast<float>(std::max<size_t>(1, defs.size())), p.accent);
    meter->setPosition({20.0f, h - 70.0f});
    cardNode->addChild(meter, 2);

    // next two locked achievements as hints
    float y = h - 92.0f;
    int shown = 0;
    for (auto const& d : defs) {
        if (shown >= 2) break;
        auto it = profile.achievements.find(d.id);
        bool isUnlocked = it != profile.achievements.end() && it->second.unlocked;
        if (isUnlocked) continue;
        if (auto* li = icon("lock", 11.0f, p.faint, 230)) {
            li->setPosition({25.0f, y});
            cardNode->addChild(li, 2);
        }
        if (auto* l = label("Next: " + d.name + " - " + d.hint, 11.0f, p.muted, false, w - 60.0f)) {
            l->setAnchorPoint({0.0f, 0.5f});
            l->setPosition({38.0f, y});
            cardNode->addChild(l, 2);
        }
        y -= 18.0f;
        ++shown;
    }
    if (shown == 0) {
        if (auto* l = label("All achievements unlocked. Legendary.", 11.5f, p.good, false, w - 40.0f)) {
            l->setAnchorPoint({0.0f, 0.5f});
            l->setPosition({20.0f, y});
            cardNode->addChild(l, 2);
        }
    }
    return cardNode;
}

CCNode* buildGoalsWidget(float w, float h, PageHost const& host) {
    auto p = pal();
    auto* cardNode = card({w, h}, false, true);
    header(cardNode, w, h, "target", "Goals", "", {});
    auto* menu = CCMenu::create();
    menu->setPosition({0.0f, 0.0f});
    cardNode->addChild(menu, 6);
    auto* add = button(menu, "Add", Btn::Primary, {56.0f, 22.0f}, [host]() {
        if (auto* popup = AddGoalPopup::create(host)) popup->show();
    });
    if (add) add->setPosition({w - 42.0f, h - 24.0f});

    auto const& profile = runtime().store().profile;
    if (profile.goals.empty()) {
        if (auto* li = icon("target", 26.0f, p.faint, 210)) {
            li->setPosition({w * 0.5f, h - 70.0f});
            cardNode->addChild(li, 2);
        }
        if (auto* t = label("No goals yet", 14.0f, p.text, true, w - 40.0f)) {
            t->setAnchorPoint({0.5f, 0.5f});
            t->setPosition({w * 0.5f, h - 106.0f});
            cardNode->addChild(t, 2);
        }
        if (auto* s = label("Set a target percent on any level and track it here.", 11.0f, p.muted, false, w - 60.0f)) {
            s->setAnchorPoint({0.5f, 0.5f});
            s->setAlignment(Label::Alignment::Center);
            s->setPosition({w * 0.5f, h - 128.0f});
            cardNode->addChild(s, 2);
        }
        return cardNode;
    }

    // active goals first, then recently completed
    std::vector<rf::Goal const*> ordered;
    for (auto const& g : profile.goals) {
        if (g.completedAt == 0) ordered.push_back(&g);
    }
    for (auto it = profile.goals.rbegin(); it != profile.goals.rend() && ordered.size() < 3; ++it) {
        if (it->completedAt != 0) ordered.push_back(&*it);
    }
    if (ordered.size() > 3) ordered.resize(3);

    float y = h - 54.0f;
    for (auto const* g : ordered) {
        auto const* rec = runtime().store().findLevel(g->levelKey);
        int best = rec ? rec->bestPercent : 0;
        bool done = g->completedAt != 0;
        std::string name = g->levelName.size() > 22 ? g->levelName.substr(0, 20) + ".." : g->levelName;
        if (auto* n = label(name, 13.0f, p.text, false, w - 140.0f)) {
            n->setAnchorPoint({0.0f, 0.5f});
            n->setPosition({20.0f, y});
            cardNode->addChild(n, 2);
        }
        std::string target = done ? "Reached " + std::to_string(g->targetPercent) + "%" : "Target " + std::to_string(g->targetPercent) + "%";
        if (auto* t = label(target, 12.0f, done ? p.good : p.accent, done, 0.0f)) {
            t->setAnchorPoint({1.0f, 0.5f});
            t->setPosition({w - 20.0f, y});
            cardNode->addChild(t, 2);
        }
        float frac = done ? 1.0f : std::clamp(static_cast<float>(best) / static_cast<float>(std::max(1, g->targetPercent)), 0.0f, 1.0f);
        auto* meter = meterBar({w - 40.0f, 4.0f}, frac, done ? p.good : p.accent);
        meter->setPosition({20.0f, y - 15.0f});
        cardNode->addChild(meter, 2);
        y -= 38.0f;
    }
    return cardNode;
}

CCNode* buildMilestonesWidget(float w, float h) {
    auto p = pal();
    auto* cardNode = card({w, h}, false, true);
    header(cardNode, w, h, "flag", "Milestones", "", {});
    auto const& profile = runtime().store().profile;
    if (profile.milestones.empty()) {
        inlineHint(cardNode, w, h, "flag", "No milestones yet", "Reach 10%, 20% ... 90% to fill the timeline");
        return cardNode;
    }
    int64_t now = nowMs();
    float y = h - 56.0f;
    int shown = 0;
    for (auto it = profile.milestones.rbegin(); it != profile.milestones.rend() && shown < 3; ++it, ++shown) {
        if (auto* chip = roundRect({40.0f, 20.0f}, p.accent, 44, true)) {
            chip->setPosition({40.0f, y});
            cardNode->addChild(chip, 2);
        }
        if (auto* pct = label(it->label.empty() ? std::to_string(it->percent) + "%" : it->label, 11.5f, p.accent, true, 0.0f)) {
            pct->setAnchorPoint({0.5f, 0.5f});
            pct->setPosition({40.0f, y});
            cardNode->addChild(pct, 3);
        }
        std::string name = it->levelName.size() > 22 ? it->levelName.substr(0, 20) + ".." : it->levelName;
        if (auto* n = label(name, 13.0f, p.text, false, w - 170.0f)) {
            n->setAnchorPoint({0.0f, 0.5f});
            n->setPosition({68.0f, y});
            cardNode->addChild(n, 2);
        }
        if (auto* t = label(rf::fmt::relative(it->timeMs, now), 10.8f, p.muted, false, 0.0f)) {
            t->setAnchorPoint({1.0f, 0.5f});
            t->setPosition({w - 20.0f, y});
            cardNode->addChild(t, 2);
        }
        y -= 30.0f;
    }
    return cardNode;
}

CCNode* buildShortcutsWidget(float w, float h, PageHost const& host) {
    auto p = pal();
    auto* cardNode = card({w, h}, false, true);
    if (auto* l = label("Shortcuts", 15.5f, p.text, true, 0.0f)) {
        l->setAnchorPoint({0.0f, 0.5f});
        l->setPosition({20.0f, h - 24.0f});
        cardNode->addChild(l, 2);
    }
    auto* menu = CCMenu::create();
    menu->setPosition({0.0f, 0.0f});
    cardNode->addChild(menu, 5);
    float bw = (w - 52.0f) * 0.5f;
    struct Sc {
        char const* label;
        char const* icon;
        char const* page;
    };
    Sc items[4] = {{"Statistics", "stats", "statistics"}, {"Activity", "clock", "activity"}, {"Customize", "customize", "customize"}, {"Settings", "gear", "settings"}};
    for (int i = 0; i < 4; ++i) {
        std::string page = items[i].page;
        auto* b = button(menu, items[i].label, Btn::Secondary, {bw, 28.0f}, [host, page]() {
            if (host.openPage) host.openPage(std::string(page));
        }, items[i].icon, 12.0f);
        if (b) b->setPosition({20.0f + bw * 0.5f + static_cast<float>(i % 2) * (bw + 12.0f), h - 52.0f - static_cast<float>(i / 2) * 34.0f});
    }
    return cardNode;
}

CCNode* buildWidget(std::string const& id, float w, float h, PageHost const& host) {
    if (id == "stats") return buildStatsWidget(w, h);
    if (id == "bests") return buildBestsWidget(w, h, host);
    if (id == "recent") return buildRecentWidget(w, h, host);
    if (id == "session") return buildSessionWidget(w, h);
    if (id == "achievements") return buildAchievementsWidget(w, h, host);
    if (id == "goals") return buildGoalsWidget(w, h, host);
    if (id == "milestones") return buildMilestonesWidget(w, h);
    if (id == "shortcuts") return buildShortcutsWidget(w, h, host);
    return nullptr;
}

} // namespace

void buildHomePage(CCNode* page, PageHost host) {
    auto p = pal();
    auto& rt = runtime();
    auto& profile = rt.store().profile;
    ensureWidgetLayout(profile.layout);

    const float M = 24.0f;
    const float W = kPageW - M * 2.0f;

    // ------------------------------------------------------------------ hero
    const float heroH = 112.0f;
    const float heroY = kPageH - 18.0f - heroH;
    auto* hero = card({W, heroH}, true, true);
    hero->setPosition({M, heroY});
    page->addChild(hero, 2);

    bool effects = !rt.cfg().b("lightweight-mode") && !rt.cfg().b("reduce-effects");
    if (effects) {
        if (auto* glow = glowSprite({W * 0.55f, heroH * 1.1f}, p.accent2, p.light ? 36 : 52)) {
            glow->setPosition({W - W * 0.55f, -4.0f});
            hero->addChild(glow, 0);
        }
    }

    if (auto* hi = label("Welcome back", 23.0f, p.text, true, 0.0f)) {
        hi->setAnchorPoint({0.0f, 0.5f});
        hi->setPosition({24.0f, heroH - 34.0f});
        hero->addChild(hi, 3);
    }
    auto const* last = rf::lastPlayedLevel(profile);
    std::string sub;
    if (last) {
        sub = "Last level: " + last->name + " | best " + std::to_string(last->bestPercent) + "%";
    } else {
        sub = "Start a level and RUNFLOW will track every attempt for you.";
    }
    if (auto* s = label(sub, 13.0f, p.muted, false, W - 150.0f)) {
        s->setAnchorPoint({0.0f, 0.5f});
        s->setPosition({24.0f, heroH - 60.0f});
        hero->addChild(s, 3);
    }
    auto today = rf::todaySummary(profile, nowMs());
    std::string todayLine;
    if (today.empty()) {
        todayLine = "No attempts logged today yet.";
    } else {
        todayLine = "Today: " + rf::fmt::number(today.attempts) + " attempts | " + std::to_string(today.newBests) +
                    (today.newBests == 1 ? " personal best" : " personal bests") + " | " + rf::fmt::duration(today.seconds);
    }
    if (auto* t = label(todayLine, 12.0f, p.text, false, W - 150.0f)) {
        t->setAnchorPoint({0.0f, 0.5f});
        t->setPosition({24.0f, heroH - 86.0f});
        hero->addChild(t, 3);
    }

    // streak badge
    int streak = rf::streakDays(profile, nowMs());
    const float badgeW = 82.0f;
    if (auto* badge = roundRect({badgeW, 78.0f}, mix(p.card, p.accent, 0.16f), 235)) {
        badge->setPosition({W - 24.0f - badgeW * 0.5f, heroH * 0.5f});
        hero->addChild(badge, 2);
    }
    if (auto* bi = icon("bolt", 17.0f, p.accent, 255)) {
        bi->setPosition({W - 24.0f - badgeW * 0.5f, heroH * 0.5f + 22.0f});
        hero->addChild(bi, 3);
    }
    if (auto* sn = label(std::to_string(streak), 24.0f, p.text, true, 0.0f)) {
        sn->setAnchorPoint({0.5f, 0.5f});
        sn->setPosition({W - 24.0f - badgeW * 0.5f, heroH * 0.5f - 2.0f});
        hero->addChild(sn, 3);
    }
    if (auto* sl = label(streak == 1 ? "day streak" : "day streak", 10.5f, p.muted, false, 0.0f)) {
        sl->setAnchorPoint({0.5f, 0.5f});
        sl->setPosition({W - 24.0f - badgeW * 0.5f, heroH * 0.5f - 24.0f});
        hero->addChild(sl, 3);
    }

    // ------------------------------------------------------------------ widget grid
    const float areaY = 6.0f;
    const float areaH = heroY - 12.0f - areaY;
    auto* scroll = scrollArea(page, {W, areaH});
    if (!scroll) return;
    scroll->setPosition({M + W * 0.5f, areaY + areaH * 0.5f});
    auto* content = scroll->m_contentLayer;

    const float gap = 14.0f;
    const float colW = (W - gap) * 0.5f;
    struct Placement {
        std::string id;
        int col;
        float top;
        float h;
    };
    std::vector<Placement> placements;
    float colH[2] = {0.0f, 0.0f};
    for (auto const& id : profile.layout.widgets) {
        if (isHidden(profile.layout, id)) continue;
        float h = widgetHeight(id);
        int col = colH[0] <= colH[1] ? 0 : 1;
        placements.push_back({id, col, colH[col], h});
        colH[col] += h + gap;
    }
    float contentH = std::max(colH[0], colH[1]);
    contentH = std::max(contentH - gap, areaH);
    for (auto const& pl : placements) {
        auto* wnode = buildWidget(pl.id, colW, pl.h, host);
        if (!wnode) continue;
        float x = static_cast<float>(pl.col) * (colW + gap);
        float y = contentH - pl.top - pl.h;
        wnode->setPosition({x, y});
        content->addChild(wnode, 2);
    }
    finishScroll(scroll, {W, areaH}, contentH);

    if (placements.empty()) {
        auto* e = emptyState("customize", "All widgets are hidden", "Enable widgets in Customize > Dashboard widgets", {W, 240.0f});
        e->setPosition({M, areaY + areaH * 0.5f - 120.0f});
        page->addChild(e, 3);
    }
}

} // namespace runflow::ui
