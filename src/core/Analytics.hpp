#pragma once

#include "Model.hpp"
#include "Themes.hpp"

#include <string>
#include <vector>

namespace rf {

struct Hotspot {
    int bucket = 0; // 0..19 -> bucket*5 .. bucket*5+5
    int count = 0;
    double share = 0.0; // 0..1 of deaths
};

struct Summary {
    int attempts = 0;
    int practiceAttempts = 0;
    int completions = 0;
    int newBests = 0;
    int sessions = 0;
    double seconds = 0.0;

    bool empty() const { return attempts == 0 && practiceAttempts == 0 && seconds <= 0.0; }
};

struct TrendInfo {
    bool enough = false;
    double delta = 0.0; // percentage points
    int recentCount = 0;
    double recentAvg = 0.0;
    double previousAvg = 0.0;
};

struct AchievementDef {
    std::string id;
    std::string name;
    std::string description;
    std::string icon;
    std::string hint;
    std::string rewardAccent;
    bool (*check)(Profile const&);
};

/// 0..100: how tightly a set of attempt percents cluster around their best.
double consistency(std::vector<int> const& percents);

Summary todaySummary(Profile const& p, i64 nowMs);
Summary weekSummary(Profile const& p, i64 nowMs);
Summary rangeSummary(Profile const& p, i64 fromMs, i64 toMs);
TrendInfo recentTrend(Profile const& p);
int streakDays(Profile const& p, i64 nowMs);

std::vector<Hotspot> hotspots(LevelRecord const& rec, bool practice, int limit = 5);
std::vector<int> deathBucketCounts(LevelRecord const& rec, bool practice);
LevelRecord const* lastPlayedLevel(Profile const& p);
std::vector<LevelRecord const*> recentLevels(Profile const& p, size_t limit);
std::vector<LevelRecord const*> bestLevels(Profile const& p, size_t limit);
int countCompletedLevels(Profile const& p);
int countActiveDays(Profile const& p);
Session const* lastSession(Profile const& p);
Session const* previousSessionFor(Profile const& p, Session const& s);

std::vector<AchievementDef> const& achievements();
AchievementDef const* findAchievement(std::string const& id);
bool isAccentUnlocked(Profile const& p, AccentDef const& accent);
std::string accentUnlockRequirement(Profile const& p, AccentDef const& accent);

} // namespace rf
