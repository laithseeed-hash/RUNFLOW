#include "Runtime.hpp"

#include "../core/Analytics.hpp"
#include "../core/Format.hpp"
#include "ui/Hud.hpp"

#include <Geode/binding/GJGameLevel.hpp>
#include <Geode/binding/PlayLayer.hpp>
#include <Geode/utils/file.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <ctime>

using namespace geode::prelude;

namespace runflow {

namespace ui {
void openDashboard(std::string const& page);
}

int64_t nowMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}

Runtime& runtime() {
    static Runtime instance;
    return instance;
}

rf::LevelInfo levelInfoFor(GJGameLevel* level) {
    rf::LevelInfo info;
    if (!level) {
        info.key = "unknown";
        info.name = "Unknown level";
        return info;
    }
    info.name = level->m_levelName;
    info.creator = level->m_creatorName;
    info.levelId = level->m_levelID.value();
    info.difficulty = static_cast<int>(level->m_difficulty);
    info.stars = level->m_stars.value();
    info.length = level->m_levelLength;
    info.platformer = false;
    if (info.levelId > 0) {
        info.key = "id:" + std::to_string(info.levelId);
    } else {
        info.key = "local:" + info.name + "|" + info.creator;
    }
    return info;
}

std::string Runtime::profilePath() const {
    return (Mod::get()->getSaveDir() / "profile.json").string();
}

std::string Runtime::backupPath() const {
    return (Mod::get()->getSaveDir() / "backup.json").string();
}

void Runtime::init() {
    if (m_initialized) return;
    m_cfg.reload();
    m_lastPerformancePreset = m_cfg.s("performance-preset");
    loadProfile();
    applyOptions();
    m_initialized = true;
    log::info("RUNFLOW: ready ({})", m_status);
}

void Runtime::reloadConfig() {
    m_cfg.reload();
    applyOptions();
}

void Runtime::applyOptions() {
    auto& o = m_store.options;
    o.trackAttempts = m_cfg.b("track-attempts");
    o.trackProgress = m_cfg.b("track-progress");
    o.trackSessions = m_cfg.b("track-sessions");
    o.trackPractice = m_cfg.b("track-practice");
    o.collectStats = m_cfg.b("collect-stats");
}

void Runtime::applyPerformancePreset(std::string const& preset) {
    if (preset == "low") {
        m_cfg.setBool("lightweight-mode", true);
        m_cfg.setBool("reduce-effects", true);
        m_cfg.setString("update-frequency", "low");
        m_cfg.setBool("overlay-lite", true);
        m_cfg.setBool("animations-enabled", false);
    } else if (preset == "medium") {
        m_cfg.setBool("lightweight-mode", false);
        m_cfg.setBool("reduce-effects", false);
        m_cfg.setString("update-frequency", "normal");
        m_cfg.setBool("overlay-lite", false);
        m_cfg.setBool("animations-enabled", true);
    } else if (preset == "high") {
        m_cfg.setBool("lightweight-mode", false);
        m_cfg.setBool("reduce-effects", false);
        m_cfg.setString("update-frequency", "high");
        m_cfg.setBool("overlay-lite", false);
        m_cfg.setBool("animations-enabled", true);
    } else if (preset == "auto") {
#if defined(GEODE_IS_ANDROID)
        m_cfg.setBool("lightweight-mode", true);
        m_cfg.setBool("reduce-effects", true);
        m_cfg.setString("update-frequency", "normal");
        m_cfg.setBool("overlay-lite", false);
        m_cfg.setBool("animations-enabled", true);
#else
        m_cfg.setBool("lightweight-mode", false);
        m_cfg.setBool("reduce-effects", false);
        m_cfg.setString("update-frequency", "high");
        m_cfg.setBool("overlay-lite", false);
        m_cfg.setBool("animations-enabled", true);
#endif
        m_lastPerformancePreset = "auto";
    }
}

rf::Palette Runtime::palette() const {
    bool light = m_cfg.s("theme") == "light";
    auto const* acc = rf::findAccent(m_cfg.s("accent"));
    if (!acc || !rf::isAccentUnlocked(m_store.profile, *acc)) acc = rf::findAccent("flow");
    if (!acc) return rf::makePalette(light, {91, 124, 250}, {139, 92, 246});
    return rf::makePalette(light, acc->color, acc->color2);
}

void Runtime::loadProfile() {
    auto path = Mod::get()->getSaveDir() / "profile.json";
    auto text = geode::utils::file::readString(path);
    int64_t now = nowMs();
    if (text.isOk()) {
        std::string err;
        if (m_store.importString(text.unwrap(), &err, now)) {
            m_status = rf::fmt::number(static_cast<int64_t>(m_store.profile.levels.size())) + " levels tracked";
            m_store.prune(m_cfg.i("history-max-sessions"), m_cfg.i("history-max-days"));
        } else {
            log::warn("RUNFLOW: profile could not be read ({})", err);
            m_store.reset(now);
            m_status = "Profile was unreadable and has been restarted";
        }
    } else {
        m_store.reset(now);
        m_status = "New profile";
    }
    m_store.profile.updatedAt = now;
}

