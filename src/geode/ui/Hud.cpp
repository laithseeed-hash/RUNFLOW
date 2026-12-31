#include "Hud.hpp"

#include "Kit.hpp"
#include "../Runtime.hpp"
#include "../../core/Analytics.hpp"
#include "../../core/Format.hpp"

#include <Geode/binding/FMODAudioEngine.hpp>
#include <Geode/binding/PlayLayer.hpp>

#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace runflow::ui {

namespace {

constexpr float kOverlayW = 196.0f;
constexpr float kOverlayBaseScale = 0.44f;
constexpr float kToastBaseScale = 0.5f;
constexpr int kMaxToasts = 3;

std::string truncate(std::string text, size_t maxLen) {
    // keep UTF-8 sequences intact
    if (text.size() <= maxLen) return text;
    size_t cut = maxLen;
    while (cut > 0 && (static_cast<unsigned char>(text[cut]) & 0xC0) == 0x80) --cut;
    return text.substr(0, cut) + "...";
}

rf::Rgb toastAccent(rf::EventKind kind) {
    auto p = pal();
    switch (kind) {
        case rf::EventKind::NewBest: return p.accent;
        case rf::EventKind::Milestone: return mix(p.accent, p.accent2, 0.6f);
        case rf::EventKind::Achievement: return p.warn;
        case rf::EventKind::Completed: return p.good;
        case rf::EventKind::GoalComplete: return p.accent2;
        case rf::EventKind::SessionSummary: return p.muted;
    }
    return p.accent;
}

float toastSpeed(rf::EventKind kind) {
    switch (kind) {
        case rf::EventKind::NewBest: return 1.15f;
        case rf::EventKind::Milestone: return 1.05f;
        case rf::EventKind::Achievement: return 1.0f;
        case rf::EventKind::Completed: return 0.95f;
        case rf::EventKind::GoalComplete: return 1.1f;
        case rf::EventKind::SessionSummary: return 0.9f;
    }
    return 1.0f;
}

std::string toastIcon(rf::EventKind kind) {
    switch (kind) {
        case rf::EventKind::NewBest: return "trophy";
        case rf::EventKind::Milestone: return "star";
        case rf::EventKind::Achievement: return "star";
        case rf::EventKind::Completed: return "flag";
        case rf::EventKind::GoalComplete: return "target";
        case rf::EventKind::SessionSummary: return "clock";
    }
    return "spark";
}

} // namespace

