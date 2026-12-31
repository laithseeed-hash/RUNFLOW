#include "Pages.hpp"

#include "Charts.hpp"
#include "../Runtime.hpp"
#include "../../core/Analytics.hpp"
#include "../../core/Format.hpp"

#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace runflow::ui {

namespace {

int g_activityTab = 0;

struct TabDef {
    char const* label;
    char const* icon;
};

TabDef const kTabs[3] = {{"Sessions", "bolt"}, {"Achievements", "star"}, {"Milestones", "flag"}};

// --------------------------------------------------------------------------- sessions tab

std::vector<CCNode*> buildSessionRows(float w, int64_t now) {
    auto p = pal();
    auto& rt = runtime();
    auto& profile = rt.store().profile;
    std::vector<CCNode*> rows;

    // week summary strip
    {
        auto summary = rf::weekSummary(profile, now);
        auto* strip = card({w, 62.0f}, true, false);
        if (auto* t = label("This week", 13.0f, p.accent, true, 0.0f)) {
            t->setAnchorPoint({0.0f, 0.5f});
            t->setPosition({18.0f, 42.0f});
            strip->addChild(t, 2);
        }
        std::string line = summary.empty()
                               ? std::string("No activity recorded this week yet.")
                               : rf::fmt::number(summary.attempts) + " attempts | " + std::to_string(summary.sessions) + " sessions | " +
                                     std::to_string(summary.newBests) + " PBs | " + rf::fmt::duration(summary.seconds);
        if (auto* l = label(line, 14.0f, p.text, false, w - 220.0f)) {
            l->setAnchorPoint({0.0f, 0.5f});
            l->setPosition({18.0f, 18.0f});
            strip->addChild(l, 2);
        }
        auto trend = rf::recentTrend(profile);
        if (trend.enough) {
            bool up = trend.delta > 0.05;
            bool down = trend.delta < -0.05;
            std::string txt = std::string(up ? "+" : "") + fmt::format("{:.1f}%", trend.delta) + " recent form";
            rf::Rgb col = up ? p.good : (down ? p.warn : p.muted);
            if (auto* t = label(txt, 12.5f, col, up, 170.0f)) {
                t->setAnchorPoint({1.0f, 0.5f});
                t->setPosition({w - 18.0f, 31.0f});
                strip->addChild(t, 2);
            }
        }
        rows.push_back(strip);
    }

    bool inclPractice = rt.cfg().b("stats-include-practice");
    int shown = 0;
    for (auto it = profile.sessions.rbegin(); it != profile.sessions.rend() && shown < 80; ++it) {
        auto const& s = *it;
        if (!inclPractice && s.practice) continue;
        ++shown;
        const float h = 92.0f;
        auto* rowNode = card({w, h}, false, false);
        std::string name = s.levelName.size() > 34 ? s.levelName.substr(0, 32) + ".." : s.levelName;
        if (auto* n = label(name, 15.0f, p.text, true, w - 190.0f)) {
            n->setAnchorPoint({0.0f, 0.5f});
            n->setPosition({18.0f, h - 24.0f});
            rowNode->addChild(n, 2);
        }
        if (s.practice) {
            float chipX = w - 132.0f;
            if (auto* chip = roundRect({64.0f, 18.0f}, p.accent2, 50, true)) {
                chip->setPosition({chipX, h - 24.0f});
                rowNode->addChild(chip, 2);
            }
            if (auto* cl = label("Practice", 10.5f, p.accent2, true, 0.0f)) {
                cl->setAnchorPoint({0.5f, 0.5f});
                cl->setPosition({chipX, h - 24.0f});
                rowNode->addChild(cl, 3);
            }
        }
        if (auto* pct = label(std::to_string(s.bestPercent) + "%", 18.0f, p.accent, true, 0.0f)) {
            pct->setAnchorPoint({1.0f, 0.5f});
            pct->setPosition({w - 18.0f, h - 24.0f});
            rowNode->addChild(pct, 2);
        }
        std::string sub = rf::fmt::dateTime(s.startedAt) + " | " + rf::fmt::duration(s.activeSeconds) + " | " +
                          rf::fmt::number(s.attempts) + " attempts";
        if (auto* sl = label(sub, 11.5f, p.muted, false, w - 200.0f)) {
            sl->setAnchorPoint({0.0f, 0.5f});
            sl->setPosition({18.0f, h - 46.0f});
            rowNode->addChild(sl, 2);
        }
        int delta = s.bestPercent - s.startBest;
        if (delta > 0) {
            if (auto* dl = label("+" + std::to_string(delta) + "% this session", 11.5f, p.good, true, 0.0f)) {
                dl->setAnchorPoint({1.0f, 0.5f});
                dl->setPosition({w - 18.0f, h - 46.0f});
                rowNode->addChild(dl, 2);
            }
        } else if (s.completed) {
            if (auto* dl = label("Completed", 11.5f, p.good, true, 0.0f)) {
                dl->setAnchorPoint({1.0f, 0.5f});
                dl->setPosition({w - 18.0f, h - 46.0f});
                rowNode->addChild(dl, 2);
            }
        }
        std::string consTxt = "Consistency " + (s.attempts >= 2 ? std::to_string(static_cast<int>(std::lround(rf::consistency(s.attemptPercents)))) : std::string("-"));
        double cons = rf::consistency(s.attemptPercents);
        rf::Rgb consCol = cons >= 85.0 ? p.good : (cons >= 65.0 ? p.text : p.muted);
        if (auto* cl = label(consTxt, 11.5f, consCol, false, 180.0f)) {
            cl->setAnchorPoint({0.0f, 0.5f});
            cl->setPosition({18.0f, h - 70.0f});
            rowNode->addChild(cl, 2);
        }
        if (!s.attemptPercents.empty()) {
            auto* strip2 = miniBarStrip(s.attemptPercents, {180.0f, 20.0f});
            strip2->setPosition({w - 198.0f, 12.0f});
            rowNode->addChild(strip2, 2);
        }
        rows.push_back(rowNode);
    }
    return rows;
}

// --------------------------------------------------------------------------- achievements tab

std::vector<CCNode*> buildAchievementCards(float w, float colW, int64_t now) {
    auto p = pal();
    auto& profile = runtime().store().profile;
    std::vector<CCNode*> out;
    for (auto const& d : rf::achievements()) {
        auto it = profile.achievements.find(d.id);
        bool unlocked = it != profile.achievements.end() && it->second.unlocked;
        int64_t unlockedAt = it != profile.achievements.end() ? it->second.unlockedAt : 0;
        const float h = 86.0f;
        auto* c = card({colW, h}, unlocked, false);
        float cx = 34.0f;
        float cy = h * 0.5f;
        if (auto* circle = roundRect({40.0f, 40.0f}, unlocked ? p.accent : p.border, unlocked ? 56 : 90, true)) {
            circle->setPosition({cx, cy});
            c->addChild(circle, 1);
        }
        if (auto* ic = icon(d.icon, 18.0f, unlocked ? p.accent : p.faint, 255)) {
            ic->setPosition({cx, cy});
            c->addChild(ic, 2);
        }
        if (!unlocked) {
            if (auto* lock = icon("lock", 11.0f, p.faint, 230)) {
                lock->setPosition({cx + 14.0f, cy - 13.0f});
                c->addChild(lock, 3);
            }
        } else {
            if (auto* check = icon("check", 12.0f, p.good, 255)) {
                check->setPosition({cx + 14.0f, cy + 14.0f});
                c->addChild(check, 3);
            }
        }
        if (auto* t = label(d.name, 13.5f, unlocked ? p.text : p.muted, true, colW - 84.0f)) {
            t->setAnchorPoint({0.0f, 0.5f});
            t->setPosition({62.0f, h - 24.0f});
            c->addChild(t, 2);
        }
        std::string desc = unlocked ? d.description : ("Hint: " + d.hint);
        if (auto* dl = label(desc, 11.0f, unlocked ? p.muted : p.faint, false, colW - 78.0f)) {
            dl->setAnchorPoint({0.0f, 0.5f});
            dl->setPosition({62.0f, h - 43.0f});
            c->addChild(dl, 2);
        }
        std::string footer;
        rf::Rgb fcol = p.faint;
        if (unlocked) {
            footer = "Unlocked " + rf::fmt::relative(unlockedAt, now);
            fcol = p.good;
        } else {
            footer = "Locked";
        }
        if (d.rewardAccent != "") {
            if (auto* acc = rf::findAccent(d.rewardAccent)) {
                footer += std::string(" | Reward: ") + acc->name + " accent";
            }
        }
        if (auto* fl = label(footer, 10.5f, fcol, unlocked, colW - 78.0f)) {
            fl->setAnchorPoint({0.0f, 0.5f});
            fl->setPosition({62.0f, h - 63.0f});
            c->addChild(fl, 2);
        }
        out.push_back(c);
    }
    return out;
}

// --------------------------------------------------------------------------- milestones tab

std::vector<CCNode*> buildMilestoneRows(float w, int64_t now) {
    auto p = pal();
    auto& profile = runtime().store().profile;
    std::vector<CCNode*> out;
    int shown = 0;
    for (auto it = profile.milestones.rbegin(); it != profile.milestones.rend() && shown < 80; ++it, ++shown) {
        auto const& m = *it;
        const float h = 56.0f;
        auto* rowNode = card({w, h}, false, false);
        std::string chipTxt = m.label.empty() ? std::to_string(m.percent) + "%" : m.label;
        if (auto* chip = roundRect({48.0f, 24.0f}, p.accent, 48, true)) {
            chip->setPosition({42.0f, h * 0.5f});
            rowNode->addChild(chip, 1);
        }
        if (auto* cl = label(chipTxt, 12.0f, p.accent, true, 44.0f)) {
            cl->setAnchorPoint({0.5f, 0.5f});
            if (chipTxt.size() > 5) cl->setScale(cl->getScale() * 0.8f);
            cl->setPosition({42.0f, h * 0.5f});
            rowNode->addChild(cl, 2);
        }
        std::string name = m.levelName.size() > 36 ? m.levelName.substr(0, 34) + ".." : m.levelName;
        if (auto* nl = label(name, 13.5f, p.text, true, w - 280.0f)) {
            nl->setAnchorPoint({0.0f, 0.5f});
            nl->setPosition({78.0f, h * 0.5f + 9.0f});
            rowNode->addChild(nl, 2);
        }
        if (auto* sl = label("Reached " + std::to_string(m.percent) + "%", 11.0f, p.muted, false, w - 280.0f)) {
            sl->setAnchorPoint({0.0f, 0.5f});
            sl->setPosition({78.0f, h * 0.5f - 10.0f});
            rowNode->addChild(sl, 2);
        }
        if (auto* dl = label(rf::fmt::dateTime(m.timeMs), 11.0f, p.muted, false, 110.0f)) {
            dl->setAnchorPoint({1.0f, 0.5f});
            dl->setPosition({w - 18.0f, h * 0.5f + 9.0f});
            rowNode->addChild(dl, 2);
        }
        if (auto* rl = label(rf::fmt::relative(m.timeMs, now), 11.0f, p.faint, false, 110.0f)) {
            rl->setAnchorPoint({1.0f, 0.5f});
            rl->setPosition({w - 18.0f, h * 0.5f - 10.0f});
            rowNode->addChild(rl, 2);
        }
        out.push_back(rowNode);
    }
    return out;
}

/// Places nodes top-down inside a scroll layer and finalises the scroll content.
void placeColumn(geode::ScrollLayer* scroll, CCSize view, std::vector<CCNode*> const& nodes, std::vector<float> const& heights,
                 std::vector<float> const& gaps) {
    float contentH = 0.0f;
    for (size_t i = 0; i < nodes.size(); ++i) contentH += heights[i] + (i < gaps.size() ? gaps[i] : gaps.back());
    float cursor = 0.0f;
    for (size_t i = 0; i < nodes.size(); ++i) {
        nodes[i]->setPosition({0.0f, contentH - cursor - heights[i]});
        scroll->m_contentLayer->addChild(nodes[i], 2);
        cursor += heights[i] + (i < gaps.size() ? gaps[i] : gaps.back());
    }
    finishScroll(scroll, view, std::max(contentH, view.height));
}

} // namespace