void Runtime::markDirty() {
    m_dirty = true;
    maybeSave();
}

void Runtime::maybeSave() {
    save(false);
}

void Runtime::save(bool force) {
    if (!m_initialized) return;
    int64_t now = nowMs();
    if (!force) {
        if (!m_dirty) return;
        auto const& mode = m_cfg.s("autosave-mode");
        int64_t interval = 5000;
        if (mode == "instant") interval = 0;
        else if (mode == "lazy") interval = 30000;
        if (now - m_lastSaveTryMs < interval) return;
    }
    m_lastSaveTryMs = now;
    if (!force && !m_cfg.b("collect-stats")) {
        m_dirty = false;
        return;
    }
    auto& profile = m_store.profile;
    m_store.prune(m_cfg.i("history-max-sessions"), m_cfg.i("history-max-days"));
    profile.updatedAt = now;
    auto path = Mod::get()->getSaveDir() / "profile.json";
    auto res = geode::utils::file::writeStringSafe(path, m_store.exportString());
    if (res.isOk()) {
        m_lastSaveMs = now;
        m_dirty = false;
        if (m_cfg.b("debug-logging")) {
            log::info("RUNFLOW: saved profile ({} levels, {} sessions)", profile.levels.size(), profile.sessions.size());
        }
    } else {
        log::warn("RUNFLOW: could not write profile");
    }
}

void Runtime::dispatch(std::vector<rf::Event>&& events) {
    if (events.empty()) return;
    if (m_cfg.b("debug-logging")) {
        for (auto const& e : events) log::info("RUNFLOW event: {} - {}", e.title, e.message);
    }
    if (!m_hud) return;
    for (auto const& e : events) {
        if (!notificationsEnabledFor(e.kind)) continue;
        m_hud->toast(e);
    }
}

bool Runtime::notificationsEnabledFor(rf::EventKind kind) const {
    if (!m_cfg.b("notifications-enabled") || !m_cfg.isEnabled()) return false;
    switch (kind) {
        case rf::EventKind::NewBest: return m_cfg.b("pb-notifications");
        case rf::EventKind::Milestone: return m_cfg.b("milestone-notifications");
        case rf::EventKind::Achievement: return m_cfg.b("achievement-notifications");
        case rf::EventKind::Completed: return m_cfg.b("completion-notifications");
        case rf::EventKind::GoalComplete: return m_cfg.b("goal-notifications");
        case rf::EventKind::SessionSummary: return true;
    }
    return true;
}

// --------------------------------------------------------------------------- gameplay

void Runtime::onLevelStart(PlayLayer* pl) {
    if (!m_initialized || !pl) return;
    if (!m_cfg.isEnabled()) {
        m_currentKey.clear();
        return;
    }
    applyOptions();
    auto info = levelInfoFor(pl->m_level);
    m_currentKey = info.key;
    m_paused = false;
    m_store.beginLevel(info, pl->m_isPracticeMode, nowMs());
    m_store.profile.updatedAt = nowMs();
    if (m_cfg.b("debug-logging")) {
        log::info("RUNFLOW: level start '{}' ({}) practice={}", info.name, info.key, pl->m_isPracticeMode);
    }
}

void Runtime::onAttemptStart() {
    if (!m_initialized || !m_cfg.isEnabled()) return;
    m_store.beginAttempt(nowMs());
    markDirty();
}

void Runtime::onTick(PlayLayer* pl, double dt) {
    if (!m_initialized || !pl || !m_cfg.isEnabled()) return;
    m_paused = pl->m_isPaused;
    if (m_paused || !m_store.active()) return;
    int percent = static_cast<int>(std::lround(pl->getCurrentPercent()));
    percent = std::clamp(percent, 0, 100);
    dispatch(m_store.tick(percent, dt, nowMs()));
    if (m_dirty) maybeSave();
}

void Runtime::onDeath(PlayLayer* pl, int percent) {
    (void)pl;
    if (!m_initialized || !m_cfg.isEnabled() || !m_store.active()) return;
    dispatch(m_store.onDeath(percent, nowMs()));
    markDirty();
    if (m_hud) m_hud->refreshOverlay();
}

void Runtime::onComplete() {
    if (!m_initialized || !m_cfg.isEnabled() || !m_store.active()) return;
    dispatch(m_store.onComplete(nowMs()));
    markDirty();
    if (m_hud) m_hud->refreshOverlay();
}

void Runtime::onPracticeToggle(bool practice) {
    if (!m_initialized || !m_cfg.isEnabled()) return;
    m_store.setPractice(practice);
    markDirty();
    if (m_hud) m_hud->refreshOverlay();
}

void Runtime::onCheckpoint(bool added, PlayLayer* pl) {
    if (!m_initialized || !m_cfg.isEnabled() || !pl) return;
    if (added) {
        int percent = static_cast<int>(std::lround(pl->getCurrentPercent()));
        (void)m_store.onCheckpointAdded(std::clamp(percent, 0, 100));
    } else {
        (void)m_store.onCheckpointRemoved();
    }
    m_dirty = true;
}

