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

std::string g_statsLevelKey;
int g_statsPendingIdx = -1;

void colHeader(CCNode* parent, float x, float y, std::string const& iconName, std::string const& title, float maxW) {
    auto p = pal();
    if (auto* ic = icon(iconName, 14.0f, p.accent, 255)) {
        ic->setPosition({x + 7.0f, y});
        parent->addChild(ic, 2);
    }
    if (auto* l = label(title, 13.5f, p.accent, true, maxW)) {
        l->setAnchorPoint({0.0f, 0.5f});
        l->setPosition({x + 20.0f, y});
        parent->addChild(l, 2);
    }
}

void row(CCNode* parent, float x, float y, std::string const& left, std::string const& right, float maxW, bool boldRight = false) {
    auto p = pal();
    if (auto* l = label(left, 12.5f, p.muted, false, maxW * 0.6f)) {
        l->setAnchorPoint({0.0f, 0.5f});
        l->setPosition({x, y});
        parent->addChild(l, 2);
    }
    if (auto* r = label(right, 12.5f, p.text, boldRight, maxW * 0.5f)) {
        r->setAnchorPoint({1.0f, 0.5f});
        r->setPosition({x + maxW, y});
        parent->addChild(r, 2);
    }
}

} // namespace

void buildStatsPage(CCNode* page, PageHost host) {
    auto p = pal();
    auto& rt = runtime();
    auto& profile = rt.store().profile;
    const float M = 24.0f;
    const float W = kPageW - M * 2.0f;

    bool inclPractice = rt.cfg().b("stats-include-practice");
    bool areaChart = rt.cfg().s("graph-style") == "area";
    auto levels = rf::recentLevels(profile, 8);
    if (levels.empty()) {
        auto* e = emptyState("stats", "No statistics yet", "Play a level and RUNFLOW will start building your history", {W, 300.0f});
        e->setPosition({M, kPageH * 0.5f - 150.0f});
        page->addChild(e, 2);
        return;
    }

    // resolve selection: an explicit index from the arrows wins, otherwise the remembered key
    rf::LevelRecord const* rec = nullptr;
    int selIdx = 0;
    if (g_statsPendingIdx >= 0) {
        selIdx = std::clamp(g_statsPendingIdx, 0, static_cast<int>(levels.size()) - 1);
        g_statsPendingIdx = -1;
        rec = levels[static_cast<size_t>(selIdx)];
        g_statsLevelKey = rec->key;
    }
    if (!rec) {
        for (size_t i = 0; i < levels.size(); ++i) {
            if (levels[i]->key == g_statsLevelKey) {
                rec = levels[i];
                selIdx = static_cast<int>(i);
                break;
            }
        }
    }
    if (!rec) {
        rec = levels[0];
        selIdx = 0;
        g_statsLevelKey = rec->key;
    }

    // ------------------------------------------------------------------ selector
    const float selH = 66.0f;
    const float selY = kPageH - 18.0f - selH;
    auto* sel = card({W, selH}, false, true);
    sel->setPosition({M, selY});
    page->addChild(sel, 2);

    if (auto* ic = icon("play", 18.0f, p.accent, 255)) {
        ic->setPosition({26.0f, selH * 0.5f});
        sel->addChild(ic, 2);
    }
    std::string title = rec->name.size() > 34 ? rec->name.substr(0, 32) + ".." : rec->name;
    if (auto* t = label(title, 17.5f, p.text, true, W - 190.0f)) {
        t->setAnchorPoint({0.0f, 0.5f});
        t->setPosition({46.0f, selH * 0.5f + 11.0f});
        sel->addChild(t, 2);
    }
    int shownAttempts = rec->attempts + (inclPractice ? rec->practiceAttempts : 0);
    double shownSeconds = rec->playSeconds + (inclPractice ? rec->practiceSeconds : 0.0);
    std::string sub = std::string(rf::fmt::difficultyName(rec->difficulty)) + " | best " + std::to_string(rec->bestPercent) +
                      "% | " + rf::fmt::number(shownAttempts) + " attempts | " + rf::fmt::duration(shownSeconds);
    if (auto* s = label(sub, 11.5f, p.muted, false, W - 190.0f)) {
        s->setAnchorPoint({0.0f, 0.5f});
        s->setPosition({46.0f, selH * 0.5f - 11.0f});
        sel->addChild(s, 2);
    }

    auto* menu = CCMenu::create();
    menu->setPosition({0.0f, 0.0f});
    sel->addChild(menu, 6);
    int levelCount = static_cast<int>(levels.size());
    auto* prev = button(menu, "<", Btn::Secondary, {32.0f, 30.0f}, [host, levelCount, selIdx]() {
        g_statsPendingIdx = (selIdx - 1 + levelCount) % levelCount;
        if (host.refresh) host.refresh();
    });
    auto* nextBtn = button(menu, ">", Btn::Secondary, {32.0f, 30.0f}, [host, levelCount, selIdx]() {
        g_statsPendingIdx = (selIdx + 1) % levelCount;
        if (host.refresh) host.refresh();
    });
    if (prev) prev->setPosition({W - 100.0f, selH * 0.5f});
    if (nextBtn) nextBtn->setPosition({W - 40.0f, selH * 0.5f});
    if (auto* idx = label(std::to_string(selIdx + 1) + " / " + std::to_string(levels.size()), 11.5f, p.muted, true, 0.0f)) {
        idx->setAnchorPoint({0.5f, 0.5f});
        idx->setPosition({W - 70.0f, selH * 0.5f});
        sel->addChild(idx, 3);
    }

    // ------------------------------------------------------------------ charts row
    const float rowH = 214.0f;
    const float rowY = selY - 14.0f - rowH;
    const float leftW = 484.0f;
    const float rightW = W - leftW - 14.0f;

    auto* chartCard = card({leftW, rowH}, false, true);
    chartCard->setPosition({M, rowY});
    page->addChild(chartCard, 2);
    colHeader(chartCard, 20.0f, rowH - 24.0f, "stats", "Progress over time", leftW - 220.0f);
    if (auto* hint = label(areaChart ? "Best progress per run" : "Best progress per run (line)", 10.8f, p.faint, false, 180.0f)) {
        hint->setAnchorPoint({1.0f, 0.5f});
        hint->setPosition({leftW - 20.0f, rowH - 24.0f});
        chartCard->addChild(hint, 2);
    }

    std::vector<int> progress;
    progress.reserve(rec->history.size());
    for (auto const& point : rec->history) {
        if (!inclPractice && point.practice) continue;
        progress.push_back(point.percent);
    }
    if (progress.size() < 2) {
        auto* e = emptyState("stats", "Not enough progress yet", "Set a few personal bests to see your progress graph", {leftW - 40.0f, 130.0f});
        e->setPosition({20.0f, 26.0f});
        chartCard->addChild(e, 3);
    } else {
        auto* chart = progressChart(progress, {leftW - 40.0f, 160.0f}, areaChart, 100);
        chart->setPosition({20.0f, 20.0f});
        chartCard->addChild(chart, 3);
    }

    auto* sessCard = card({rightW, rowH}, false, true);
    sessCard->setPosition({M + leftW + 14.0f, rowY});
    page->addChild(sessCard, 2);
    colHeader(sessCard, 18.0f, rowH - 24.0f, "bolt", "Session bests", rightW - 90.0f);
    if (auto* hint = label("Last 7", 10.8f, p.faint, false, 60.0f)) {
        hint->setAnchorPoint({1.0f, 0.5f});
        hint->setPosition({rightW - 18.0f, rowH - 24.0f});
        sessCard->addChild(hint, 2);
    }
    std::vector<int> sessBests;
    for (auto const& s : profile.sessions) {
        if (s.levelKey != rec->key) continue;
        if (!inclPractice && s.practice) continue;
        sessBests.push_back(s.bestPercent);
    }
    if (sessBests.size() > 7) sessBests.erase(sessBests.begin(), sessBests.end() - 7);
    if (sessBests.empty()) {
        auto* e = emptyState("bolt", "No sessions", "Session bests appear here after you play", {rightW - 36.0f, 130.0f});
        e->setPosition({18.0f, 26.0f});
        sessCard->addChild(e, 3);
    } else {
        int bestIdx = 0;
        for (int i = 1; i < static_cast<int>(sessBests.size()); ++i) {
            if (sessBests[static_cast<size_t>(i)] >= sessBests[static_cast<size_t>(bestIdx)]) bestIdx = i;
        }
        auto* bars = sessionBars(sessBests, {rightW - 36.0f, 164.0f}, bestIdx, true);
        bars->setPosition({18.0f, 16.0f});
        sessCard->addChild(bars, 3);
    }

    // ------------------------------------------------------------------ overview row
    const float ovH = rowY - 14.0f - 8.0f;
    const float ovY = 8.0f;
    auto* ov = card({W, ovH}, false, true);
    ov->setPosition({M, ovY});
    page->addChild(ov, 2);
    const float colW = (W - 40.0f) / 3.0f;

    int64_t now = nowMs();

    // column 1: overview
    {
        float x = 20.0f;
        colHeader(ov, x, ovH - 24.0f, "stats", "Overview", colW - 10.0f);
        float y = ovH - 50.0f;
        const float step = 20.0f;
        row(ov, x, y, "Best", rec->completed ? "100% (completed)" : std::to_string(rec->bestPercent) + "%", colW - 14.0f, true);
        y -= step;
        row(ov, x, y, "Attempts", rf::fmt::number(shownAttempts) + (inclPractice && rec->practiceAttempts > 0 ? " (+" + rf::fmt::number(rec->practiceAttempts) + " practice)" : ""), colW - 14.0f, true);
        y -= step;
        row(ov, x, y, "Play time", rf::fmt::duration(shownSeconds), colW - 14.0f, true);
        y -= step;
        int sessionCount = 0;
        for (auto const& s : profile.sessions) {
            if (s.levelKey == rec->key && (inclPractice || !s.practice)) ++sessionCount;
        }
        row(ov, x, y, "Sessions", std::to_string(sessionCount), colW - 14.0f, true);
        y -= step;
        int msCount = 0;
        for (auto const& m : profile.milestones) {
            if (m.levelKey == rec->key) ++msCount;
        }
        row(ov, x, y, "Milestones", std::to_string(msCount), colW - 14.0f, true);
        y -= step;
        row(ov, x, y, "First played", rf::fmt::relative(rec->firstPlayedAt, now), colW - 14.0f, true);
        y -= step;
        row(ov, x, y, "Last played", rf::fmt::relative(rec->lastPlayedAt, now), colW - 14.0f, true);
    }

    // column 2: consistency
    {
        float x = 20.0f + colW + 10.0f;
        colHeader(ov, x, ovH - 24.0f, "target", "Consistency", colW - 10.0f);
        auto const& recent = rec->recentAttempts;
        double cons = rf::consistency(recent);
        bool hasData = recent.size() >= 2;
        rf::Rgb consCol = !hasData ? p.muted : (cons >= 85.0 ? p.good : (cons >= 65.0 ? p.text : p.warn));
        if (auto* big = label(hasData ? std::to_string(static_cast<int>(std::lround(cons))) : "-", 30.0f, consCol, true, colW - 20.0f)) {
            big->setAnchorPoint({0.0f, 0.5f});
            big->setPosition({x, ovH - 62.0f});
            ov->addChild(big, 2);
        }
        if (auto* unit = label("/ 100", 12.0f, p.muted, false, 0.0f)) {
            unit->setAnchorPoint({0.0f, 0.5f});
            unit->setPosition({x + 56.0f, ovH - 68.0f});
            ov->addChild(unit, 2);
        }
        auto* meter = meterBar({colW - 18.0f, 6.0f}, hasData ? static_cast<float>(cons / 100.0) : 0.0f, consCol);
        meter->setPosition({x, ovH - 88.0f});
        ov->addChild(meter, 2);

        std::string verdict = !hasData ? "Needs 2+ finished attempts"
                              : cons >= 85.0 ? "Very consistent runs"
                              : cons >= 65.0 ? "Reasonably consistent"
                                             : "High variance between runs";
        if (auto* v = label(verdict, 11.5f, p.muted, false, colW - 14.0f)) {
            v->setAnchorPoint({0.0f, 0.5f});
            v->setPosition({x, ovH - 104.0f});
            ov->addChild(v, 2);
        }
        double mean = 0.0;
        double stddev = 0.0;
        if (!recent.empty()) {
            for (int v : recent) mean += v;
            mean /= static_cast<double>(recent.size());
            for (int v : recent) stddev += (v - mean) * (v - mean);
            stddev = std::sqrt(stddev / static_cast<double>(recent.size()));
        }
        float y = ovH - 128.0f;
        const float step = 21.0f;
        row(ov, x, y, "Average death", recent.empty() ? "-" : std::to_string(static_cast<int>(std::lround(mean))) + "%", colW - 14.0f, true);
        y -= step;
        int lo = static_cast<int>(std::lround(mean - stddev));
        int hi = static_cast<int>(std::lround(mean + stddev));
        row(ov, x, y, "Typical run", recent.empty() ? "-" : std::to_string(lo) + "% - " + std::to_string(hi) + "%", colW - 14.0f, true);
    }

    // column 3: trouble spots
    {
        float x = 20.0f + (colW + 10.0f) * 2.0f;
        colHeader(ov, x, ovH - 24.0f, "flag", "Trouble spots", colW - 10.0f);
        auto spots = rf::hotspots(*rec, false, 4);
        if (spots.empty()) {
            if (auto* h = label("No deaths recorded yet.", 12.0f, p.muted, false, colW - 14.0f)) {
                h->setAnchorPoint({0.0f, 0.5f});
                h->setPosition({x, ovH - 54.0f});
                ov->addChild(h, 2);
            }
            if (auto* h2 = label("Sections where you die most will show up here.", 11.0f, p.faint, false, colW - 14.0f)) {
                h2->setAnchorPoint({0.0f, 0.5f});
                h2->setPosition({x, ovH - 74.0f});
                ov->addChild(h2, 2);
            }
        } else {
            float y = ovH - 52.0f;
            double topShare = spots.front().share > 0.0 ? spots.front().share : 1.0;
            for (auto const& h : spots) {
                std::string range = std::to_string(h.bucket * 5) + "-" + std::to_string(h.bucket * 5 + 5) + "%";
                if (auto* l = label(range, 12.5f, p.text, true, 70.0f)) {
                    l->setAnchorPoint({0.0f, 0.5f});
                    l->setPosition({x, y});
                    ov->addChild(l, 2);
                }
                float barW = colW - 18.0f - 104.0f;
                auto* meter = meterBar({barW, 6.0f}, static_cast<float>(h.share / topShare), p.warn);
                meter->setPosition({x + 72.0f, y - 3.0f});
                ov->addChild(meter, 2);
                if (auto* c = label("x" + std::to_string(h.count), 11.5f, p.muted, false, 44.0f)) {
                    c->setAnchorPoint({1.0f, 0.5f});
                    c->setPosition({x + colW - 14.0f, y});
                    ov->addChild(c, 2);
                }
                y -= 27.0f;
            }
            if (auto* note = label("Deaths by progress range", 10.5f, p.faint, false, colW - 14.0f)) {
                note->setAnchorPoint({0.0f, 0.5f});
                note->setPosition({x, y - 2.0f});
                ov->addChild(note, 2);
            }
        }
    }
}

} // namespace runflow::ui
