#include "Analytics.hpp"

#include "Format.hpp"

#include <algorithm>
#include <cmath>

namespace rf {

double consistency(std::vector<int> const& percents) {
    if (percents.empty()) return 0.0;
    int best = 0;
    for (int v : percents) best = std::max(best, v);
    double sumDev = 0.0;
    for (int v : percents) sumDev += static_cast<double>(best - v);
    double meanDev = sumDev / static_cast<double>(percents.size());
    double score = 100.0 - meanDev * 2.5;
    if (score < 0.0) score = 0.0;
    if (score > 100.0) score = 100.0;
    return score;
}

Summary rangeSummary(Profile const& p, i64 fromMs, i64 toMs) {
    Summary s;
    for (auto const& [key, day] : p.days) {
        (void)key;
        // day keys are local dates; convert the range to date keys of its bounds
        if (key < fmt::dayKey(fromMs) || key > fmt::dayKey(toMs)) continue;
        s.attempts += day.attempts;
        s.practiceAttempts += day.practiceAttempts;
        s.completions += day.completions;
        s.newBests += day.newBests;
        s.sessions += day.sessions;
        s.seconds += day.seconds;
    }
    return s;
}

Summary todaySummary(Profile const& p, i64 nowMs) {
    auto it = p.days.find(fmt::dayKey(nowMs));
    if (it == p.days.end()) return {};
    auto const& d = it->second;
    Summary s;
    s.attempts = d.attempts;
    s.practiceAttempts = d.practiceAttempts;
    s.completions = d.completions;
    s.newBests = d.newBests;
    s.sessions = d.sessions;
    s.seconds = d.seconds;
    return s;
}

Summary weekSummary(Profile const& p, i64 nowMs) {
    return rangeSummary(p, nowMs - 6LL * 86400000LL, nowMs);
}

TrendInfo recentTrend(Profile const& p) {
    TrendInfo t;
    std::vector<int> normal;
    for (auto const& s : p.sessions) {
        if (s.practice || s.attempts < 3) continue;
        normal.push_back(s.bestPercent);
    }
    if (normal.size() < 4) return t;
    size_t n = std::min<size_t>(5, normal.size() / 2);
    double recent = 0.0, previous = 0.0;
    for (size_t i = 0; i < n; ++i) {
        recent += normal[normal.size() - 1 - i];
        previous += normal[normal.size() - 1 - n - i];
    }
    t.enough = true;
    t.recentCount = static_cast<int>(n);
    t.recentAvg = recent / static_cast<double>(n);
    t.previousAvg = previous / static_cast<double>(n);
    t.delta = t.recentAvg - t.previousAvg;
    return t;
}

int streakDays(Profile const& p, i64 nowMs) {
    int streak = 0;
    // allow the streak to start today or yesterday
    i64 day = nowMs;
    auto active = [&](i64 ts) {
        auto it = p.days.find(fmt::dayKey(ts));
        if (it == p.days.end()) return false;
        auto const& d = it->second;
        return d.attempts > 0 || d.practiceAttempts > 0;
    };
    if (!active(day)) {
        day -= 86400000LL;
        if (!active(day)) return 0;
    }
    while (active(day) && streak < 3660) {
        ++streak;
        day -= 86400000LL;
    }
    return streak;
}

std::vector<int> deathBucketCounts(LevelRecord const& rec, bool practice) {
    auto const& arr = practice ? rec.practiceDeathBuckets : rec.deathBuckets;
    return std::vector<int>(arr.begin(), arr.end());
}

std::vector<Hotspot> hotspots(LevelRecord const& rec, bool practice, int limit) {
    auto const& arr = practice ? rec.practiceDeathBuckets : rec.deathBuckets;
    int total = 0;
    for (int c : arr) total += c;
    std::vector<Hotspot> out;
    if (total <= 0) return out;
    for (int i = 0; i < kDeathBuckets; ++i) {
        if (arr[static_cast<size_t>(i)] > 0) {
            out.push_back({i, arr[static_cast<size_t>(i)], static_cast<double>(arr[static_cast<size_t>(i)]) / total});
        }
    }
    std::stable_sort(out.begin(), out.end(), [](Hotspot const& a, Hotspot const& b) { return a.count > b.count; });
    if (limit > 0 && out.size() > static_cast<size_t>(limit)) out.resize(static_cast<size_t>(limit));
    return out;
}

LevelRecord const* lastPlayedLevel(Profile const& p) {
    LevelRecord const* best = nullptr;
    for (auto const& l : p.levels) {
        if (!best || l.lastPlayedAt > best->lastPlayedAt) best = &l;
    }
    return best;
}

std::vector<LevelRecord const*> recentLevels(Profile const& p, size_t limit) {
    std::vector<LevelRecord const*> out;
    for (auto const& l : p.levels) out.push_back(&l);
    std::sort(out.begin(), out.end(), [](LevelRecord const* a, LevelRecord const* b) {
        return a->lastPlayedAt > b->lastPlayedAt;
    });
    if (out.size() > limit) out.resize(limit);
    return out;
}

std::vector<LevelRecord const*> bestLevels(Profile const& p, size_t limit) {
    std::vector<LevelRecord const*> out;
    for (auto const& l : p.levels) out.push_back(&l);
    std::sort(out.begin(), out.end(), [](LevelRecord const* a, LevelRecord const* b) {
        if (a->completed != b->completed) return a->completed;
        if (a->bestPercent != b->bestPercent) return a->bestPercent > b->bestPercent;
        return a->lastPlayedAt > b->lastPlayedAt;
    });
    if (out.size() > limit) out.resize(limit);
    return out;
}

int countCompletedLevels(Profile const& p) {
    int n = 0;
    for (auto const& l : p.levels) {
        if (l.completed) ++n;
    }
    return n;
}

int countActiveDays(Profile const& p) {
    int n = 0;
    for (auto const& [key, d] : p.days) {
        (void)key;
        if (d.attempts > 0 || d.practiceAttempts > 0) ++n;
    }
    return n;
}

Session const* lastSession(Profile const& p) {
    if (p.sessions.empty()) return nullptr;
    return &p.sessions.back();
}

Session const* previousSessionFor(Profile const& p, Session const& s) {
    // sessions are stored in chronological order; walk back to the previous one for the same level and mode
    bool found = false;
    for (auto it = p.sessions.rbegin(); it != p.sessions.rend(); ++it) {
        if (&*it == &s) {
            found = true;
            continue;
        }
        if (found) {
            if (it->levelKey == s.levelKey && it->practice == s.practice) return &*it;
        }
    }
    return nullptr;
}

namespace {

bool hasLevelAtLeast(Profile const& p, int percent) {
    for (auto const& l : p.levels) {
        if (l.bestPercent >= percent || l.completed) return true;
    }
    return false;
}

bool hasCompleted(Profile const& p) {
    for (auto const& l : p.levels) {
        if (l.completed) return true;
    }
    return false;
}

bool hasSteadySession(Profile const& p) {
    for (auto const& s : p.sessions) {
        if (s.practice || s.attempts < 10) continue;
        if (consistency(s.attemptPercents) >= 85.0) return true;
    }
    return false;
}

bool hasLongSession(Profile const& p) {
    for (auto const& s : p.sessions) {
        if (s.attempts >= 30) return true;
    }
    return false;
}

bool checkAttempts(Profile const& p, int n) { return p.counters.totalAttempts >= n; }
bool checkPractice(Profile const& p, int n) { return p.counters.totalPracticeAttempts >= n; }
bool checkBests(Profile const& p, int n) { return p.counters.totalNewBests >= n; }
bool checkLevels(Profile const& p, int n) { return static_cast<int>(p.levels.size()) >= n; }
bool checkCompletedLevels(Profile const& p, int n) { return countCompletedLevels(p) >= n; }
bool checkDays(Profile const& p, int n) { return countActiveDays(p) >= n; }

bool cFirstSteps(Profile const& p) { return checkAttempts(p, 1); }
bool cWarmingUp(Profile const& p) { return checkAttempts(p, 50); }
bool cDedicated(Profile const& p) { return checkAttempts(p, 500); }
bool cRelentless(Profile const& p) { return checkAttempts(p, 2000); }
bool cFirstPb(Profile const& p) { return checkBests(p, 1); }
bool cCenturion(Profile const& p) { return checkBests(p, 25); }
bool cQuarter(Profile const& p) { return hasLevelAtLeast(p, 25); }
bool cHalfway(Profile const& p) { return hasLevelAtLeast(p, 50); }
bool cNinety(Profile const& p) { return hasLevelAtLeast(p, 90); }
bool cFinisher(Profile const& p) { return hasCompleted(p); }
bool cCollector(Profile const& p) { return checkCompletedLevels(p, 3); }
bool cPracticePro(Profile const& p) { return checkPractice(p, 50); }
bool cSteady(Profile const& p) { return hasSteadySession(p); }
bool cExplorer(Profile const& p) { return checkLevels(p, 5); }
bool cRegular(Profile const& p) { return checkDays(p, 7); }
bool cLongHaul(Profile const& p) { return hasLongSession(p); }

} // namespace

std::vector<AchievementDef> const& achievements() {
    static std::vector<AchievementDef> const list = {
        {"first-steps", "First Steps", "Record your first attempt with RUNFLOW.", "play", "Play any level", "", cFirstSteps},
        {"warming-up", "Warming Up", "Reach 50 tracked attempts.", "bolt", "Reach 50 attempts", "", cWarmingUp},
        {"dedicated", "Dedicated", "Reach 500 tracked attempts.", "bolt", "Reach 500 attempts", "", cDedicated},
        {"relentless", "Relentless", "Reach 2,000 tracked attempts.", "bolt", "Reach 2,000 attempts", "", cRelentless},
        {"first-pb", "Breakthrough", "Set your first personal best.", "trophy", "Set a personal best", "", cFirstPb},
        {"centurion", "Centurion", "Earn 25 personal bests.", "trophy", "Earn 25 personal bests", "platinum", cCenturion},
        {"quarter", "Quarter Way", "Reach 25% on any level.", "target", "Reach 25% on a level", "", cQuarter},
        {"halfway", "Halfway There", "Reach 50% on any level.", "target", "Reach 50% on a level", "", cHalfway},
        {"ninety", "So Close", "Reach 90% on any level.", "target", "Reach 90% on a level", "ember", cNinety},
        {"finisher", "Finisher", "Complete any level.", "flag", "Complete a level", "gold", cFinisher},
        {"collector", "Collector", "Complete 3 different levels.", "flag", "Complete 3 levels", "", cCollector},
        {"practice-pro", "Practice Pro", "Reach 50 practice attempts.", "spark", "Reach 50 practice attempts", "", cPracticePro},
        {"steady", "Steady Hands", "Earn 85+ consistency in a session of 10+ attempts.", "stats", "85+ consistency, 10+ attempts in one session", "aurora", cSteady},
        {"explorer", "Explorer", "Play 5 different levels.", "home", "Play 5 different levels", "", cExplorer},
        {"regular", "Regular", "Play on 7 different days.", "clock", "Play on 7 different days", "", cRegular},
        {"long-haul", "Long Haul", "Finish a session with 30+ attempts.", "clock", "30+ attempts in one session", "", cLongHaul},
    };
    return list;
}

AchievementDef const* findAchievement(std::string const& id) {
    for (auto const& a : achievements()) {
        if (a.id == id) return &a;
    }
    return nullptr;
}

bool isAccentUnlocked(Profile const& p, AccentDef const& accent) {
    if (accent.unlockAchievement.empty()) return true;
    auto it = p.achievements.find(accent.unlockAchievement);
    return it != p.achievements.end() && it->second.unlocked;
}

std::string accentUnlockRequirement(Profile const& p, AccentDef const& accent) {
    if (isAccentUnlocked(p, accent)) return {};
    if (auto* a = findAchievement(accent.unlockAchievement)) {
        return "Unlock: " + a->name + " - " + a->hint;
    }
    return "Locked";
}

} // namespace rf
