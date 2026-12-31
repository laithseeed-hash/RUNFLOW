#pragma once

#include "../core/Store.hpp"
#include "Settings.hpp"

#include <Geode/Geode.hpp>
#include <string>
#include <vector>

namespace runflow {

namespace ui {
class RunflowHud;
}

inline constexpr char const* kRunflowId = "laithseeed.runflow";

/// Wall clock time in milliseconds since the Unix epoch.
int64_t nowMs();

/// Owns the profile, the settings view and the bridge between Geode hooks and the core.
class Runtime {
public:
    void init();
    void reloadConfig();
    Config const& cfg() const { return m_cfg; }
    Config& cfg() { return m_cfg; }
    rf::Palette palette() const;
    rf::Store& store() { return m_store; }
    rf::Store const& store() const { return m_store; }
    bool initialized() const { return m_initialized; }
    std::string const& status() const { return m_status; }

    // ------------------------------------------------------------------ gameplay
    void onLevelStart(PlayLayer* pl);
    void onAttemptStart();
    void onTick(PlayLayer* pl, double dt);
    void onDeath(PlayLayer* pl, int percent);
    void onComplete();
    void onPracticeToggle(bool practice);
    void onCheckpoint(bool added, PlayLayer* pl);
    void onExit(PlayLayer* pl);
    void onPauseState(bool paused);
    bool isPaused() const { return m_paused; }

    rf::LevelRecord const* currentRecord() const;

    // ------------------------------------------------------------------ hud / events
    void attachHud(ui::RunflowHud* hud);
    void detachHud(ui::RunflowHud* hud);
    ui::RunflowHud* hud() const { return m_hud; }
    bool notificationsEnabledFor(rf::EventKind kind) const;

    // ------------------------------------------------------------------ settings
    void onSettingsChanged();

    // ------------------------------------------------------------------ data
    void markDirty();
    void maybeSave();
    void save(bool force = false);
    bool backupNow();
    bool restoreBackup();
    bool hasBackup() const;
    bool exportNow(std::string& outPath);
    bool clearHistory();
    std::string diagnostics() const;
    int64_t lastSaveMs() const { return m_lastSaveMs; }
    std::string profilePath() const;
    std::string backupPath() const;

    /// Opens the dashboard once after launch when the user asked for it.
    void tryOpenOnLaunch();

private:
    Config m_cfg;
    rf::Store m_store;
    bool m_initialized = false;
    bool m_dirty = false;
    bool m_paused = false;
    bool m_launchHandled = false;
    int64_t m_lastSaveMs = 0;
    int64_t m_lastSaveTryMs = 0;
    ui::RunflowHud* m_hud = nullptr;
    std::string m_currentKey;
    std::string m_status = "Not loaded";
    std::string m_lastPerformancePreset;

    void loadProfile();
    void applyOptions();
    void applyPerformancePreset(std::string const& preset);
    void dispatch(std::vector<rf::Event>&& events);
};

Runtime& runtime();

/// Builds a trackable description of a Geometry Dash level.
rf::LevelInfo levelInfoFor(GJGameLevel* level);

} // namespace runflow
