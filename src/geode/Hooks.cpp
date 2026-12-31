#include "Runtime.hpp"
#include "ui/Dashboard.hpp"
#include "ui/Hud.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <cmath>

using namespace geode::prelude;

namespace {

constexpr int kHudTag = 0x52554E31;
constexpr int kPauseMenuTag = 0x52554E32;
constexpr int kMainMenuTag = 0x52554E33;

} // namespace

// Tracks attempts, deaths, practice checkpoints and completions. The hooks only
// read game state; they never change gameplay, hitboxes, speed or progress.
class $modify(RunflowPlayLayer, PlayLayer) {
    struct Fields {
        bool inInit = false;
        bool deathHandled = false;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        auto* f = m_fields.self();
        f->inInit = true;
        f->deathHandled = false;
        if (!PlayLayer::init(level, dontCreateObjects)) return false;
        f->inInit = false;

        auto& rt = runflow::runtime();
        if (!rt.initialized()) return true;
        if (!rt.cfg().isEnabled()) return true;

        rt.onLevelStart(this);
        rt.onAttemptStart();

        if (!this->getChildByTag(kHudTag)) {
            if (auto* hud = runflow::ui::RunflowHud::create(this)) {
                hud->setTag(kHudTag);
                this->addChild(hud, 1000);
                rt.attachHud(hud);
            }
        }
        return true;
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        auto* f = m_fields.self();
        f->deathHandled = false;
        auto& rt = runflow::runtime();
        if (!rt.initialized() || !rt.cfg().isEnabled()) return;
        if (f->inInit) return; // the first attempt is counted right after init finishes
        rt.onAttemptStart();
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        auto* f = m_fields.self();
        auto& rt = runflow::runtime();
        bool track = rt.initialized() && rt.cfg().isEnabled() && !f->deathHandled;
        int percent = 0;
        if (track) {
            percent = static_cast<int>(std::lround(this->getCurrentPercent()));
            f->deathHandled = true;
        }
        PlayLayer::destroyPlayer(player, object);
        if (track) rt.onDeath(this, percent);
    }

    void levelComplete() {
        PlayLayer::levelComplete();
        auto& rt = runflow::runtime();
        if (rt.initialized() && rt.cfg().isEnabled()) rt.onComplete();
    }

    void togglePracticeMode(bool practice) {
        PlayLayer::togglePracticeMode(practice);
        auto& rt = runflow::runtime();
        if (rt.initialized() && rt.cfg().isEnabled()) rt.onPracticeToggle(practice);
    }

    CheckpointObject* createCheckpoint() {
        auto* cp = PlayLayer::createCheckpoint();
        auto& rt = runflow::runtime();
        if (rt.initialized() && rt.cfg().isEnabled()) rt.onCheckpoint(true, this);
        return cp;
    }

    void removeCheckpoint(bool first) {
        PlayLayer::removeCheckpoint(first);
        auto& rt = runflow::runtime();
        if (rt.initialized() && rt.cfg().isEnabled()) rt.onCheckpoint(false, this);
    }

    void pauseGame(bool unfocused) {
        PlayLayer::pauseGame(unfocused);
        if (unfocused) return;
        auto& rt = runflow::runtime();
        if (rt.initialized()) rt.onPauseState(true);
    }

    void resume() {
        PlayLayer::resume();
        auto& rt = runflow::runtime();
        if (rt.initialized()) rt.onPauseState(false);
    }

    void onExit() {
        auto& rt = runflow::runtime();
        if (rt.initialized()) rt.onExit(this);
        PlayLayer::onExit();
    }
};

// Adds the RUNFLOW shortcut to the pause menu and keeps the pause state in sync.
class $modify(RunflowPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        auto& rt = runflow::runtime();
        if (!rt.initialized() || !rt.cfg().isEnabled()) return;
        if (this->getChildByTag(kPauseMenuTag)) return;

        auto winSize = CCDirector::get()->getWinSize();
        auto* menu = CCMenu::create();
        menu->setTag(kPauseMenuTag);
        menu->setPosition({0.0f, 0.0f});
        this->addChild(menu, 100);

        auto* btn = runflow::ui::makeSmallGameButton("RUNFLOW", []() {
            runflow::ui::openDashboard("home");
        });
        if (btn) {
            menu->addChild(btn);
            btn->setPosition({winSize.width - 58.0f, 24.0f});
        }
    }

    void onResume(CCObject* sender) {
        PauseLayer::onResume(sender);
        runflow::runtime().onPauseState(false);
    }

    void onQuit(CCObject* sender) {
        runflow::runtime().onPauseState(false);
        PauseLayer::onQuit(sender);
    }
};

// Adds a RUNFLOW shortcut to the main menu and opens the dashboard on launch when requested.
class $modify(RunflowMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        auto& rt = runflow::runtime();
        if (!rt.initialized()) return true;

        auto winSize = CCDirector::get()->getWinSize();
        if (!this->getChildByTag(kMainMenuTag)) {
            auto* menu = CCMenu::create();
            menu->setTag(kMainMenuTag);
            menu->setPosition({0.0f, 0.0f});
            this->addChild(menu, 100);
            auto* btn = runflow::ui::makeSmallGameButton("RUNFLOW", []() {
                runflow::ui::openDashboard(runflow::runtime().cfg().s("default-menu"));
            });
            if (btn) {
                menu->addChild(btn);
                btn->setPosition({winSize.width - 56.0f, winSize.height - 24.0f});
            }
        }
        if (rt.cfg().isEnabled() && rt.cfg().b("launch-open-dashboard")) {
            this->scheduleOnce(schedule_selector(RunflowMenuLayer::openOnLaunch), 0.45f);
        }
        return true;
    }

    void openOnLaunch(float) {
        runflow::runtime().tryOpenOnLaunch();
    }
};
