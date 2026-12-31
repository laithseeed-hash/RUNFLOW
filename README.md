# RUNFLOW

RUNFLOW is a gameplay companion for Geometry Dash (Geode 6.2.0, GD 2.2091).
It tracks your progress, analyses your performance, organises sessions and practice, and presents everything in a premium dashboard.

RUNFLOW is built for **Geode 6.2.0** and **Geometry Dash 2.2091**. It works fully offline. Nothing leaves your computer.

---

## Features

### Gameplay intelligence
- **Smart progress tracker**: every attempt, death, personal best, completion and 10% milestone is recorded automatically, per level.
- **Performance intelligence**: consistency score per level and per session, typical run range, improvement trend, and the progress ranges where you die most (trouble spots).
- **Session manager**: attempts are grouped into sessions. Each session stores attempts, best percent, active time, consistency and the best-percent delta against the previous session on the same level.
- **Practice companion**: practice attempts, practice best, checkpoints added or removed, and practice sessions are tracked separately. You can choose whether practice is included in statistics.
- **Personal achievements**: 16 RUNFLOW achievements with unlockable accent colours (Gold, Ember, Aurora, Platinum).
- **Goals**: set a target percent on any level and follow its progress.
- **Daily and weekly summaries**: attempts, sessions, personal bests, play time, day streak and recent form.

### The RUNFLOW dashboard
Open it from the **RUNFLOW** button on the main menu or the pause menu. Five pages share one visual language:

- **Home**: welcome hero with last level, today's numbers and day streak, plus a grid of eight widgets: Quick Stats, Personal Bests, Recent Levels, Session Summary, Achievements, Goals, Milestones and Shortcuts. Widgets can be reordered, hidden and replaced with layout presets (Balanced, Minimal, Progress focus).
- **Statistics**: per-level overview, progress chart (area or line), session best bars, consistency panel, overview facts, and trouble spots.
- **Activity**: session history with attempt strips, achievement grid with hints and rewards, and a milestone timeline.
- **Customize**: dark and light themes, nine accent colours with live preview, background style, rounded corners, icon style, typography, compact mode, interface transparency and scale, animation controls, and widget management.
- **Settings**: every option, searchable and grouped by category, with a short description and a reset button per option. The **Data and tools** section holds backup, restore, export, data folder, diagnostics and reset actions.

### In-game overlay and notifications
- A compact overlay in gameplay with level name, personal best, session best, attempts, consistency and practice status. Every row can be toggled. Position, scale, opacity and auto-hide rules are configurable.
- Toast notifications for personal bests, milestones, completions, goals and achievements, with configurable position, duration, animation and sound.

### Settings
57 settings across 9 categories: General, Appearance, Animations, Gameplay, Overlay, Statistics, Notifications, Performance, Advanced.
Every setting is stored in Geode's setting store, so it also appears on the mod's page in Geode's own settings menu. All settings are functional; see `src/geode/Settings.cpp` for the full list with descriptions.

The default key list, defaults and descriptions are checked against `mod.json` by `tools/check_settings.py`.

---

## Data and privacy
- Profile file: `<mod save dir>/profile.json`
- Backup file: `<mod save dir>/backup.json`
- Exports: `<mod save dir>/exports/runflow-export-<timestamp>.json`
- Nothing is sent over the network.

Profiles are stored as plain JSON and are validated on load. An unreadable profile starts a fresh one instead of crashing.

---

## Installation
1. Install [Geode](https://geode-sdk.org) 6.2.0 for Geometry Dash 2.2091.
2. Download `laithseeed.runflow.geode` from the releases or build it yourself.
3. Drop the file into the Geode mods folder (`geode/mods`) and start the game.

---

## Building from source

Requirements: CMake 3.25 or newer, a C++23 compiler, the Geode SDK 6.2.0 and the Geode CLI.

```bash
# Windows, macOS or Android (the Geode CLI fetches the SDK toolchain)
geode build -p windows --config Release
```

The packaged mod is written to `build-*/laithseeed.runflow.geode`.
GitHub Actions builds Windows, macOS, Android32, Android64 and iOS on every push (`.github/workflows/build.yml`).

### Tests
The core layer (`src/core`) does not depend on Geode. It has its own host test suite:

```bash
bash tests/run_tests.sh          # compiles with g++ -std=c++20 and runs tests/core_tests.cpp
python3 tools/check_settings.py  # checks Settings.cpp against mod.json
```

The core tests cover JSON round-trips, profile persistence, import/export, attempt and session tracking, milestones, personal bests, consistency, achievements, accent unlocking, retention pruning, formatting and theme palettes.

---

## Project layout

```
mod.json                  Geode metadata and 57 settings
CMakeLists.txt
src/
  core/                   Geode-free logic (Model, Store, Analytics, Themes, Format, Json)
  geode/
    Settings.*            Live view of Geode settings + setting definitions
    Runtime.*             Bridge between hooks, the store, the HUD and persistence
    Hooks.cpp             PlayLayer, PauseLayer and MenuLayer hooks
    ui/
      Kit.*               Text, icons, buttons, sliders, toggles, cards, empty states
      Charts.*            Progress chart, session bars, attempt strip, meter bar
      Hud.*               In-game overlay and toast notifications
      Dashboard.*         Dashboard shell, navigation, theme, pages
      PageHome.cpp / PageStats.cpp / PageActivity.cpp / PageCustomize.cpp / PageSettings.cpp
resources/                BMFont fonts, 9-slice panels, shadow, glow and 20 icons
tools/make_assets.py      Generates every visual asset from code
tools/check_settings.py   Settings consistency check
tests/                    Host tests for the core layer
```

The design space of the dashboard is 1000 x 620 units. The whole interface is scaled to fit the Geometry Dash window, so spacing, panels and text stay proportional on every screen size.

---

## Performance notes
- No per-frame work in gameplay: the overlay refreshes on Geode's scheduler at the chosen update frequency (low 1 s, normal 0.5 s, high 0.25 s).
- Overlay labels only call `setText` when the displayed value actually changes.
- Saves happen at most every 30 seconds in lazy mode, 5 seconds in balanced mode, or right away in instant mode.
- Lightweight rendering and Reduce effects remove shadows, glows and gradients and thin out chart nodes.
- Profile history is bounded: sessions, days, PB events, milestones and per-level attempt history all have retention limits, and the limits are applied when settings change.
- Reduced motion and disabled animations turn off transitions without breaking layout.

---

## Credits and license
- Code, design and visual assets: laithseeed. Assets are generated by `tools/make_assets.py`.
- Font: Inter by Rasmus Andersson, licensed under the SIL Open Font License 1.1. See [THIRD_PARTY.md](THIRD_PARTY.md).
- Built with the [Geode SDK](https://geode-sdk.org) (MIT).

RUNFLOW is released under the MIT License. See [LICENSE](LICENSE).
