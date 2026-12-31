#pragma once

#include "Json.hpp"
#include "Model.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace rf {

enum class EventKind { NewBest, Milestone, Achievement, Completed, GoalComplete, SessionSummary };

struct Event {
    EventKind kind = EventKind::NewBest;
    std::string title;
    std::string message;
    std::string icon;
};

using Events = std::vector<Event>;

/// Behaviour switches mirrored from the user's settings.
struct StoreOptions {
    bool trackAttempts = true;
    bool trackProgress = true;
    bool trackSessions = true;
    bool trackPractice = true;
    bool collectStats = true;
};

/// Owns the player profile and turns gameplay callbacks into records, progress and events.
class Store {
public:
    Profile profile;
    StoreOptions options;

    void reset(i64 nowMs);

    LevelRecord* findLevel(std::string const& key);
    LevelRecord const* findLevel(std::string const& key) const;
    LevelRecord& ensureLevel(LevelInfo const& info);

    ActiveSession const* active() const { return m_active.active ? &m_active : nullptr; }

    void beginLevel(LevelInfo const& info, bool practice, i64 nowMs);
    void beginAttempt(i64 nowMs);
    Events tick(int percent, double dtSeconds, i64 nowMs);
    Events onDeath(int percent, i64 nowMs);
    Events onComplete(i64 nowMs);
    Events onCheckpointAdded(int percent);
    Events onCheckpointRemoved();
    void setPractice(bool practice);
    Events endLevel(i64 nowMs);
    Events addGoal(std::string const& levelKey, int targetPercent, i64 nowMs);
    Events removeGoal(std::string const& goalId);
    Events evaluateAchievements(i64 nowMs);

    /// Consistency (0..100) of the session that is currently running.
    double activeConsistency() const;

    void prune(int maxSessions, int maxDays);

    std::string exportString() const;
    bool importString(std::string_view text, std::string* error, i64 nowMs);

private:
    ActiveSession m_active;
    Events m_ev;

    DayStats& day(i64 nowMs);
    void considerBest(int percent, i64 nowMs, bool suppressNewBestToast);
    void evaluateAchievementsInternal(i64 nowMs);
    Events finish(i64 nowMs);
};

std::string profileToString(Profile const& profile, bool pretty = true);
bool profileFromString(std::string_view text, Profile& out, std::string* error = nullptr);
json::Value profileToJson(Profile const& profile);

} // namespace rf