void Runtime::onPauseState(bool paused) {
    m_paused = paused;
    if (m_hud) m_hud->refreshOverlay();
}

void Runtime::onExit(PlayLayer* pl) {
    (void)pl;
    if (!m_initialized) return;
    detachHud(m_hud);
    if (m_cfg.isEnabled() && m_store.active()) {
        dispatch(m_store.endLevel(nowMs()));
    }
    m_paused = false;
    m_currentKey.clear();
    if (m_dirty) save(true);
}

rf::LevelRecord const* Runtime::currentRecord() const {
    if (m_currentKey.empty()) return nullptr;
    return m_store.findLevel(m_currentKey);
}

void Runtime::attachHud(ui::RunflowHud* hud) {
    m_hud = hud;
}

void Runtime::detachHud(ui::RunflowHud* hud) {
    if (m_hud == hud) m_hud = nullptr;
}

void Runtime::onSettingsChanged() {
    reloadConfig();
    auto preset = m_cfg.s("performance-preset");
    if (preset != m_lastPerformancePreset) {
        m_lastPerformancePreset = preset;
        applyPerformancePreset(preset);
    }
    // retention limits may have shrunk: apply them right away
    m_store.prune(m_cfg.i("history-max-sessions"), m_cfg.i("history-max-days"));
    if (m_initialized) markDirty();
    if (m_hud) m_hud->notifyConfigChanged();
}

void Runtime::tryOpenOnLaunch() {
    if (m_launchHandled) return;
    m_launchHandled = true;
    if (!m_initialized || !m_cfg.isEnabled() || !m_cfg.b("launch-open-dashboard")) return;
    ui::openDashboard(m_cfg.s("default-menu"));
}

// --------------------------------------------------------------------------- data management

bool Runtime::hasBackup() const {
    auto text = geode::utils::file::readString(Mod::get()->getSaveDir() / "backup.json");
    return text.isOk();
}

bool Runtime::backupNow() {
    if (!m_initialized) return false;
    save(true);
    auto res = geode::utils::file::writeStringSafe(Mod::get()->getSaveDir() / "backup.json", m_store.exportString());
    return res.isOk();
}

bool Runtime::restoreBackup() {
    if (!m_initialized) return false;
    auto text = geode::utils::file::readString(Mod::get()->getSaveDir() / "backup.json");
    if (!text.isOk()) return false;
    std::string err;
    if (!m_store.importString(text.unwrap(), &err, nowMs())) return false;
    m_dirty = true;
    save(true);
    if (m_hud) m_hud->notifyConfigChanged();
    return true;
}

bool Runtime::exportNow(std::string& outPath) {
    if (!m_initialized) return false;
    auto dir = Mod::get()->getSaveDir() / "exports";
    (void)geode::utils::file::createDirectoryAll(dir);
    std::time_t t = static_cast<std::time_t>(nowMs() / 1000);
    std::tm tm{};
#if defined(_WIN32)
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char stamp[32];
    std::snprintf(stamp, sizeof(stamp), "%04d%02d%02d-%02d%02d%02d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour,
                  tm.tm_min, tm.tm_sec);
    auto path = dir / (std::string("runflow-export-") + stamp + ".json");
    auto res = geode::utils::file::writeStringSafe(path, m_store.exportString());
    if (!res.isOk()) return false;
    outPath = path.string();
    return true;
}

bool Runtime::clearHistory() {
    if (!m_initialized) return false;
    m_store.reset(nowMs());
    m_dirty = true;
    save(true);
    if (m_hud) m_hud->notifyConfigChanged();
    return true;
}

std::string Runtime::diagnostics() const {
    auto const& p = m_store.profile;
    std::string out;
    out += "RUNFLOW " + fmt::format("{}", Mod::get()->getVersion()) + " | Geode " + fmt::format("{}", Loader::get()->getVersion()) + "\n";
    out += "Status: " + m_status + "\n";
    out += "Profile: " + profilePath() + "\n";
    out += "Levels: " + std::to_string(p.levels.size()) + " | Sessions: " + std::to_string(p.sessions.size()) +
           " | PB events: " + std::to_string(p.pbs.size()) + "\n";
    out += "Milestones: " + std::to_string(p.milestones.size()) + " | Days: " + std::to_string(p.days.size()) +
           " | Achievements: " + std::to_string(p.achievements.size()) + "\n";
    out += "Profile bytes: " + std::to_string(m_store.exportString().size()) + "\n";
    int64_t last = m_lastSaveMs;
    out += std::string("Last save: ") + (last > 0 ? rf::fmt::relative(last, nowMs()) : "not yet this session") + "\n";
    out += std::string("Enabled: ") + (m_cfg.isEnabled() ? "yes" : "no") + " | Collecting: " +
           (m_cfg.b("collect-stats") ? "yes" : "no") + " | Overlay: " + (m_cfg.b("overlay-enabled") ? "on" : "off") + "\n";
    out += std::string("Theme: ") + m_cfg.s("theme") + " | Accent: " + m_cfg.s("accent") + " | Update: " + m_cfg.s("update-frequency");
    return out;
}

} // namespace runflow
