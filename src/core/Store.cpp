#include "Store.hpp"

#include "Analytics.hpp"
#include "Format.hpp"
#include "Json.hpp"
#include "Themes.hpp"

#include <algorithm>
#include <cmath>

namespace rf {

// --------------------------------------------------------------------------- serialization

namespace {

template <typename T>
T clampInt(T v, T lo, T hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

json::Value intArray(std::array<int, kDeathBuckets> const& arr) {
    json::Value out = json::Value::array();
    for (int v : arr) out.push(std::max(0, v));
    return out;
}

json::Value intVector(std::vector<int> const& vec) {
    json::Value out = json::Value::array();
    for (int v : vec) out.push(v);
    return out;
}

void readIntArray(json::Value const* v, std::array<int, kDeathBuckets>& out) {
    out.fill(0);
    if (!v || !v->isArray()) return;
    auto const& arr = v->asArray();
    for (size_t i = 0; i < arr.size() && i < out.size(); ++i) {
        out[i] = static_cast<int>(clampInt<int64_t>(arr[i].asInt(0), 0, 1000000000));
    }
}

std::vector<int> readIntVector(json::Value const* v, size_t cap, int lo, int hi) {
    std::vector<int> out;
    if (!v || !v->isArray()) return out;
    for (auto const& e : v->asArray()) {
        if (out.size() >= cap) break;
        out.push_back(static_cast<int>(clampInt<int64_t>(e.asInt(lo), lo, hi)));
    }
    return out;
}

json::Value countersToJson(Counters const& c) {
    json::Value o = json::Value::object();
    o["totalAttempts"] = c.totalAttempts;
    o["totalPracticeAttempts"] = c.totalPracticeAttempts;
    o["totalDeaths"] = c.totalDeaths;
    o["totalCompletions"] = c.totalCompletions;
    o["totalNewBests"] = c.totalNewBests;
    o["totalSessions"] = c.totalSessions;
    o["totalSeconds"] = c.totalSeconds;
    o["practiceSeconds"] = c.practiceSeconds;
    return o;
}

Counters countersFromJson(json::Value const* v) {
    Counters c;
    if (!v || !v->isObject()) return c;
    auto num = [&](char const* k) {
        auto p = v->get(k);
        return p ? std::max<int64_t>(0, p->asInt(0)) : 0;
    };
    c.totalAttempts = num("totalAttempts");
    c.totalPracticeAttempts = num("totalPracticeAttempts");
    c.totalDeaths = num("totalDeaths");
    c.totalCompletions = num("totalCompletions");
    c.totalNewBests = num("totalNewBests");
    c.totalSessions = num("totalSessions");
    c.totalSeconds = std::max(0.0, v->get("totalSeconds") ? v->get("totalSeconds")->asNumber(0.0) : 0.0);
    c.practiceSeconds = std::max(0.0, v->get("practiceSeconds") ? v->get("practiceSeconds")->asNumber(0.0) : 0.0);
    return c;
}

std::string str(json::Value const* v, char const* key, std::string def = {}) {
    if (!v) return def;
    auto p = v->get(key);
    return (p && p->isString()) ? p->asString() : def;
}

int64_t num(json::Value const* v, char const* key, int64_t def = 0) {
    if (!v) return def;
    auto p = v->get(key);
    return p ? p->asInt(def) : def;
}

double dnum(json::Value const* v, char const* key, double def = 0.0) {
    if (!v) return def;
    auto p = v->get(key);
    return p ? p->asNumber(def) : def;
}

bool boolean(json::Value const* v, char const* key, bool def = false) {
    if (!v) return def;
    auto p = v->get(key);
    return p ? p->asBool(def) : def;
}

json::Value levelToJson(LevelRecord const& l) {
    json::Value o = json::Value::object();
    o["key"] = l.key;
    o["name"] = l.name;
    o["creator"] = l.creator;
    o["levelId"] = l.levelId;
    o["difficulty"] = l.difficulty;
    o["stars"] = l.stars;
    o["length"] = l.length;
    o["platformer"] = l.platformer;
    o["attempts"] = l.attempts;
    o["practiceAttempts"] = l.practiceAttempts;
    o["bestPercent"] = l.bestPercent;
    o["practiceBest"] = l.practiceBest;
    o["completed"] = l.completed;
    o["completedAt"] = l.completedAt;
    o["firstPlayedAt"] = l.firstPlayedAt;
    o["lastPlayedAt"] = l.lastPlayedAt;
    o["playSeconds"] = l.playSeconds;
    o["practiceSeconds"] = l.practiceSeconds;
    o["deathBuckets"] = intArray(l.deathBuckets);
    o["practiceDeathBuckets"] = intArray(l.practiceDeathBuckets);
    o["recentAttempts"] = intVector(l.recentAttempts);
    o["practiceCheckpoints"] = intVector(l.practiceCheckpoints);
    json::Value hist = json::Value::array();
    for (auto const& p : l.history) {
        json::Value h = json::Value::array();
        h.push(p.timeMs);
        h.push(p.sessionId);
        h.push(p.percent);
        hist.push(std::move(h));
    }
    o["history"] = std::move(hist);
    return o;
}

LevelRecord levelFromJson(json::Value const& o) {
    LevelRecord l;
    l.key = str(&o, "key");
    l.name = str(&o, "name");
    l.creator = str(&o, "creator");
    l.levelId = static_cast<int>(clampInt<int64_t>(num(&o, "levelId"), 0, 1000000000));
    l.difficulty = static_cast<int>(clampInt<int64_t>(num(&o, "difficulty"), -1, 10));
    l.stars = static_cast<int>(clampInt<int64_t>(num(&o, "stars"), 0, 100));
    l.length = static_cast<int>(clampInt<int64_t>(num(&o, "length"), 0, 10));
    l.platformer = boolean(&o, "platformer");
    l.attempts = static_cast<int>(clampInt<int64_t>(num(&o, "attempts"), 0, 1000000000));
    l.practiceAttempts = static_cast<int>(clampInt<int64_t>(num(&o, "practiceAttempts"), 0, 1000000000));
    l.bestPercent = static_cast<int>(clampInt<int64_t>(num(&o, "bestPercent"), 0, 100));
    l.practiceBest = static_cast<int>(clampInt<int64_t>(num(&o, "practiceBest"), 0, 100));
    l.completed = boolean(&o, "completed");
    if (l.completed) l.bestPercent = 100;
    l.completedAt = num(&o, "completedAt");
    l.firstPlayedAt = num(&o, "firstPlayedAt");
    l.lastPlayedAt = num(&o, "lastPlayedAt");
    l.playSeconds = std::max(0.0, dnum(&o, "playSeconds"));
    l.practiceSeconds = std::max(0.0, dnum(&o, "practiceSeconds"));
    readIntArray(o.get("deathBuckets"), l.deathBuckets);
    readIntArray(o.get("practiceDeathBuckets"), l.practiceDeathBuckets);
    l.recentAttempts = readIntVector(o.get("recentAttempts"), kRecentAttempts, 0, 100);
    l.practiceCheckpoints = readIntVector(o.get("practiceCheckpoints"), kMaxCheckpoints, 0, 100);
    if (auto h = o.get("history"); h && h->isArray()) {
        for (auto const& e : h->asArray()) {
            if (l.history.size() >= kLevelHistory) break;
            auto const& a = e.asArray();
            if (a.size() < 3) continue;
            ProgressPoint p;
            p.timeMs = a[0].asInt(0);
            p.sessionId = a[1].asInt(0);
            p.percent = static_cast<int>(clampInt<int64_t>(a[2].asInt(0), 0, 100));
            l.history.push_back(p);
        }
    }
    return l;
}

json::Value sessionToJson(Session const& s) {
    json::Value o = json::Value::object();
    o["id"] = s.id;
    o["levelKey"] = s.levelKey;
    o["levelName"] = s.levelName;
    o["practice"] = s.practice;
    o["startedAt"] = s.startedAt;
    o["endedAt"] = s.endedAt;
    o["attempts"] = s.attempts;
    o["deaths"] = s.deaths;
    o["bestPercent"] = s.bestPercent;
    o["startBest"] = s.startBest;
    o["completed"] = s.completed;
    o["newBest"] = s.newBest;
    o["activeSeconds"] = s.activeSeconds;
    o["checkpoints"] = s.checkpoints;
    o["attemptPercents"] = intVector(s.attemptPercents);
    return o;
}

Session sessionFromJson(json::Value const& o) {
    Session s;
    s.id = num(&o, "id");
    s.levelKey = str(&o, "levelKey");
    s.levelName = str(&o, "levelName");
    s.practice = boolean(&o, "practice");
    s.startedAt = num(&o, "startedAt");
    s.endedAt = num(&o, "endedAt");
    s.attempts = static_cast<int>(clampInt<int64_t>(num(&o, "attempts"), 0, 1000000000));
    s.deaths = static_cast<int>(clampInt<int64_t>(num(&o, "deaths"), 0, 1000000000));
    s.bestPercent = static_cast<int>(clampInt<int64_t>(num(&o, "bestPercent"), 0, 100));
    s.startBest = static_cast<int>(clampInt<int64_t>(num(&o, "startBest"), 0, 100));
    s.completed = boolean(&o, "completed");
    s.newBest = boolean(&o, "newBest");
    s.activeSeconds = std::max(0.0, dnum(&o, "activeSeconds"));
    s.checkpoints = static_cast<int>(clampInt<int64_t>(num(&o, "checkpoints"), 0, 1000000));
    s.attemptPercents = readIntVector(o.get("attemptPercents"), kSessionAttempts, 0, 100);
    return s;
}

} // namespace

json::Value profileToJson(Profile const& p) {
    json::Value root = json::Value::object();
    root["app"] = "runflow";
    root["version"] = p.version;
    root["nextId"] = p.nextId;
    root["createdAt"] = p.createdAt;
    root["updatedAt"] = p.updatedAt;
    root["counters"] = countersToJson(p.counters);

    json::Value levels = json::Value::array();
    for (auto const& l : p.levels) levels.push(levelToJson(l));
    root["levels"] = std::move(levels);

    json::Value sessions = json::Value::array();
    for (auto const& s : p.sessions) sessions.push(sessionToJson(s));
    root["sessions"] = std::move(sessions);

    json::Value pbs = json::Value::array();
    for (auto const& e : p.pbs) {
        json::Value o = json::Value::object();
        o["timeMs"] = e.timeMs;
        o["levelKey"] = e.levelKey;
        o["levelName"] = e.levelName;
        o["percent"] = e.percent;
        o["previous"] = e.previous;
        o["sessionId"] = e.sessionId;
        pbs.push(std::move(o));
    }
    root["pbs"] = std::move(pbs);

    json::Value milestones = json::Value::array();
    for (auto const& m : p.milestones) {
        json::Value o = json::Value::object();
        o["timeMs"] = m.timeMs;
        o["levelKey"] = m.levelKey;
        o["levelName"] = m.levelName;
        o["percent"] = m.percent;
        o["label"] = m.label;
        milestones.push(std::move(o));
    }
    root["milestones"] = std::move(milestones);

    json::Value days = json::Value::object();
    for (auto const& [key, d] : p.days) {
        json::Value o = json::Value::object();
        o["attempts"] = d.attempts;
        o["practiceAttempts"] = d.practiceAttempts;
        o["completions"] = d.completions;
        o["newBests"] = d.newBests;
        o["seconds"] = d.seconds;
        o["sessions"] = d.sessions;
        days[key] = std::move(o);
    }
    root["days"] = std::move(days);

    json::Value ach = json::Value::object();
    for (auto const& [id, st] : p.achievements) {
        json::Value o = json::Value::object();
        o["unlocked"] = st.unlocked;
        o["unlockedAt"] = st.unlockedAt;
        ach[id] = std::move(o);
    }
    root["achievements"] = std::move(ach);

    json::Value goals = json::Value::array();
    for (auto const& g : p.goals) {
        json::Value o = json::Value::object();
        o["id"] = g.id;
        o["levelKey"] = g.levelKey;
        o["levelName"] = g.levelName;
        o["targetPercent"] = g.targetPercent;
        o["createdAt"] = g.createdAt;
        o["completedAt"] = g.completedAt;
        goals.push(std::move(o));
    }
    root["goals"] = std::move(goals);

    json::Value layout = json::Value::object();
    json::Value widgets = json::Value::array();
    for (auto const& w : p.layout.widgets) widgets.push(w);
    json::Value hidden = json::Value::array();
    for (auto const& w : p.layout.hidden) hidden.push(w);
    layout["widgets"] = std::move(widgets);
    layout["hidden"] = std::move(hidden);
    root["layout"] = std::move(layout);
    return root;
}

bool profileFromString(std::string_view text, Profile& out, std::string* error) {
    json::Value root;
    if (!json::parse(text, root, error)) return false;
    if (!root.isObject()) {
        if (error) *error = "profile root is not an object";
        return false;
    }
    Profile p;
    p.version = 1;
    p.nextId = std::max<int64_t>(1, num(&root, "nextId", 1));
    p.createdAt = num(&root, "createdAt");
    p.updatedAt = num(&root, "updatedAt");
    p.counters = countersFromJson(root.get("counters"));

    if (auto levels = root.get("levels"); levels && levels->isArray()) {
        for (auto const& e : levels->asArray()) {
            if (!e.isObject()) continue;
            auto l = levelFromJson(e);
            if (l.key.empty()) continue;
            p.levels.push_back(std::move(l));
        }
    }
    if (auto sessions = root.get("sessions"); sessions && sessions->isArray()) {
        for (auto const& e : sessions->asArray()) {
            if (!e.isObject()) continue;
            p.sessions.push_back(sessionFromJson(e));
        }
    }
    if (auto pbs = root.get("pbs"); pbs && pbs->isArray()) {
        for (auto const& e : pbs->asArray()) {
            if (!e.isObject()) continue;
            PbEvent ev;
            ev.timeMs = num(&e, "timeMs");
            ev.levelKey = str(&e, "levelKey");
            ev.levelName = str(&e, "levelName");
            ev.percent = static_cast<int>(clampInt<int64_t>(num(&e, "percent"), 0, 100));
            ev.previous = static_cast<int>(clampInt<int64_t>(num(&e, "previous"), 0, 100));
            ev.sessionId = num(&e, "sessionId");
            p.pbs.push_back(std::move(ev));
        }
    }
    if (auto ms = root.get("milestones"); ms && ms->isArray()) {
        for (auto const& e : ms->asArray()) {
            if (!e.isObject()) continue;
            Milestone m;
            m.timeMs = num(&e, "timeMs");
            m.levelKey = str(&e, "levelKey");
            m.levelName = str(&e, "levelName");
            m.percent = static_cast<int>(clampInt<int64_t>(num(&e, "percent"), 0, 100));
            m.label = str(&e, "label");
            p.milestones.push_back(std::move(m));
        }
    }
    if (auto days = root.get("days"); days && days->isObject()) {
        for (auto const& [key, v] : days->asObject()) {
            if (!v.isObject() || key.size() < 8) continue;
            DayStats d;
            d.attempts = static_cast<int>(clampInt<int64_t>(num(&v, "attempts"), 0, 1000000000));
            d.practiceAttempts = static_cast<int>(clampInt<int64_t>(num(&v, "practiceAttempts"), 0, 1000000000));
            d.completions = static_cast<int>(clampInt<int64_t>(num(&v, "completions"), 0, 100000000));
            d.newBests = static_cast<int>(clampInt<int64_t>(num(&v, "newBests"), 0, 100000000));
            d.seconds = std::max(0.0, dnum(&v, "seconds"));
            d.sessions = static_cast<int>(clampInt<int64_t>(num(&v, "sessions"), 0, 100000000));
            p.days[key] = d;
        }
    }
    if (auto ach = root.get("achievements"); ach && ach->isObject()) {
        for (auto const& [id, v] : ach->asObject()) {
            if (!v.isObject()) continue;
            AchievementState st;
            st.unlocked = boolean(&v, "unlocked");
            st.unlockedAt = num(&v, "unlockedAt");
            p.achievements[id] = st;
        }
    }
    if (auto goals = root.get("goals"); goals && goals->isArray()) {
        for (auto const& e : goals->asArray()) {
            if (!e.isObject()) continue;
            Goal g;
            g.id = str(&e, "id");
            g.levelKey = str(&e, "levelKey");
            g.levelName = str(&e, "levelName");
            g.targetPercent = static_cast<int>(clampInt<int64_t>(num(&e, "targetPercent"), 1, 100));
            g.createdAt = num(&e, "createdAt");
            g.completedAt = num(&e, "completedAt");
            if (!g.id.empty() && !g.levelKey.empty()) p.goals.push_back(std::move(g));
            if (p.goals.size() >= kMaxGoals) break;
        }
    }
    if (auto layout = root.get("layout"); layout && layout->isObject()) {
        auto readList = [&](char const* k, std::vector<std::string>& dst) {
            if (auto arr = layout->get(k); arr && arr->isArray()) {
                for (auto const& w : arr->asArray()) {
                    if (w.isString() && !w.asString().empty()) dst.push_back(w.asString());
                }
            }
        };
        readList("widgets", p.layout.widgets);
        readList("hidden", p.layout.hidden);
    }
    out = std::move(p);
    return true;
}

std::string profileToString(Profile const& profile, bool pretty) {
    return json::dump(profileToJson(profile), pretty);
}

// --------------------------------------------------------------------------- store

void Store::reset(i64 nowMs) {
    profile = Profile{};
    profile.createdAt = nowMs;
    profile.updatedAt = nowMs;
    m_active = {};
    m_ev.clear();
}

LevelRecord* Store::findLevel(std::string const& key) {
    for (auto& l : profile.levels) {
        if (l.key == key) return &l;
    }
    return nullptr;
}

LevelRecord const* Store::findLevel(std::string const& key) const {
    for (auto const& l : profile.levels) {
        if (l.key == key) return &l;
    }
    return nullptr;
}

LevelRecord& Store::ensureLevel(LevelInfo const& info) {
    if (auto* existing = findLevel(info.key)) {
        if (!info.name.empty()) existing->name = info.name;
        if (!info.creator.empty()) existing->creator = info.creator;
        existing->levelId = info.levelId;
        existing->difficulty = info.difficulty;
        existing->stars = info.stars;
        existing->length = info.length;
        existing->platformer = info.platformer;
        return *existing;
    }
    LevelRecord rec;
    rec.key = info.key;
    rec.name = info.name.empty() ? "Unnamed level" : info.name;
    rec.creator = info.creator;
    rec.levelId = info.levelId;
    rec.difficulty = info.difficulty;
    rec.stars = info.stars;
    rec.length = info.length;
    rec.platformer = info.platformer;
    profile.levels.push_back(rec);
    return profile.levels.back();
}

DayStats& Store::day(i64 nowMs) {
    return profile.days[fmt::dayKey(nowMs)];
}

double Store::activeConsistency() const {
    if (!m_active.active) return 0.0;
    return consistency(m_active.attemptPercents);
}

void Store::beginLevel(LevelInfo const& info, bool practice, i64 nowMs) {
    if (m_active.active) {
        (void)endLevel(nowMs);
    }
    auto& rec = ensureLevel(info);
    rec.lastPlayedAt = nowMs;
    if (rec.firstPlayedAt == 0) rec.firstPlayedAt = nowMs;

    ActiveSession a;
    a.active = true;
    a.id = profile.nextId++;
    a.info = info;
    if (a.info.name.empty()) a.info.name = rec.name;
    a.practice = practice;
    a.startedAt = nowMs;
    a.startBest = rec.bestPercent;
    a.bestPercent = 0;
    a.sessionBestAny = 0;
    m_active = std::move(a);
    if (profile.createdAt == 0) profile.createdAt = nowMs;
}

void Store::beginAttempt(i64 nowMs) {
    if (!m_active.active) return;
    auto& a = m_active;
    if (options.trackAttempts) {
        a.attempts++;
    }
    if (!options.collectStats) return;
    auto& d = day(nowMs);
    auto* rec = findLevel(a.info.key);
    if (options.trackAttempts) {
        d.attempts++;
        profile.counters.totalAttempts++;
        if (a.practice) {
            profile.counters.totalPracticeAttempts++;
            d.practiceAttempts++;
            if (rec && options.trackPractice) rec->practiceAttempts++;
        } else if (rec) {
            rec->attempts++;
        }
    }
    // no extra events on attempt start
}

void Store::considerBest(int percent, i64 nowMs, bool suppressNewBestToast) {
    if (!m_active.active) return;
    auto& a = m_active;
    if (percent > a.bestPercent) a.bestPercent = percent;
    if (percent > a.sessionBestAny) a.sessionBestAny = percent;

    auto* rec = findLevel(a.info.key);
    if (!rec) return;

    if (a.practice) {
        if (options.trackPractice && options.collectStats && options.trackProgress && percent > rec->practiceBest) {
            rec->practiceBest = percent;
        }
        return;
    }
    if (!options.trackProgress || !options.collectStats) return;
    if (percent <= rec->bestPercent) return;

    int prev = rec->bestPercent;
    rec->bestPercent = percent;
    a.newBest = true;
    profile.counters.totalNewBests++;
    day(nowMs).newBests++;

    profile.pbs.push_back({nowMs, rec->key, rec->name, percent, prev, a.id});
    if (profile.pbs.size() > static_cast<size_t>(kMaxPbs)) {
        profile.pbs.erase(profile.pbs.begin(), profile.pbs.begin() + static_cast<long>(profile.pbs.size() - kMaxPbs));
    }
    rec->history.push_back({nowMs, a.id, percent, false});
    if (rec->history.size() > static_cast<size_t>(kLevelHistory)) {
        rec->history.erase(rec->history.begin(), rec->history.begin() + static_cast<long>(rec->history.size() - kLevelHistory));
    }

    if (!suppressNewBestToast) {
        std::string msg = rec->name + " - " + std::to_string(percent) + "%";
        if (prev > 0) {
            msg += " (+" + std::to_string(percent - prev) + "%)";
        } else {
            msg += " (first best)";
        }
        m_ev.push_back({EventKind::NewBest, "New personal best", msg, "trophy"});
    }

    int highestMilestone = 0;
    for (int t = 10; t <= 90; t += 10) {
        if (percent >= t && prev < t) {
            profile.milestones.push_back({nowMs, rec->key, rec->name, t, std::to_string(t) + "%"});
            highestMilestone = t;
        }
    }
    while (profile.milestones.size() > static_cast<size_t>(kMaxMilestones)) {
        profile.milestones.erase(profile.milestones.begin());
    }
    if (highestMilestone > 0) {
        m_ev.push_back({EventKind::Milestone, "Milestone reached",
                        rec->name + " - " + std::to_string(highestMilestone) + "%", "star"});
    }

    for (auto& g : profile.goals) {
        if (g.completedAt == 0 && g.levelKey == rec->key && percent >= g.targetPercent) {
            g.completedAt = nowMs;
            m_ev.push_back({EventKind::GoalComplete, "Goal complete",
                            rec->name + " - reached " + std::to_string(g.targetPercent) + "%", "target"});
        }
    }
}

Events Store::tick(int percent, double dtSeconds, i64 nowMs) {
    m_ev.clear();
    if (!m_active.active) return {};
    if (dtSeconds > 0.0 && dtSeconds < 2.0) m_active.activeSeconds += dtSeconds;
    if (options.trackProgress) {
        int cap = m_active.practice ? 100 : 99;
        int p = std::min(cap, std::max(0, percent));
        considerBest(p, nowMs, false);
        if (!m_ev.empty()) {
            if (options.collectStats) evaluateAchievementsInternal(nowMs);
            return std::move(m_ev);
        }
    }
    return {};
}

Events Store::onDeath(int percent, i64 nowMs) {
    m_ev.clear();
    if (!m_active.active) return {};
    auto& a = m_active;
    percent = std::min(100, std::max(0, percent));
    a.deaths++;
    if (a.attemptPercents.size() < static_cast<size_t>(kSessionAttempts)) a.attemptPercents.push_back(percent);

    auto* rec = findLevel(a.info.key);
    if (options.collectStats) {
        profile.counters.totalDeaths++;
        if (rec) {
            int bucket = std::min(kDeathBuckets - 1, std::max(0, percent / 5));
            if (a.practice) {
                if (options.trackPractice) rec->practiceDeathBuckets[static_cast<size_t>(bucket)]++;
            } else {
                rec->deathBuckets[static_cast<size_t>(bucket)]++;
                if (rec->recentAttempts.size() >= static_cast<size_t>(kRecentAttempts)) {
                    rec->recentAttempts.erase(rec->recentAttempts.begin());
                }
                rec->recentAttempts.push_back(percent);
            }
        }
    }
    if (options.trackProgress) {
        if (a.practice) {
            considerBest(percent, nowMs, true);
        } else {
            considerBest(std::min(percent, 99), nowMs, false);
        }
    }
    if (options.collectStats) evaluateAchievementsInternal(nowMs);
    return std::move(m_ev);
}

Events Store::finish(i64 nowMs) {
    if (options.collectStats) evaluateAchievementsInternal(nowMs);
    return std::move(m_ev);
}

Events Store::onComplete(i64 nowMs) {
    m_ev.clear();
    if (!m_active.active) return {};
    auto& a = m_active;
    auto* rec = findLevel(a.info.key);

    if (a.practice) {
        considerBest(100, nowMs, true);
        m_active.sessionBestAny = 100;
        return finish(nowMs);
    }

    bool first = rec ? !rec->completed : false;
    if (rec && options.trackProgress && options.collectStats) {
        rec->completed = true;
        if (first) rec->completedAt = nowMs;
    }
    if (first && options.collectStats) {
        profile.counters.totalCompletions++;
        day(nowMs).completions++;
    }
    a.completed = true;
    if (options.trackProgress) {
        considerBest(100, nowMs, first); // a first completion shows the completion toast instead of a PB toast
    } else {
        a.bestPercent = 100;
        a.sessionBestAny = 100;
    }
    if (first && rec) {
        std::string msg = rec->name + " - 100% | " + fmt::number(a.attempts) + " attempts this session";
        m_ev.push_back({EventKind::Completed, "Level complete", msg, "flag"});
    }
    return finish(nowMs);
}

Events Store::onCheckpointAdded(int percent) {
    (void)percent;
    m_ev.clear();
    if (!m_active.active || !m_active.practice) return {};
    m_active.checkpoints++;
    if (auto* rec = findLevel(m_active.info.key)) {
        rec->practiceCheckpoints.push_back(std::min(100, std::max(0, percent)));
        if (rec->practiceCheckpoints.size() > static_cast<size_t>(kMaxCheckpoints)) {
            rec->practiceCheckpoints.erase(rec->practiceCheckpoints.begin());
        }
    }
    return {};
}

Events Store::onCheckpointRemoved() {
    m_ev.clear();
    if (!m_active.active) return {};
    if (m_active.checkpoints > 0) m_active.checkpoints--;
    if (auto* rec = findLevel(m_active.info.key)) {
        if (!rec->practiceCheckpoints.empty()) rec->practiceCheckpoints.pop_back();
    }
    return {};
}

void Store::setPractice(bool practice) {
    if (!m_active.active) return;
    if (m_active.practice == practice) return;
    m_active.practice = practice;
    m_active.bestPercent = 0;
}

Events Store::endLevel(i64 nowMs) {
    m_ev.clear();
    if (!m_active.active) return {};
    auto& a = m_active;
    auto* rec = findLevel(a.info.key);
    bool keep = options.collectStats;

    if (keep && rec) {
        if (a.practice) rec->practiceSeconds += a.activeSeconds;
        else rec->playSeconds += a.activeSeconds;
    }
    if (keep) day(nowMs).seconds += a.activeSeconds;

    bool trackThis = !a.practice || options.trackPractice;
    bool makeSession = (a.attempts > 0 || a.activeSeconds >= 1.0 || a.deaths > 0) && trackThis;
    bool pushed = false;
    if (makeSession && keep && options.trackSessions) {
        Session s;
        s.id = a.id;
        s.levelKey = a.info.key;
        s.levelName = a.info.name;
        s.practice = a.practice;
        s.startedAt = a.startedAt;
        s.endedAt = nowMs;
        s.attempts = a.attempts;
        s.deaths = a.deaths;
        s.bestPercent = a.sessionBestAny;
        s.startBest = a.startBest;
        s.completed = a.completed;
        s.newBest = a.newBest;
        s.activeSeconds = a.activeSeconds;
        s.checkpoints = a.checkpoints;
        s.attemptPercents = a.attemptPercents;
        profile.sessions.push_back(std::move(s));
        profile.counters.totalSessions++;
        profile.counters.totalSeconds += a.activeSeconds;
        if (a.practice) profile.counters.practiceSeconds += a.activeSeconds;
        day(nowMs).sessions++;
        pushed = true;
    }

    int attempts = a.attempts;
    int best = a.sessionBestAny;
    bool sessionNewBest = a.newBest;
    std::string name = a.info.name;
    m_active = {};

    if (keep) {
        if (pushed && attempts >= 5) {
            std::string msg = name + " - " + fmt::number(attempts) + " attempts | best " + std::to_string(best) + "%";
            if (sessionNewBest) msg += " | new best";
            m_ev.push_back({EventKind::SessionSummary, "Session complete", msg, "clock"});
        }
        evaluateAchievementsInternal(nowMs);
    }
    return std::move(m_ev);
}

Events Store::addGoal(std::string const& levelKey, int targetPercent, i64 nowMs) {
    m_ev.clear();
    auto* rec = findLevel(levelKey);
    if (!rec) return {};
    targetPercent = std::min(100, std::max(5, targetPercent));
    for (auto const& g : profile.goals) {
        if (g.completedAt == 0 && g.levelKey == levelKey && g.targetPercent == targetPercent) return {};
    }
    // drop the oldest completed goal when full
    while (profile.goals.size() >= static_cast<size_t>(kMaxGoals)) {
        auto it = std::find_if(profile.goals.begin(), profile.goals.end(),
                               [](Goal const& g) { return g.completedAt != 0; });
        if (it == profile.goals.end()) break;
        profile.goals.erase(it);
    }
    Goal g;
    g.id = "g" + std::to_string(profile.nextId++);
    g.levelKey = levelKey;
    g.levelName = rec->name;
    g.targetPercent = targetPercent;
    g.createdAt = nowMs;
    if (rec->completed || rec->bestPercent >= targetPercent) {
        g.completedAt = nowMs;
    }
    profile.goals.push_back(std::move(g));
    return std::move(m_ev);
}

Events Store::removeGoal(std::string const& goalId) {
    m_ev.clear();
    profile.goals.erase(std::remove_if(profile.goals.begin(), profile.goals.end(),
                                       [&](Goal const& g) { return g.id == goalId; }),
                        profile.goals.end());
    return {};
}

void Store::evaluateAchievementsInternal(i64 nowMs) {
    for (auto const& def : achievements()) {
        auto& st = profile.achievements[def.id];
        if (st.unlocked) continue;
        if (!def.check(profile)) continue;
        st.unlocked = true;
        st.unlockedAt = nowMs;
        std::string msg = def.name + " - " + def.description;
        if (!def.rewardAccent.empty()) {
            if (auto* acc = findAccent(def.rewardAccent)) {
                msg += " | New accent: " + acc->name;
            }
        }
        m_ev.push_back({EventKind::Achievement, "Achievement unlocked", msg, "star"});
    }
}

Events Store::evaluateAchievements(i64 nowMs) {
    m_ev.clear();
    if (options.collectStats) evaluateAchievementsInternal(nowMs);
    return std::move(m_ev);
}

void Store::prune(int maxSessions, int maxDays) {
    if (maxSessions > 0 && profile.sessions.size() > static_cast<size_t>(maxSessions)) {
        profile.sessions.erase(profile.sessions.begin(),
                               profile.sessions.begin() + static_cast<long>(profile.sessions.size() - static_cast<size_t>(maxSessions)));
    }
    if (profile.pbs.size() > static_cast<size_t>(kMaxPbs)) {
        profile.pbs.erase(profile.pbs.begin(), profile.pbs.begin() + static_cast<long>(profile.pbs.size() - kMaxPbs));
    }
    if (profile.milestones.size() > static_cast<size_t>(kMaxMilestones)) {
        profile.milestones.erase(profile.milestones.begin(),
                                 profile.milestones.begin() + static_cast<long>(profile.milestones.size() - kMaxMilestones));
    }
    for (auto& l : profile.levels) {
        if (l.history.size() > static_cast<size_t>(kLevelHistory)) {
            l.history.erase(l.history.begin(), l.history.begin() + static_cast<long>(l.history.size() - kLevelHistory));
        }
        if (l.recentAttempts.size() > static_cast<size_t>(kRecentAttempts)) {
            l.recentAttempts.erase(l.recentAttempts.begin(),
                                   l.recentAttempts.begin() + static_cast<long>(l.recentAttempts.size() - kRecentAttempts));
        }
        if (l.practiceCheckpoints.size() > static_cast<size_t>(kMaxCheckpoints)) {
            l.practiceCheckpoints.erase(l.practiceCheckpoints.begin(),
                                        l.practiceCheckpoints.begin() + static_cast<long>(l.practiceCheckpoints.size() - kMaxCheckpoints));
        }
    }
    if (maxDays > 0) {
        while (profile.days.size() > static_cast<size_t>(maxDays)) {
            profile.days.erase(profile.days.begin());
        }
    }
}

std::string Store::exportString() const {
    Profile copy = profile;
    copy.updatedAt = profile.updatedAt;
    return profileToString(copy, true);
}

bool Store::importString(std::string_view text, std::string* error, i64 nowMs) {
    Profile loaded;
    if (!profileFromString(text, loaded, error)) return false;
    profile = std::move(loaded);
    profile.updatedAt = nowMs;
    m_active = {};
    return true;
}

} // namespace rf
