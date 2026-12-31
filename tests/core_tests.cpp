// Host unit tests for the platform independent RUNFLOW core.
// Build & run: see tests/run_tests.sh (uses g++ or clang++).

#include "../src/core/Analytics.hpp"
#include "../src/core/Format.hpp"
#include "../src/core/Json.hpp"
#include "../src/core/Store.hpp"
#include "../src/core/Themes.hpp"

#include <cmath>
#include <iostream>
#include <string>

using namespace rf;

namespace {

int g_checks = 0;
int g_failures = 0;

#define CHECK(expr)                                                                      \
    do {                                                                                 \
        ++g_checks;                                                                      \
        if (!(expr)) {                                                                   \
            ++g_failures;                                                                \
            std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << "  " << #expr << "\n"; \
        }                                                                                \
    } while (0)

#define CHECK_EQ(a, b)                                                                              \
    do {                                                                                            \
        ++g_checks;                                                                                 \
        auto va = (a);                                                                              \
        auto vb = (b);                                                                              \
        if (!(va == vb)) {                                                                          \
            ++g_failures;                                                                           \
            std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << "  " << #a << " == " << #b       \
                      << "  (" << va << " vs " << vb << ")\n";                                      \
        }                                                                                           \
    } while (0)

LevelInfo info(std::string key = "id:1", std::string name = "Dash") {
    LevelInfo i;
    i.key = key;
    i.name = name;
    i.creator = "RobTop";
    i.levelId = 1;
    i.difficulty = 2;
    i.stars = 3;
    i.length = 1;
    return i;
}

bool hasKind(Events const& ev, EventKind kind) {
    for (auto const& e : ev) {
        if (e.kind == kind) return true;
    }
    return false;
}

// --------------------------------------------------------------------------- tests

void testJson() {
    json::Value v;
    std::string err;
    CHECK(json::parse(R"({"a": 1, "b": [true, false, null, "x\ny"], "c": {"d": -2.5, "e": 1e3}})", v, &err));
    CHECK(v.isObject());
    CHECK_EQ(v.get("a")->asInt(), 1);
    CHECK(v.get("b")->isArray());
    CHECK_EQ(v.get("b")->asArray().size(), size_t(4));
    CHECK(v.get("b")->asArray()[0].asBool());
    CHECK(!v.get("b")->asArray()[1].asBool());
    CHECK(v.get("b")->asArray()[2].isNull());
    CHECK_EQ(v.get("b")->asArray()[3].asString(), std::string("x\ny"));
    CHECK(std::fabs(v.get("c")->get("d")->asNumber() + 2.5) < 1e-9);
    CHECK(std::fabs(v.get("c")->get("e")->asNumber() - 1000.0) < 1e-9);

    // unicode escape and round trip
    CHECK(json::parse(R"("caf\u00e9 \ud83d\ude00")", v, &err));
    std::string cafe = "\x63\x61\x66\xc3\xa9 \xf0\x9f\x98\x80";
    CHECK_EQ(v.asString(), cafe);
    json::Value out = json::Value::object();
    out["text"] = cafe;
    out["n"] = int64_t{42};
    out["quote"] = "a \"b\" \\ c";
    out["arr"] = json::Value::array();
    out["arr"].push(1);
    out["arr"].push("two");
    std::string dumped = json::dump(out, true);
    json::Value back;
    CHECK(json::parse(dumped, back, &err));
    CHECK_EQ(back.get("text")->asString(), cafe);
    CHECK_EQ(back.get("n")->asInt(), int64_t{42});
    CHECK_EQ(back.get("quote")->asString(), std::string("a \"b\" \\ c"));
    CHECK_EQ(back.get("arr")->asArray().size(), size_t(2));

    // malformed inputs
    CHECK(!json::parse("", v, &err));
    CHECK(!json::parse("{", v, &err));
    CHECK(!json::parse("[1,2", v, &err));
    CHECK(!json::parse("{\"a\":}", v, &err));
    CHECK(!json::parse("{\"a\":1} trailing", v, &err));
    CHECK(!json::parse("tru", v, &err));
    CHECK(err.empty() == false);
}

void testFormat() {
    CHECK_EQ(fmt::number(0), std::string("0"));
    CHECK_EQ(fmt::number(999), std::string("999"));
    CHECK_EQ(fmt::number(1000), std::string("1,000"));
    CHECK_EQ(fmt::number(12480), std::string("12,480"));
    CHECK_EQ(fmt::number(-1500), std::string("-1,500"));
    CHECK_EQ(fmt::percent(87), std::string("87%"));
    CHECK_EQ(fmt::duration(38), std::string("38s"));
    CHECK_EQ(fmt::duration(252), std::string("4m 12s"));
    CHECK_EQ(fmt::duration(3600 + 24 * 60), std::string("1h 24m"));
    CHECK_EQ(fmt::clock(151), std::string("02:31"));
    CHECK_EQ(fmt::clock(0), std::string("00:00"));
    CHECK(fmt::dayKey(1767225600000LL).size() == 10);
    CHECK_EQ(fmt::dayLabel(1000000, 1000000), std::string("Today"));
    CHECK_EQ(fmt::difficultyName(5), std::string("Demon"));
}

void testBasicFlow() {
    Store store;
    i64 t = 1000000;
    store.reset(t);
    store.beginLevel(info(), false, t);
    store.beginAttempt(t);
    store.beginAttempt(t + 1000);

    // petal: reach 30 then die at 42
    Events ev = store.tick(30, 0.5, t + 1200);
    CHECK(ev.empty() || ev[0].kind == EventKind::NewBest);
    ev = store.onDeath(42, t + 2000);
    CHECK(hasKind(ev, EventKind::NewBest));
    LevelRecord const* rec = store.findLevel("id:1");
    CHECK(rec != nullptr);
    CHECK_EQ(rec->bestPercent, 42);
    CHECK_EQ(rec->attempts, 2);
    CHECK_EQ(rec->deathBuckets[8], 1); // 42 -> bucket 8 (40-45)
    CHECK_EQ(rec->recentAttempts.size(), size_t(1));
    CHECK_EQ(store.profile.counters.totalAttempts, int64_t{2});
    CHECK_EQ(store.profile.counters.totalDeaths, int64_t{1});
    CHECK_EQ(store.profile.counters.totalNewBests, int64_t{2}); // 30% from live progress, then 42%

    // no new best on a worse death
    store.beginAttempt(t + 3000);
    ev = store.onDeath(20, t + 3500);
    CHECK(!hasKind(ev, EventKind::NewBest));
    CHECK_EQ(rec->bestPercent, 42);

    // quit: session closes with 3 attempts, best 42
    ev = store.endLevel(t + 4000);
    CHECK_EQ(store.profile.sessions.size(), size_t(1));
    CHECK_EQ(store.profile.sessions[0].attempts, 3);
    CHECK_EQ(store.profile.sessions[0].bestPercent, 42);
    CHECK(ev.empty()); // fewer than 5 attempts -> no summary toast
    CHECK(store.active() == nullptr);
    CHECK_EQ(store.profile.counters.totalSessions, int64_t{1});
    CHECK(store.profile.counters.totalSeconds > 0.0);

    // second visit, set 60 then complete
    store.beginLevel(info(), false, t + 10000);
    store.beginAttempt(t + 10100);
    ev = store.onComplete(t + 15000);
    CHECK(hasKind(ev, EventKind::Completed));
    rec = store.findLevel("id:1");
    CHECK(rec->completed);
    CHECK_EQ(rec->bestPercent, 100);
    CHECK_EQ(rec->completedAt, t + 15000);
    CHECK_EQ(store.profile.counters.totalCompletions, int64_t{1});
    // milestones 10..90 recorded for the first time
    int milestoneCount = 0;
    for (auto const& m : store.profile.milestones) { (void)m; milestoneCount++; }
    CHECK(milestoneCount == 9);
    CHECK_EQ(store.profile.pbs.size(), size_t(3)); // 30, 42, 100

    // replay: no second completion event, still tracked
    store.beginLevel(info(), false, t + 20000);
    store.beginAttempt(t + 20100);
    ev = store.onComplete(t + 21000);
    CHECK(!hasKind(ev, EventKind::Completed));
    CHECK_EQ(store.profile.counters.totalCompletions, int64_t{1});
    store.endLevel(t + 22000);

    // achievements unlocked
    auto const* firstSteps = findAchievement("first-steps");
    CHECK(firstSteps != nullptr);
    CHECK(store.profile.achievements["first-steps"].unlocked);
    CHECK(store.profile.achievements["first-pb"].unlocked);
    CHECK(store.profile.achievements["quarter"].unlocked);
    CHECK(store.profile.achievements["halfway"].unlocked);
    CHECK(store.profile.achievements["ninety"].unlocked);
    CHECK(store.profile.achievements["finisher"].unlocked);
    CHECK(!store.profile.achievements["dedicated"].unlocked);
    CHECK(!store.profile.achievements["explorer"].unlocked);

    // finisher unlocks the gold accent
    AccentDef const* gold = findAccent("gold");
    CHECK(gold != nullptr);
    CHECK(isAccentUnlocked(store.profile, *gold));
    CHECK(!isAccentUnlocked(store.profile, *findAccent("platinum")));
}

void testPractice() {
    Store store;
    i64 t = 5000000;
    store.reset(t);
    store.beginLevel(info("id:2", "Stereo Madness"), true, t);
    store.beginAttempt(t);
    store.onCheckpointAdded(25);
    store.onCheckpointAdded(40);
    store.onDeath(55, t + 1000);
    LevelRecord const* rec = store.findLevel("id:2");
    CHECK(rec != nullptr);
    CHECK_EQ(rec->practiceBest, 55);
    CHECK_EQ(rec->bestPercent, 0);
    CHECK_EQ(rec->practiceAttempts, 1);
    CHECK_EQ(rec->practiceDeathBuckets[11], 1); // 55 -> bucket 11
    CHECK_EQ(rec->practiceCheckpoints.size(), size_t(2));
    CHECK_EQ(rec->practiceCheckpoints[1], 40);
    CHECK_EQ(rec->deathBuckets[11], 0);
    store.onCheckpointRemoved();
    CHECK_EQ(rec->practiceCheckpoints.size(), size_t(1));
    CHECK_EQ(rec->practiceCheckpoints[0], 25);
    Events ev = store.endLevel(t + 5000);
    CHECK_EQ(store.profile.sessions.size(), size_t(1));
    CHECK(store.profile.sessions[0].practice);
    CHECK_EQ(store.profile.sessions[0].checkpoints, 1);
    CHECK_EQ(store.profile.counters.totalPracticeAttempts, int64_t{1});
    (void)ev;

    // practice disabled: nothing tracked for practice
    Store s2;
    s2.reset(t);
    s2.options.trackPractice = false;
    s2.beginLevel(info("id:3"), true, t);
    s2.beginAttempt(t);
    s2.onDeath(30, t + 100);
    auto* r2 = s2.findLevel("id:3");
    CHECK_EQ(r2->practiceAttempts, 0);
    CHECK_EQ(r2->practiceBest, 0);
    auto ev2 = s2.endLevel(t + 400);
    CHECK_EQ(s2.profile.sessions.size(), size_t(0));
    CHECK(ev2.empty());
}

void testGoals() {
    Store store;
    i64 t = 9000000;
    store.reset(t);
    store.beginLevel(info("id:7", "Polargeist"), false, t);
    store.beginAttempt(t);
    store.addGoal("id:7", 50, t + 10);
    store.addGoal("id:7", 50, t + 20); // duplicate ignored
    store.addGoal("id:missing", 10, t + 30);
    CHECK_EQ(store.profile.goals.size(), size_t(1));
    CHECK_EQ(store.profile.goals[0].completedAt, int64_t{0});

    store.tick(30, 0.2, t + 500);
    store.onDeath(49, t + 600);
    CHECK_EQ(store.profile.goals[0].completedAt, int64_t{0});
    store.beginAttempt(t + 1000);
    Events ev = store.onDeath(51, t + 1500);
    CHECK(hasKind(ev, EventKind::GoalComplete));
    CHECK(store.profile.goals[0].completedAt != 0);
    CHECK(hasKind(ev, EventKind::Milestone)); // 51% crosses 50%
    store.endLevel(t + 2000);

    // add a goal already reached -> instantly completed
    store.beginLevel(info("id:7", "Polargeist"), false, t + 3000);
    store.addGoal("id:7", 25, t + 3010);
    CHECK_EQ(store.profile.goals.size(), size_t(2));
    CHECK(store.profile.goals[1].completedAt != 0);
    std::string id = store.profile.goals[0].id;
    store.removeGoal(id);
    CHECK_EQ(store.profile.goals.size(), size_t(1));
    store.endLevel(t + 4000);
}

void testOptions() {
    // collectStats = false -> nothing is persisted
    Store store;
    i64 t = 7000000;
    store.reset(t);
    store.options.collectStats = false;
    store.beginLevel(info("id:9", "Dry Out"), false, t);
    store.beginAttempt(t);
    store.tick(40, 0.3, t + 100);
    store.onDeath(60, t + 200);
    auto const* rec = store.findLevel("id:9");
    CHECK(rec != nullptr);
    CHECK_EQ(rec->bestPercent, 0);
    CHECK_EQ(rec->attempts, 0);
    CHECK_EQ(store.profile.counters.totalAttempts, int64_t{0});
    store.endLevel(t + 500);
    CHECK(store.profile.sessions.empty());
    CHECK(store.profile.days.empty());
    CHECK(store.active() != nullptr ? false : true);

    // trackAttempts = false but progress still tracked
    Store s2;
    s2.reset(t);
    s2.options.trackAttempts = false;
    s2.beginLevel(info("id:10", "Back On Track"), false, t);
    s2.beginAttempt(t);
    s2.tick(35, 0.2, t + 100);
    s2.onDeath(70, t + 200);
    auto const* r2 = s2.findLevel("id:10");
    CHECK_EQ(r2->attempts, 0);
    CHECK_EQ(r2->bestPercent, 70);
    s2.endLevel(t + 900);
    CHECK_EQ(s2.profile.sessions.size(), size_t(1)); // activeSeconds >= 1 -> kept
    CHECK_EQ(s2.profile.sessions[0].attempts, 0);

    // trackProgress = false -> not even the session start
    Store s3;
    s3.reset(t);
    s3.options.trackProgress = false;
    s3.beginLevel(info("id:11"), false, t);
    s3.beginAttempt(t);
    s3.tick(80, 0.2, t + 100);
    s3.onDeath(95, t + 200);
    CHECK_EQ(s3.findLevel("id:11")->bestPercent, 0);
    CHECK(s3.active() != nullptr);
    CHECK(hasKind(s3.tick(50, 0.1, t + 300), EventKind::NewBest) == false);
    s3.endLevel(t + 500);
    // the attempt itself is still counted
    CHECK_EQ(s3.profile.counters.totalAttempts, int64_t{1});
}

void testPersistence() {
    Store store;
    i64 t = 10000000;
    store.reset(t);
    store.beginLevel(info("id:1", "Dash \"quoted\""), false, t);
    store.beginAttempt(t);
    store.tick(10, 0.1, t + 100);
    store.onDeath(33, t + 200);
    store.beginAttempt(t + 300);
    store.onComplete(t + 500);
    store.endLevel(t + 600);
    store.addGoal("id:1", 100, t + 700);
    store.profile.layout.widgets = {"stats", "bests"};
    store.profile.layout.hidden = {"goals"};
    store.profile.updatedAt = t + 800;

    std::string text = store.exportString();
    Profile loaded;
    std::string err;
    CHECK(profileFromString(text, loaded, &err));
    CHECK(err.empty());
    CHECK_EQ(loaded.levels.size(), size_t(1));
    CHECK_EQ(loaded.levels[0].name, std::string("Dash \"quoted\""));
    CHECK_EQ(loaded.levels[0].bestPercent, 100);
    CHECK(loaded.levels[0].completed);
    CHECK_EQ(loaded.levels[0].deathBuckets[6], 1);
    CHECK_EQ(loaded.sessions.size(), size_t(1));
    CHECK_EQ(loaded.sessions[0].bestPercent, 100);
    CHECK_EQ(loaded.pbs.size(), size_t(3));
    CHECK_EQ(loaded.milestones.size(), size_t(9));
    CHECK_EQ(loaded.goals.size(), size_t(1));
    CHECK_EQ(loaded.layout.widgets.size(), size_t(2));
    CHECK_EQ(loaded.layout.hidden[0], std::string("goals"));
    CHECK_EQ(loaded.counters.totalAttempts, store.profile.counters.totalAttempts);
    CHECK(loaded.achievements["finisher"].unlocked);
    CHECK(loaded.days.size() == 1);
    CHECK_EQ(loaded.nextId, store.profile.nextId);

    // second round trip is stable
    CHECK(profileFromString(profileToString(loaded), loaded, &err));
    CHECK_EQ(loaded.levels.size(), size_t(1));

    // import through the store
    Store other;
    other.reset(t);
    CHECK(!other.importString("{not json", &err, t));
    CHECK(err.empty() == false);
    CHECK(other.profile.levels.empty());
    CHECK(other.importString(text, &err, t + 1));
    CHECK_EQ(other.profile.levels.size(), size_t(1));
    CHECK(other.importString("[]", &err, t + 2) == false);

    // empty / partial profile loads with defaults
    Profile fresh;
    CHECK(profileFromString("{}", fresh, &err));
    CHECK(fresh.levels.empty());
    CHECK(fresh.counters.totalAttempts == 0);
    CHECK(profileFromString(R"({"levels":[{"key":"id:5","bestPercent":999,"attempts":-4}]})", fresh, &err));
    CHECK_EQ(fresh.levels.size(), size_t(1));
    CHECK_EQ(fresh.levels[0].bestPercent, 100);
    CHECK_EQ(fresh.levels[0].attempts, 0);

    // prune
    Store pruneStore;
    pruneStore.reset(t);
    for (int i = 0; i < 30; ++i) {
        Session s;
        s.id = i + 1;
        s.levelKey = "id:1";
        s.startedAt = t + i;
        s.endedAt = t + i + 1;
        pruneStore.profile.sessions.push_back(s);
        pruneStore.profile.days["2026-01-" + std::string(i < 10 ? "0" : "") + std::to_string(i + 1)] = DayStats{};
    }
    pruneStore.prune(10, 12);
    CHECK_EQ(pruneStore.profile.sessions.size(), size_t(10));
    CHECK_EQ(pruneStore.profile.sessions.front().id, int64_t{21});
    CHECK_EQ(pruneStore.profile.sessions.back().id, int64_t{30});
    CHECK_EQ(pruneStore.profile.days.size(), size_t(12));
    CHECK(pruneStore.profile.days.begin()->first == "2026-01-19");
}

void testAnalytics() {
    CHECK(std::fabs(consistency({}) - 0.0) < 1e-9);
    CHECK(std::fabs(consistency({50, 50, 50}) - 100.0) < 1e-9);
    CHECK(consistency({10, 20, 30}) < 80.0);
    CHECK(consistency({90, 94, 96, 99}) >= 85.0);
    CHECK(consistency({70, 90, 95, 99}) < 80.0);

    // hotspot ordering
    LevelRecord rec;
    rec.deathBuckets[3] = 2;
    rec.deathBuckets[10] = 5;
    rec.deathBuckets[19] = 1;
    auto hs = hotspots(rec, false, 2);
    CHECK_EQ(hs.size(), size_t(2));
    CHECK_EQ(hs[0].bucket, 10);
    CHECK_EQ(hs[0].count, 5);
    CHECK(std::fabs(hs[1].share - 2.0 / 8.0) < 1e-9);
    CHECK(hotspots(rec, true).empty());

    // trend needs at least 4 sessions
    Profile p;
    p.counters.totalAttempts = 10;
    CHECK(!recentTrend(p).enough);
    for (int i = 0; i < 4; ++i) {
        Session s;
        s.attempts = 5;
        s.bestPercent = 20 + i * 10;
        p.sessions.push_back(s);
    }
    auto trend = recentTrend(p);
    CHECK(!trend.enough == false);
    CHECK(trend.delta > 0.0);
    CHECK(std::fabs(trend.recentAvg - 45.0) < 1e-9);
    CHECK(std::fabs(trend.previousAvg - 25.0) < 1e-9);
    // practice and tiny sessions are ignored
    Session practice;
    practice.practice = true;
    practice.attempts = 20;
    practice.bestPercent = 5;
    p.sessions.push_back(practice);
    Session tiny;
    tiny.attempts = 2;
    tiny.bestPercent = 1;
    p.sessions.push_back(tiny);
    CHECK(std::fabs(recentTrend(p).delta - 20.0) < 1e-9);

    // previous session lookup
    Session other = p.sessions[3];
    CHECK(previousSessionFor(p, p.sessions[3]) == &p.sessions[2]);
    CHECK(previousSessionFor(p, p.sessions[0]) == nullptr);
    (void)other;
}

void testStreaksAndSummaries() {
    Store store;
    i64 now = 1767225600000LL + 12 * 3600 * 1000LL; // a fixed day, noon
    store.reset(now);
    // three consecutive days ending today
    for (int d = 2; d >= 0; --d) {
        i64 t = now - d * 86400000LL;
        store.profile.days[fmt::dayKey(t)].attempts = 10;
        store.profile.days[fmt::dayKey(t)].seconds = 60;
    }
    CHECK_EQ(streakDays(store.profile, now), 3);
    // gap yesterday resets the streak unless today counts
    store.profile.days.erase(fmt::dayKey(now - 86400000LL));
    CHECK_EQ(streakDays(store.profile, now), 1); // only today
    CHECK_EQ(todaySummary(store.profile, now).attempts, 10);
    CHECK_EQ(weekSummary(store.profile, now).attempts, 20);
    store.profile.days.erase(fmt::dayKey(now));
    CHECK_EQ(streakDays(store.profile, now), 0); // only a gap day remains
    CHECK_EQ(todaySummary(store.profile, now).attempts, 0);
    CHECK(todaySummary(store.profile, now).empty());
    Summary empty;
    CHECK(empty.empty());
}

void testStoreReset() {
    Store store;
    store.reset(123);
    CHECK(store.profile.createdAt == 123);
    CHECK(store.profile.levels.empty());
    CHECK(store.active() == nullptr);
}

} // namespace

int main() {
    testJson();
    testFormat();
    testBasicFlow();
    testPractice();
    testGoals();
    testOptions();
    testPersistence();
    testAnalytics();
    testStreaksAndSummaries();
    testStoreReset();

    std::cout << (g_failures == 0 ? "PASS" : "FAILED") << ": " << (g_checks - g_failures) << "/" << g_checks
              << " checks passed\n";
    return g_failures == 0 ? 0 : 1;
}