void buildActivityPage(CCNode* page, PageHost host) {
    auto p = pal();
    auto& profile = runtime().store().profile;
    const float M = 24.0f;
    const float W = kPageW - M * 2.0f;
    const int64_t now = nowMs();

    // ------------------------------------------------------------------ tab bar
    const float barH = 38.0f;
    const float barY = kPageH - 18.0f - barH;
    if (auto* barBg = roundRect({W, barH}, p.card, surfaceAlpha(0.96f))) {
        barBg->setPosition({M + W * 0.5f, barY + barH * 0.5f});
        page->addChild(barBg, 1);
    }
    const float tabW = (W - 8.0f) / 3.0f;
    auto* tabMenu = CCMenu::create();
    tabMenu->setPosition({0.0f, 0.0f});
    page->addChild(tabMenu, 6);
    for (int i = 0; i < 3; ++i) {
        bool active = g_activityTab == i;
        float cx = M + 4.0f + tabW * (static_cast<float>(i) + 0.5f);
        float cy = barY + barH * 0.5f;
        if (active) {
            if (auto* pill = roundRect({tabW - 4.0f, barH - 6.0f}, p.accent, p.light ? 36 : 44, true)) {
                pill->setPosition({cx, cy});
                page->addChild(pill, 2);
            }
        }
        if (auto* ic = icon(kTabs[i].icon, 14.0f, active ? p.accent : p.muted, 255)) {
            ic->setPosition({cx - 48.0f, cy});
            page->addChild(ic, 3);
        }
        if (auto* l = label(kTabs[i].label, 14.5f, active ? p.accent : p.muted, active, 0.0f)) {
            l->setAnchorPoint({0.5f, 0.5f});
            l->setPosition({cx + 8.0f, cy});
            page->addChild(l, 3);
        }
        auto* hitArea = CCNode::create();
        hitArea->setContentSize({tabW, barH});
        auto* hit = CCMenuItemExt::createSpriteExtra(hitArea, [i, host](CCMenuItemSpriteExtra*) {
            if (g_activityTab == i) return;
            g_activityTab = i;
            if (host.refresh) host.refresh();
        });
        if (hit) {
            hit->setPosition({cx, cy});
            tabMenu->addChild(hit);
        }
    }

    // ------------------------------------------------------------------ content
    const float viewY = 6.0f;
    const float viewH = barY - 10.0f - viewY;
    const float listW = W - 10.0f;
    auto* scroll = scrollArea(page, {W, viewH});
    if (!scroll) return;
    scroll->setPosition({M + W * 0.5f, viewY + viewH * 0.5f});

    if (g_activityTab == 0) {
        auto rows = buildSessionRows(listW, now);
        if (profile.sessions.empty()) {
            auto* e = emptyState("bolt", "No sessions yet", "Play a level and each session will be listed here", {listW, 260.0f});
            e->setPosition({0.0f, (viewH - 260.0f) * 0.5f});
            scroll->m_contentLayer->addChild(e, 2);
            finishScroll(scroll, {W, viewH}, viewH);
            return;
        }
        std::vector<float> heights;
        heights.push_back(62.0f);
        for (size_t i = 1; i < rows.size(); ++i) heights.push_back(92.0f);
        std::vector<float> gaps;
        gaps.push_back(12.0f);
        for (size_t i = 1; i < rows.size(); ++i) gaps.push_back(8.0f);
        gaps[gaps.size() - 1] = 4.0f;
        placeColumn(scroll, {W, viewH}, rows, heights, gaps);
    } else if (g_activityTab == 1) {
        auto cards = buildAchievementCards(listW, (listW - 12.0f) * 0.5f, now);
        int unlocked = 0;
        for (auto const& d : rf::achievements()) {
            auto it = profile.achievements.find(d.id);
            if (it != profile.achievements.end() && it->second.unlocked) ++unlocked;
        }
        auto* head = card({listW, 46.0f}, true, false);
        std::string txt = std::to_string(unlocked) + " of " + std::to_string(cards.size()) +
                          " unlocked | Finish a reward achievement to unlock a new accent";
        if (auto* l = label(txt, 12.5f, p.text, false, listW - 36.0f)) {
            l->setAnchorPoint({0.0f, 0.5f});
            l->setPosition({18.0f, 23.0f});
            head->addChild(l, 2);
        }

        // two-column grid, top-down
        float colW = (listW - 12.0f) * 0.5f;
        int rowsN = static_cast<int>((cards.size() + 1) / 2);
        float gridH = static_cast<float>(rowsN) * (86.0f + 8.0f) - 8.0f;
        float contentH = std::max(46.0f + 12.0f + gridH, viewH);
        head->setPosition({0.0f, contentH - 46.0f});
        scroll->m_contentLayer->addChild(head, 2);
        float gridTop = contentH - 46.0f - 12.0f;
        for (size_t i = 0; i < cards.size(); ++i) {
            int rowIdx = static_cast<int>(i / 2);
            int colIdx = static_cast<int>(i % 2);
            float y = gridTop - static_cast<float>(rowIdx) * (86.0f + 8.0f) - 86.0f;
            cards[i]->setPosition({static_cast<float>(colIdx) * (colW + 12.0f), y});
            scroll->m_contentLayer->addChild(cards[i], 2);
        }
        finishScroll(scroll, {W, viewH}, contentH);
    } else {
        if (profile.milestones.empty()) {
            auto* e = emptyState("flag", "No milestones yet", "Reach 10%, 20% ... 90% on a level to build your timeline", {listW, 260.0f});
            e->setPosition({0.0f, (viewH - 260.0f) * 0.5f});
            scroll->m_contentLayer->addChild(e, 2);
            finishScroll(scroll, {W, viewH}, viewH);
            return;
        }
        auto rows = buildMilestoneRows(listW, now);
        std::vector<float> heights;
        std::vector<float> gaps;
        // summary row
        auto* head = card({listW, 46.0f}, true, false);
        std::string txt = std::to_string(profile.milestones.size()) + " milestones reached | 10% steps per level";
        if (auto* l = label(txt, 12.5f, p.text, false, listW - 36.0f)) {
            l->setAnchorPoint({0.0f, 0.5f});
            l->setPosition({18.0f, 23.0f});
            head->addChild(l, 2);
        }
        std::vector<CCNode*> nodes;
        nodes.push_back(head);
        heights.push_back(46.0f);
        gaps.push_back(12.0f);
        for (auto* r : rows) {
            nodes.push_back(r);
            heights.push_back(56.0f);
            gaps.push_back(8.0f);
        }
        gaps[gaps.size() - 1] = 4.0f;
        placeColumn(scroll, {W, viewH}, nodes, heights, gaps);
    }
}

} // namespace runflow::ui
