#include "Dashboard.hpp"

#include "Kit.hpp"
#include "Pages.hpp"
#include "../Runtime.hpp"
#include "../../core/Analytics.hpp"
#include "../../core/Format.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>

using namespace geode::prelude;

namespace runflow::ui {

namespace {

constexpr float kW = 1000.0f;
constexpr float kH = 620.0f;
constexpr float kSideW = 188.0f;
constexpr float kContentX = 188.0f;
constexpr int kNavTagBase = 0x52550100;

struct PageDef {
    char const* id;
    char const* title;
    char const* subtitle;
    char const* icon;
};

PageDef const kPages[] = {
    {"home", "Home", "Your RUNFLOW overview at a glance", "home"},
    {"statistics", "Statistics", "Progress, consistency and trouble spots", "stats"},
    {"activity", "Activity", "Sessions, achievements and milestones", "clock"},
    {"customize", "Customize", "Make RUNFLOW look and feel your way", "customize"},
    {"settings", "Settings", "Every option, searchable and explained", "gear"},
};

PageDef const* findPage(std::string const& id) {
    for (auto const& p : kPages) {
        if (id == p.id) return &p;
    }
    return nullptr;
}

class Dashboard;
Dashboard* g_open = nullptr;

class Dashboard : public geode::Popup {
public:
    static Dashboard* create(std::string const& page) {
        auto* ret = new Dashboard();
        if (ret->init(page)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    ~Dashboard() override {
        if (m_alive) *m_alive = false;
    }

    void onClose(CCObject* sender) override {
        if (m_alive) *m_alive = false;
        if (g_open == this) g_open = nullptr;
        Popup::onClose(sender);
    }

protected:
    struct NavRef {
        std::string id;
        cocos2d::extension::CCScale9Sprite* bg = nullptr;
        geode::Label* label = nullptr;
        CCSprite* icon = nullptr;
    };

    CCNode* m_root = nullptr;
    CCNode* m_pageRoot = nullptr;
    geode::Label* m_title = nullptr;
    geode::Label* m_subtitle = nullptr;
    std::vector<NavRef> m_nav;
    std::string m_pageId = "home";
    float m_fitScale = 0.5f;
    std::shared_ptr<bool> m_alive = std::make_shared<bool>(true);

    bool init(std::string const& page) {
        if (!Popup::init(100.0f, 100.0f, "GJ_square01.png")) return false;
        if (m_bgSprite) m_bgSprite->setVisible(false);
        if (m_closeBtn) m_closeBtn->setVisible(false);
        if (m_title) m_title->setVisible(false);
        if (m_buttonMenu) m_buttonMenu->setVisible(false);

        auto winSize = CCDirector::get()->getWinSize();
        if (auto* dim = CCLayerColor::create({5, 7, 12, 120})) {
            dim->setContentSize(winSize);
            this->addChild(dim, 2);
        }

        m_root = CCNode::create();
        m_root->setContentSize({kW, kH});
        m_root->setAnchorPoint({0.5f, 0.5f});
        m_root->setPosition({winSize.width * 0.5f, winSize.height * 0.5f});
        this->addChild(m_root, 10);

        buildShell();
        openPage(page.empty() ? "home" : page, false);

        auto const& cfg = runtime().cfg();
        applyScale();
        if (cfg.b("panel-transitions") && cfg.animated()) {
            float dur = cfg.animDuration(0.26f);
            if (dur > 0.001f) {
                m_root->setScale(m_fitScale * 0.95f);
                m_root->runAction(CCEaseBackOut::create(CCScaleTo::create(dur, m_fitScale)));
            }
        }
        return true;
    }

    void applyScale() {
        auto winSize = CCDirector::get()->getWinSize();
        float fit = std::min(winSize.width * 0.95f / kW, winSize.height * 0.95f / kH);
        int uiScale = std::clamp(runtime().cfg().i("ui-scale"), 70, 130);
        m_fitScale = fit * static_cast<float>(uiScale) / 100.0f;
        if (m_root) m_root->setScale(m_fitScale);
    }

    void buildShell() {
        if (!m_root) return;
        m_root->removeAllChildrenWithCleanup(true);
        m_nav.clear();
        m_pageRoot = nullptr;
        m_title = nullptr;
        m_subtitle = nullptr;

        auto p = pal();
        auto const& cfg = runtime().cfg();
        bool effects = !cfg.b("lightweight-mode") && !cfg.b("reduce-effects");
        auto const& bgStyle = cfg.s("background-style");

        if (effects || true) {
            if (auto* sh = shadowFor({kW, kH}, 22)) {
                sh->setPosition({kW * 0.5f, kH * 0.5f - 7.0f});
                sh->setOpacity(static_cast<GLubyte>(p.light ? 80 : 150));
                m_root->addChild(sh, -2);
            }
        }
        if (bgStyle == "glass") {
            if (auto* border = roundRect({kW, kH}, p.border, p.light ? 220 : 200)) {
                border->setPosition({kW * 0.5f, kH * 0.5f});
                m_root->addChild(border, -1);
            }
            if (auto* panel = roundRect({kW - 2.0f, kH - 2.0f}, p.panel, surfaceAlpha(1.0f))) {
                panel->setPosition({kW * 0.5f, kH * 0.5f});
                m_root->addChild(panel, 0);
            }
        } else {
            if (auto* panel = roundRect({kW, kH}, p.panel, surfaceAlpha(1.0f))) {
                panel->setPosition({kW * 0.5f, kH * 0.5f});
                m_root->addChild(panel, 0);
            }
        }

        if (bgStyle == "gradient" && effects) {
            if (auto* glow = glowSprite({kW * 0.95f, kH * 0.95f}, mix(p.accent, p.bgTop, 0.5f), p.light ? 74 : 58)) {
                glow->setPosition({kW - kW * 0.95f * 0.5f, kH - kH * 0.95f * 0.5f - 4.0f});
                m_root->addChild(glow, 1);
            }
            if (auto* glow2 = glowSprite({kW * 0.6f, kH * 0.7f}, p.accent2, p.light ? 36 : 30)) {
                glow2->setPosition({kW * 0.3f, kH * 0.3f});
                m_root->addChild(glow2, 1);
            }
        }

        // sidebar
        if (auto* side = roundRect({kSideW, kH}, p.panelAlt, surfaceAlpha(1.0f))) {
            side->setPosition({kSideW * 0.5f, kH * 0.5f});
            m_root->addChild(side, 2);
        }
        if (auto* line = roundRect({1.0f, kH - 24.0f}, p.border, p.light ? 200 : 150, true)) {
            line->setPosition({kSideW, kH * 0.5f});
            m_root->addChild(line, 3);
        }

        // brand
        if (auto* logo = roundRect({36.0f, 36.0f}, p.accent, 255)) {
            logo->setPosition({36.0f, kH - 46.0f});
            m_root->addChild(logo, 4);
        }
        if (auto* li = icon("bolt", 19.0f, p.onAccent, 255)) {
            li->setPosition({36.0f, kH - 46.0f});
            m_root->addChild(li, 5);
        }
        if (auto* brand = label("RUNFLOW", 19.0f, p.text, true, 0.0f)) {
            brand->setAnchorPoint({0.0f, 0.5f});
            brand->setPosition({62.0f, kH - 40.0f});
            m_root->addChild(brand, 4);
        }
        if (auto* sub = label("Gameplay companion", 11.0f, p.muted, false, 0.0f)) {
            sub->setAnchorPoint({0.0f, 0.5f});
            sub->setPosition({62.0f, kH - 57.0f});
            m_root->addChild(sub, 4);
        }

        // navigation
        float navY = kH - 106.0f;
        float navH = 42.0f;
        float navX = 12.0f;
        float navW = kSideW - 24.0f;
        for (size_t i = 0; i < std::size(kPages); ++i) {
            auto const& def = kPages[i];
            auto* bg = roundRect({navW, navH}, p.accent, 0, true);
            if (bg) {
                bg->setPosition({navX + navW * 0.5f, navY - navH * 0.5f});
                m_root->addChild(bg, 4);
            }
            auto* ic = icon(def.icon, 17.0f, p.muted, 255);
            if (ic) {
                ic->setPosition({navX + 22.0f, navY - navH * 0.5f});
                m_root->addChild(ic, 5);
            }
            auto* lbl = label(def.title, 15.0f, p.muted, false, 0.0f);
            if (lbl) {
                lbl->setAnchorPoint({0.0f, 0.5f});
                lbl->setPosition({navX + 42.0f, navY - navH * 0.5f});
                m_root->addChild(lbl, 5);
            }
            NavRef ref;
            ref.id = def.id;
            ref.bg = bg;
            ref.label = lbl;
            ref.icon = ic;
            m_nav.push_back(ref);

            std::string pageId = def.id;
            auto* menu = CCMenu::create();
            menu->setPosition({0.0f, 0.0f});
            m_root->addChild(menu, 6);
            auto* hitNode = CCNode::create();
            hitNode->setContentSize({navW, navH});
            hitNode->setAnchorPoint({0.5f, 0.5f});
            auto* hit = CCMenuItemExt::createSpriteExtra(hitNode, [this, pageId](CCMenuItemSpriteExtra*) {
                this->openPage(pageId, true);
            });
            hit->setContentSize({navW, navH});
            hit->setAnchorPoint({0.5f, 0.5f});
            hit->setPosition({navX + navW * 0.5f, navY - navH * 0.5f});
            hit->updateSprite();
#if defined(GEODE_IS_WINDOWS) || defined(GEODE_IS_MACOS) || defined(GEODE_IS_ANDROID)
            hit->useAnimationType(MenuAnimationType::Scale);
#endif
            menu->addChild(hit);

            navY -= navH + 5.0f;
        }

        // sidebar footer
        if (auto* line = divider({kSideW - 28.0f, 1.0f})) {
            line->setPosition({14.0f, 66.0f});
            m_root->addChild(line, 4);
        }
        auto& store = runtime().store();
        auto p2 = pal();
        if (auto* today = label("Today", 10.5f, p2.faint, true, 0.0f)) {
            today->setAnchorPoint({0.0f, 0.5f});
            today->setPosition({20.0f, 50.0f});
            m_root->addChild(today, 4);
        }
        auto ts = rf::todaySummary(store.profile, nowMs());
        std::string todayLine = rf::fmt::number(ts.attempts) + " attempts | " + rf::fmt::duration(ts.seconds);
        if (auto* tl = label(todayLine, 11.0f, p2.muted, false, kSideW - 36.0f)) {
            tl->setAnchorPoint({0.0f, 0.5f});
            tl->setPosition({20.0f, 34.0f});
            m_root->addChild(tl, 4);
        }
        std::string ver = "RUNFLOW " + fmt::format("{}", Mod::get()->getVersion());
        if (auto* vl = label(ver, 10.0f, p2.faint, false, kSideW - 36.0f)) {
            vl->setAnchorPoint({0.0f, 0.5f});
            vl->setPosition({20.0f, 16.0f});
            m_root->addChild(vl, 4);
        }

        // header
        m_title = label("", 27.0f, p.text, true, 0.0f);
        if (m_title) {
            m_title->setAnchorPoint({0.0f, 0.5f});
            m_title->setPosition({kContentX + 28.0f, kH - 42.0f});
            m_root->addChild(m_title, 5);
        }
        m_subtitle = label("", 13.0f, p.muted, false, kW - kContentX - 140.0f);
        if (m_subtitle) {
            m_subtitle->setAnchorPoint({0.0f, 0.5f});
            m_subtitle->setPosition({kContentX + 28.0f, kH - 67.0f});
            m_root->addChild(m_subtitle, 5);
        }

        // page area
        m_pageRoot = CCNode::create();
        m_pageRoot->setContentSize({kPageW, kPageH});
        m_pageRoot->setAnchorPoint({0.0f, 0.0f});
        m_pageRoot->setPosition({kContentX, 0.0f});
        m_root->addChild(m_pageRoot, 5);

        // close button
        auto* closeMenu = CCMenu::create();
        closeMenu->setPosition({kW - 32.0f, kH - 32.0f});
        m_root->addChild(closeMenu, 30);
        iconButton(closeMenu, "close", 28.0f, [this]() { this->onClose(nullptr); });

        updateNav();
    }

    void updateNav() {
        auto p = pal();
        for (auto& ref : m_nav) {
            bool active = ref.id == m_pageId;
            if (ref.bg) {
                ref.bg->setColor(c3(p.accent));
                ref.bg->setOpacity(static_cast<GLubyte>(active ? (p.light ? 38 : 46) : 0));
            }
            if (ref.label) {
                ref.label->setColor(c3(active ? p.accent : p.muted));
                ref.label->setFont(active ? "rf_head.fnt"_spr : "rf_body.fnt"_spr);
            }
            if (ref.icon) {
                ref.icon->setColor(c3(active ? p.accent : p.muted));
            }
        }
    }

    void openPage(std::string const& page, bool animate) {
        auto const* def = findPage(page);
        if (!def) def = findPage("home");
        if (!def || !m_pageRoot) return;
        m_pageId = def->id;
        if (m_title) m_title->setText(def->title);
        if (m_subtitle) m_subtitle->setText(def->subtitle);
        updateNav();

        m_pageRoot->removeAllChildrenWithCleanup(true);
        auto* content = CCNode::create();
        content->setContentSize({kPageW, kPageH});
        content->setAnchorPoint({0.0f, 0.0f});
        content->setPosition({0.0f, 0.0f});
        m_pageRoot->addChild(content, 1);

        PageHost host;
        host.openPage = [this](std::string const& p) { this->openPage(p, true); };
        host.rebuild = [this]() { this->rebuild(); };
        host.refresh = [this]() { this->openPage(m_pageId, false); };
        host.alive = m_alive;

        if (m_pageId == "home") buildHomePage(content, host);
        else if (m_pageId == "statistics") buildStatsPage(content, host);
        else if (m_pageId == "activity") buildActivityPage(content, host);
        else if (m_pageId == "customize") buildCustomizePage(content, host);
        else buildSettingsPage(content, host);

        if (animate) {
            auto const& cfg = runtime().cfg();
            if (cfg.b("menu-transitions") && cfg.animated()) animateIn(content, true);
        }
    }

    void rebuild() {
        if (!m_root) return;
        applyScale();
        buildShell();
        openPage(m_pageId, false);
    }
};

} // namespace

void defer(std::function<void()> fn) {
    if (!fn) return;
    geode::queueInMainThread([fn = std::move(fn)]() mutable {
        if (fn) fn();
    });
}

void deferRebuild(PageHost const& host) {
    auto alive = host.alive;
    auto rebuild = host.rebuild;
    defer([alive, rebuild]() {
        if (alive.expired() || !*alive.lock()) return;
        if (rebuild) rebuild();
    });
}

void deferRefresh(PageHost const& host) {
    auto alive = host.alive;
    auto refresh = host.refresh;
    defer([alive, refresh]() {
        if (alive.expired() || !*alive.lock()) return;
        if (refresh) refresh();
    });
}

void settingChanged(PageHost const& host, bool visual) {
    runtime().onSettingsChanged();
    if (visual) deferRebuild(host);
}

void openDashboard(std::string const& page) {
    auto& rt = runtime();
    if (!rt.initialized()) return;
    rt.reloadConfig();
    if (!rt.cfg().isEnabled()) {
        Notification::create("RUNFLOW is disabled in its settings", NotificationIcon::Info, 2.5f)->show();
        return;
    }
    if (g_open) return;
    if (auto* d = Dashboard::create(page)) {
        g_open = d;
        d->show();
        if (rt.cfg().b("debug-info")) {
            log::info("RUNFLOW self-check: dashboard opened (page: {})", page);
        }
    }
}

CCMenuItemSpriteExtra* makeSmallGameButton(std::string const& text, std::function<void()> onClick) {
    CCSize size = {92.0f, 26.0f};
    auto* container = CCNode::create();
    container->setContentSize(size);
    container->setAnchorPoint({0.5f, 0.5f});
    auto p = pal();
    if (auto* bg = roundRect(size, p.light ? rf::Rgb{248, 250, 254} : rf::Rgb{18, 22, 34}, 240, true)) {
        bg->setPosition({size.width * 0.5f, size.height * 0.5f});
        container->addChild(bg, 0);
    }
    if (auto* accent = roundRect({3.0f, size.height - 10.0f}, p.accent, 255, true)) {
        accent->setPosition({7.0f, size.height * 0.5f});
        container->addChild(accent, 1);
    }
    if (auto* l = label(text, 11.0f, p.text, true, 0.0f)) {
        l->setAnchorPoint({0.5f, 0.5f});
        l->setPosition({size.width * 0.5f + 3.0f, size.height * 0.5f});
        container->addChild(l, 2);
    }
    return CCMenuItemExt::createSpriteExtra(container, [onClick = std::move(onClick)](CCMenuItemSpriteExtra*) {
        if (onClick) onClick();
    });
}

} // namespace runflow::ui
