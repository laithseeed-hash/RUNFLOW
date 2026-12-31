#pragma once

#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace rf {

using i64 = int64_t;

constexpr int kDeathBuckets = 20;      // 5% buckets
constexpr int kRecentAttempts = 40;    // kept per level for consistency
constexpr int kLevelHistory = 240;     // progress points kept per level
constexpr int kSessionAttempts = 250;  // attempt percents kept per session
constexpr int kMaxPbs = 400;
constexpr int kMaxMilestones = 240;
constexpr int kMaxGoals = 16;
constexpr int kMaxCheckpoints = 12;

/// Identifies and describes a level for tracking.
struct LevelInfo {
    std::string key;
    std::string name;
    std::string creator;
    int levelId = 0;
    int difficulty = 0;
    int stars = 0;
    int length = 0;
    bool platformer = false;
};

struct ProgressPoint {
    i64 timeMs = 0;
    i64 sessionId = 0;
    int percent = 0;
    bool practice = false;
};

struct LevelRecord {
    std::string key;
    std::string name;
    std::string creator;
    int levelId = 0;
    int difficulty = 0;
    int stars = 0;
    int length = 0;
    bool platformer = false;

    int attempts = 0;
    int practiceAttempts = 0;
    int bestPercent = 0;
    int practiceBest = 0;
    bool completed = false;
    i64 completedAt = 0;
    i64 firstPlayedAt = 0;
    i64 lastPlayedAt = 0;
    double playSeconds = 0.0;
    double practiceSeconds = 0.0;

    std::array<int, kDeathBuckets> deathBuckets{};
    std::array<int, kDeathBuckets> practiceDeathBuckets{};
    std::vector<int> recentAttempts;     // normal mode attempt percents
    std::vector<int> practiceCheckpoints;
    std::vector<ProgressPoint> history;  // personal best progression points
};

struct Session {
    i64 id = 0;
    std::string levelKey;
    std::string levelName;
    bool practice = false;
    i64 startedAt = 0;
    i64 endedAt = 0;
    int attempts = 0;
    int deaths = 0;
    int bestPercent = 0;
    int startBest = 0; // level best when the session started
    bool completed = false;
    bool newBest = false;
    double activeSeconds = 0.0;
    int checkpoints = 0;
    std::vector<int> attemptPercents;
};

struct PbEvent {
    i64 timeMs = 0;
    std::string levelKey;
    std::string levelName;
    int percent = 0;
    int previous = 0;
    i64 sessionId = 0;
};

struct Milestone {
    i64 timeMs = 0;
    std::string levelKey;
    std::string levelName;
    int percent = 0;
    std::string label;
};

struct DayStats {
    int attempts = 0;
    int practiceAttempts = 0;
    int completions = 0;
    int newBests = 0;
    double seconds = 0.0;
    int sessions = 0;
};

struct Goal {
    std::string id;
    std::string levelKey;
    std::string levelName;
    int targetPercent = 100;
    i64 createdAt = 0;
    i64 completedAt = 0; // 0 = active
};

struct AchievementState {
    i64 unlockedAt = 0;
    bool unlocked = false;
};

struct Counters {
    i64 totalAttempts = 0;
    i64 totalPracticeAttempts = 0;
    i64 totalDeaths = 0;
    i64 totalCompletions = 0;
    i64 totalNewBests = 0;
    i64 totalSessions = 0;
    double totalSeconds = 0.0;
    double practiceSeconds = 0.0;
};

struct DashboardLayout {
    std::vector<std::string> widgets; // ordered widget ids
    std::vector<std::string> hidden;  // disabled widget ids
};

struct Profile {
    int version = 1;
    i64 nextId = 1;
    i64 createdAt = 0;
    i64 updatedAt = 0;

    Counters counters;
    std::vector<LevelRecord> levels;
    std::vector<Session> sessions;
    std::vector<PbEvent> pbs;
    std::vector<Milestone> milestones;
    std::map<std::string, DayStats> days; // "YYYY-MM-DD" -> stats
    std::map<std::string, AchievementState> achievements;
    std::vector<Goal> goals;
    DashboardLayout layout;
};

struct ActiveSession {
    bool active = false;
    i64 id = 0;
    LevelInfo info;
    bool practice = false;
    i64 startedAt = 0;
    int attempts = 0;
    int deaths = 0;
    int checkpoints = 0;
    int bestPercent = 0;        // best percent in this session (current mode)
    int sessionBestAny = 0;     // best percent across modes
    int startBest = 0;          // level best when session began
    bool completed = false;
    bool newBest = false;
    double activeSeconds = 0.0;
    std::vector<int> attemptPercents; // finalized percents (deaths / complete)
    std::string lastSnapshot;         // unused placeholder for future use
};

} // namespace rf