RunflowHud* RunflowHud::create(PlayLayer* play) {
    auto* ret = new RunflowHud();
    if (ret->init(play)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool RunflowHud::init(PlayLayer* play) {
    if (!CCNode::init()) return false;
    m_play = play;
    auto winSize = CCDirector::get()->getWinSize();
    this->setContentSize(winSize);
    this->setAnchorPoint({0.0f, 0.0f});
    this->setPosition({0.0f, 0.0f});

    m_overlay = CCNode::create();
    m_overlay->setAnchorPoint({0.0f, 0.0f});
    this->addChild(m_overlay, 1);

    m_toasts = CCNode::create();
    m_toasts->setAnchorPoint({0.0f, 0.0f});
    m_toasts->setPosition({0.0f, 0.0f});
    this->addChild(m_toasts, 5);

    rebuildOverlay();
    double interval = runtime().cfg().tickInterval();
    this->schedule(schedule_selector(RunflowHud::tick), static_cast<float>(interval));
    refreshOverlay();
    if (runtime().cfg().b("debug-info")) {
        log::info("RUNFLOW self-check: HUD initialized (overlay built, tick {:.2f}s)", interval);
    }
    return true;
}

RunflowHud::~RunflowHud() {
    runtime().detachHud(this);
}

void RunflowHud::notifyConfigChanged() {
    if (!runtime().initialized()) return;
    this->unschedule(schedule_selector(RunflowHud::tick));
    double interval = runtime().cfg().tickInterval();
    this->schedule(schedule_selector(RunflowHud::tick), static_cast<float>(interval));
    m_builtRev = -1;
    rebuildOverlay();
    refreshOverlay();
}

void RunflowHud::rebuildOverlay() {
    if (!m_overlay) return;
    m_overlay->removeAllChildrenWithCleanup(true);
    m_refs = {};
    m_overlayH = 0.0f;
    m_overlayW = kOverlayW;
    for (auto& c : m_cache) c.clear();
    m_overlay->setScale(kOverlayBaseScale * static_cast<float>(std::clamp(runtime().cfg().i("overlay-scale"), 70, 130)) / 100.0f);

    auto const& cfg = runtime().cfg();
    m_builtRev = cfg.revision();
    if (!cfg.b("overlay-enabled") || !cfg.isEnabled()) {
        m_overlay->setVisible(false);
        return;
    }

    auto p = pal();
    bool lite = cfg.b("overlay-lite");
    bool showName = cfg.b("overlay-show-level") && !lite;
    bool showPb = cfg.b("overlay-show-pb");
    bool showSession = cfg.b("overlay-show-session");
    bool showCons = cfg.b("overlay-show-consistency") && !lite;
    bool showPractice = cfg.b("overlay-show-practice") && !lite;
    if (lite) {
        showPb = true;
        showSession = true;
    }

    struct Row {
        geode::Label* l;
        float h;
    };
    std::vector<Row> rows;
    float leftX = 16.0f;
    auto makeRow = [&](float pxSize, rf::Rgb color, bool heading, float rowH, bool limited) -> geode::Label* {
        auto* l = label(" ", pxSize, color, heading, limited ? kOverlayW - leftX - 10.0f : 0.0f);
        if (!l) return nullptr;
        l->setAnchorPoint({0.0f, 0.5f});
        m_overlay->addChild(l, 2);
        rows.push_back({l, rowH});
        return l;
    };

    if (showName) m_refs.name = makeRow(11.0f, p.muted, false, 15.0f, true);
    if (showPb) m_refs.pb = makeRow(15.5f, p.accent, true, 21.0f, true);
    if (showSession) m_refs.session = makeRow(12.0f, p.text, false, 17.0f, true);
    if (showCons) m_refs.consistency = makeRow(12.0f, p.text, false, 17.0f, true);
    if (showPractice) m_refs.practice = makeRow(12.0f, p.warn, false, 17.0f, true);

    float rowsH = 0.0f;
    for (auto const& r : rows) rowsH += r.h;
    m_overlayH = 12.0f + rowsH + 10.0f;

    int opacity = std::clamp(cfg.i("overlay-opacity"), 20, 100);
    rf::Rgb bgColor = p.light ? rf::Rgb{248, 250, 254} : rf::Rgb{16, 19, 29};
    bool effects = !cfg.b("lightweight-mode") && !cfg.b("reduce-effects");
    if (effects) {
        if (auto* sh = shadowFor({kOverlayW, m_overlayH}, 8)) {
            sh->setPosition({kOverlayW * 0.5f, m_overlayH * 0.5f - 2.0f});
            sh->setOpacity(static_cast<GLubyte>(p.light ? 36 : 80));
            m_overlay->addChild(sh, 0);
        }
    }
    if (auto* bg = roundRect({kOverlayW, m_overlayH}, bgColor, static_cast<int>(238.0f * opacity / 100.0f))) {
        bg->setPosition({kOverlayW * 0.5f, m_overlayH * 0.5f});
        m_overlay->addChild(bg, 1);
    }
    if (auto* bar = roundRect({3.0f, m_overlayH - 16.0f}, p.accent, 235, true)) {
        bar->setPosition({8.0f, m_overlayH * 0.5f});
        m_overlay->addChild(bar, 2);
    }

    float acc = 0.0f;
    for (auto const& r : rows) {
        float y = m_overlayH - 10.0f - acc - r.h * 0.5f;
        r.l->setPosition({leftX, y});
        acc += r.h;
    }
    positionOverlay();
}

void RunflowHud::positionOverlay() {
    if (!m_overlay) return;
    auto winSize = CCDirector::get()->getWinSize();
    float s = m_overlay->getScale();
    float w = kOverlayW * s;
    float h = m_overlayH * s;
    float m = 8.0f;
    auto const& pos = runtime().cfg().s("overlay-position");
    float x = m;
    float y = winSize.height - m - h;
    if (pos == "top-right") {
        x = winSize.width - m - w;
        y = winSize.height - m - h;
    } else if (pos == "top-center") {
        x = (winSize.width - w) * 0.5f;
        y = winSize.height - m - h;
    } else if (pos == "bottom-left") {
        x = m;
        y = m;
    } else if (pos == "bottom-right") {
        x = winSize.width - m - w;
        y = m;
    }
    m_overlay->setPosition({x, y});
}

void RunflowHud::refreshOverlay() {
    if (!m_overlay) return;
    auto const& cfg = runtime().cfg();
    if (m_builtRev != cfg.revision() || m_overlay->getScale() != kOverlayBaseScale * static_cast<float>(std::clamp(cfg.i("overlay-scale"), 70, 130)) / 100.0f) {
        rebuildOverlay();
    }
    if (m_overlayH <= 0.0f) {
        m_overlay->setVisible(false);
        return;
    }

    auto const& rt = runtime();
    auto const* active = rt.store().active();
    bool paused = rt.isPaused();
    bool visible = rt.initialized() && cfg.isEnabled() && cfg.b("overlay-enabled") && cfg.b("overlay-in-gameplay") && active != nullptr;
    if (visible && paused && cfg.b("overlay-hide-in-menus")) visible = false;
    if (visible && !paused && cfg.b("overlay-hide-in-play")) visible = false;
    if (m_overlayVisible != visible) {
        m_overlayVisible = visible;
        m_overlay->setVisible(visible);
    }
    if (!visible || !active) return;

    auto p = pal();
    auto const* rec = rt.currentRecord();
    bool lite = cfg.b("overlay-lite");

    // header: level name
    if (m_refs.name) {
        std::string name = truncate(active->info.name, 30);
        if (m_cache[0] != name) {
            m_cache[0] = name;
            m_refs.name->setText(name);
        }
        m_refs.name->setColor(c3(p.muted));
    }
    if (m_refs.pb) {
        std::string pb;
        if (rec && rec->completed) {
            pb = "Completed";
        } else {
            pb = "PB " + (rec ? std::to_string(rec->bestPercent) : std::string("0")) + "%";
        }
        if (m_cache[1] != pb) {
            m_cache[1] = pb;
            m_refs.pb->setText(pb);
        }
        m_refs.pb->setColor(c3(p.accent));
    }
    if (m_refs.session) {
        std::string s = "Session " + std::to_string(active->sessionBestAny) + "% | " + rf::fmt::number(active->attempts) +
                        (active->attempts == 1 ? " try" : " tries");
        if (m_cache[2] != s) {
            m_cache[2] = s;
            m_refs.session->setText(s);
        }
        m_refs.session->setColor(c3(p.text));
    }
    if (m_refs.consistency) {
        int c = static_cast<int>(std::lround(rt.store().activeConsistency()));
        std::string s = "Consistency " + std::to_string(c);
        if (m_cache[3] != s) {
            m_cache[3] = s;
            m_refs.consistency->setText(s);
        }
        rf::Rgb col = c >= 85 ? p.good : (c >= 65 ? p.text : p.muted);
        m_refs.consistency->setColor(c3(col));
    }
    if (m_refs.practice) {
        bool show = active->practice && !lite;
        std::string s = show ? ("Practice | best " + std::to_string(rec ? rec->practiceBest : 0) + "%") : "";
        if (m_cache[4] != s) {
            m_cache[4] = s;
            m_refs.practice->setText(s);
        }
        m_refs.practice->setColor(c3(p.warn));
        m_refs.practice->setVisible(show);
    }

    positionOverlay();
}

void RunflowHud::tick(float dt) {
    auto& rt = runtime();
    if (!rt.initialized() || !m_play) return;
    if (rt.cfg().isEnabled()) rt.onTick(m_play, static_cast<double>(dt));
    refreshOverlay();
}

// --------------------------------------------------------------------------- toasts

CCNode* RunflowHud::buildToast(rf::Event const& ev, int slot) {
    auto p = pal();
    auto const& cfg = runtime().cfg();
    rf::Rgb accent = toastAccent(ev.kind);
    float const w = 306.0f;
    float const iconSize = 18.0f;
    float msgW = w - 64.0f;

    // estimate message height (2 lines max at this width, 3 for long achievement texts)
    size_t len = ev.message.size();
    int lines = len <= 54 ? 1 : (len <= 108 ? 2 : 3);
    float h = 22.0f + 16.0f + static_cast<float>(lines) * 14.5f + 4.0f;
    if (h < 56.0f) h = 56.0f;

    auto* node = CCNode::create();
    node->setContentSize({w, h});
    node->setAnchorPoint({0.0f, 0.0f});
    node->setScale(kToastBaseScale);

    bool effects = !cfg.b("lightweight-mode") && !cfg.b("reduce-effects");
    if (effects) {
        if (auto* sh = shadowFor({w, h}, 10)) {
            sh->setPosition({w * 0.5f, h * 0.5f - 2.0f});
            sh->setOpacity(static_cast<GLubyte>(p.light ? 46 : 110));
            node->addChild(sh, 0);
        }
    }
    rf::Rgb bgColor = p.light ? rf::Rgb{252, 253, 255} : rf::Rgb{22, 26, 38};
    if (auto* bg = roundRect({w, h}, bgColor, 250)) {
        bg->setPosition({w * 0.5f, h * 0.5f});
        node->addChild(bg, 1);
    }
    if (auto* bar = roundRect({4.0f, h - 14.0f}, accent, 255, true)) {
        bar->setPosition({9.0f, h * 0.5f});
        node->addChild(bar, 2);
    }
    // icon badge
    if (auto* badge = roundRect({30.0f, 30.0f}, mix(bgColor, accent, 0.22f), 255, true)) {
        badge->setPosition({38.0f, h * 0.5f});
        node->addChild(badge, 2);
    }
    std::string iconName = ev.icon.empty() ? toastIcon(ev.kind) : ev.icon;
    if (auto* ic = icon(iconName, 16.0f, accent, 255)) {
        ic->setPosition({38.0f, h * 0.5f});
        node->addChild(ic, 3);
    }
    if (auto* title = label(ev.title, 14.5f, p.text, true, 0.0f)) {
        title->setAnchorPoint({0.0f, 1.0f});
        title->setPosition({60.0f, h - 10.0f});
        node->addChild(title, 3);
    }
    if (auto* msg = label(ev.message, 11.8f, p.muted, false, msgW)) {
        msg->setAnchorPoint({0.0f, 1.0f});
        msg->setPosition({60.0f, h - 28.0f});
        node->addChild(msg, 3);
    }

    // placement
    auto winSize = CCDirector::get()->getWinSize();
    float m = 8.0f;
    float scaledH = h * kToastBaseScale;
    float scaledW = w * kToastBaseScale;
    auto const& pos = cfg.s("notification-position");
    float x = winSize.width - m;
    float y = winSize.height - m;
    bool fromRightSide = true;
    bool fromTop = true;
    if (pos == "top-left") {
        x = m;
        fromRightSide = false;
    } else if (pos == "top-center") {
        x = winSize.width * 0.5f;
        fromRightSide = false;
    } else if (pos == "bottom-left") {
        x = m;
        y = m;
        fromRightSide = false;
        fromTop = false;
    } else if (pos == "bottom-right") {
        x = winSize.width - m;
        y = m;
        fromTop = false;
    }
    node->setAnchorPoint({pos == "top-center" ? 0.5f : (fromRightSide ? 1.0f : 0.0f), fromTop ? 1.0f : 0.0f});
    float slotGap = 6.0f;
    float offset = static_cast<float>(slot) * (scaledH + slotGap);
    float finalX = x;
    float finalY = fromTop ? (y - offset) : (y + offset);
    (void)scaledW;

    bool animate = cfg.b("notification-animations") && cfg.animated();
    float inDur = animate ? std::max(cfg.animDuration(0.24f), 0.02f) : 0.0f;
    float outDur = animate ? std::max(cfg.animDuration(0.2f), 0.02f) : 0.0f;
    float hold = static_cast<float>(std::clamp(cfg.i("notification-duration"), 2, 8));
    float slide = fromRightSide ? 26.0f : -26.0f;

    if (animate) {
        node->setPosition({finalX + slide, finalY});
        node->setScale(kToastBaseScale * 0.94f);
        auto* in = CCSpawn::create(CCEaseOut::create(CCMoveTo::create(inDur, {finalX, finalY}), 2.0f),
                                   CCEaseBackOut::create(CCScaleTo::create(inDur, kToastBaseScale)), nullptr);
        auto* out = CCSpawn::create(CCEaseIn::create(CCMoveBy::create(outDur, {slide, 0.0f}), 2.0f),
                                    CCScaleTo::create(outDur, kToastBaseScale * 0.95f), nullptr);
        auto* seq = CCSequence::create(in, CCDelayTime::create(hold), out, CCCallFuncN::create(this, callfuncN_selector(RunflowHud::toastFinished)), nullptr);
        node->runAction(seq);
    } else {
        node->setPosition({finalX, finalY});
        float wait = hold + 0.6f;
        auto* seq = CCSequence::create(CCDelayTime::create(wait), CCCallFuncN::create(this, callfuncN_selector(RunflowHud::toastFinished)), nullptr);
        node->runAction(seq);
        (void)inDur;
        (void)outDur;
    }

    if (cfg.b("notification-sound")) {
        if (auto* fmod = FMODAudioEngine::get()) {
            fmod->playEffect("achievement_01.ogg", toastSpeed(ev.kind), 1.0f, 0.75f);
        }
    }
    return node;
}

void RunflowHud::toast(rf::Event const& ev) {
    if (!m_toasts || !runtime().initialized()) return;
    auto const& cfg = runtime().cfg();
    if (!cfg.b("notifications-enabled")) return;

    // Limit the number of visible toasts
    while (m_activeToasts.size() >= static_cast<size_t>(kMaxToasts)) {
        auto* oldest = m_activeToasts.front();
        m_activeToasts.erase(m_activeToasts.begin());
        if (oldest) {
            oldest->stopAllActions();
            oldest->removeFromParent();
        }
    }
    int slot = static_cast<int>(m_activeToasts.size());
    auto* node = buildToast(ev, slot);
    if (!node) return;
    m_toasts->addChild(node, slot);
    m_activeToasts.push_back(node);
}

void RunflowHud::toastFinished(CCNode* node) {
    if (!node) return;
    auto it = std::find(m_activeToasts.begin(), m_activeToasts.end(), node);
    if (it != m_activeToasts.end()) m_activeToasts.erase(it);
    node->removeFromParent();
}

} // namespace runflow::ui
