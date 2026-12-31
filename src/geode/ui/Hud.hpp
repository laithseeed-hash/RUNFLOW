#pragma once

#include "../../core/Store.hpp"

#include <Geode/Geode.hpp>
#include <string>
#include <vector>

namespace runflow::ui {

/// Lives inside a PlayLayer. Draws the in-game overlay, shows animated toasts and
/// drives the periodic tracking tick. It never handles touches.
class RunflowHud : public cocos2d::CCNode {
public:
    static RunflowHud* create(PlayLayer* play);
    bool init(PlayLayer* play);
    ~RunflowHud() override;

    void toast(rf::Event const& ev);
    void refreshOverlay();
    void notifyConfigChanged();

private:
    struct OverlayRefs {
        geode::Label* name = nullptr;
        geode::Label* pb = nullptr;
        geode::Label* session = nullptr;
        geode::Label* consistency = nullptr;
        geode::Label* practice = nullptr;
    };

    PlayLayer* m_play = nullptr;
    cocos2d::CCNode* m_overlay = nullptr;
    cocos2d::CCNode* m_toasts = nullptr;
    OverlayRefs m_refs;
    float m_overlayW = 0.0f;
    float m_overlayH = 0.0f;
    int m_builtRev = -1;
    bool m_overlayVisible = false;
    std::string m_cache[5];
    std::vector<cocos2d::CCNode*> m_activeToasts;

    void tick(float dt);
    void rebuildOverlay();
    void positionOverlay();
    void toastFinished(cocos2d::CCNode* node);
    cocos2d::CCNode* buildToast(rf::Event const& ev, int slot);
};

} // namespace runflow::ui
