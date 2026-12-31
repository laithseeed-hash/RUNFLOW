#include "Kit.hpp"

#include "../Runtime.hpp"
#include "../../core/Format.hpp"

#include <cmath>

using namespace geode::prelude;

namespace runflow::ui {

std::string resPath(std::string const& file) {
    return std::string(kModId) + "/" + file;
}

int64_t nowMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}

rf::Palette pal() {
    return runtime().palette();
}

ccColor3B c3(rf::Rgb rgb) {
    return {static_cast<GLubyte>(std::clamp(rgb.r, 0, 255)), static_cast<GLubyte>(std::clamp(rgb.g, 0, 255)),
            static_cast<GLubyte>(std::clamp(rgb.b, 0, 255))};
}

ccColor4B c4(rf::Rgb rgb, int alpha) {
    return {static_cast<GLubyte>(std::clamp(rgb.r, 0, 255)), static_cast<GLubyte>(std::clamp(rgb.g, 0, 255)),
            static_cast<GLubyte>(std::clamp(rgb.b, 0, 255)), static_cast<GLubyte>(std::clamp(alpha, 0, 255))};
}

rf::Rgb mix(rf::Rgb a, rf::Rgb b, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return {static_cast<int>(std::lround(a.r + (b.r - a.r) * t)), static_cast<int>(std::lround(a.g + (b.g - a.g) * t)),
            static_cast<int>(std::lround(a.b + (b.b - a.b) * t))};
}

rf::Rgb lighten(rf::Rgb c, float t) {
    return mix(c, {255, 255, 255}, t);
}

rf::Rgb darken(rf::Rgb c, float t) {
    return mix(c, {0, 0, 0}, t);
}

namespace {

struct CornerStyle {
    char const* file;
    float cap;
};

CornerStyle cornerStyle(bool smallEl) {
    if (smallEl) return {"rf_round_sharp.png", 9.0f};
    auto const& key = runtime().cfg().cornerKey();
    if (key == "sharp") return {"rf_round_sharp.png", 9.0f};
    if (key == "soft") return {"rf_round_soft.png", 27.0f};
    return {"rf_round_med.png", 18.0f};
}

} // namespace

cocos2d::extension::CCScale9Sprite* roundRect(CCSize size, rf::Rgb color, int alpha, bool smallEl) {
    if (size.width < 2.0f) size.width = 2.0f;
    if (size.height < 2.0f) size.height = 2.0f;
    if (std::min(size.width, size.height) < 34.0f) smallEl = true;
    auto st = cornerStyle(smallEl);
    auto* spr = cocos2d::extension::CCScale9Sprite::create(
        resPath(st.file).c_str(), CCRectMake(0, 0, 96, 96),
        CCRectMake(st.cap, st.cap, 96.0f - 2.0f * st.cap, 96.0f - 2.0f * st.cap));
    if (!spr) {
        spr = cocos2d::extension::CCScale9Sprite::create("GJ_square01.png");
    }
    if (spr) {
        spr->setContentSize(size);
        spr->setColor(c3(color));
        spr->setOpacity(static_cast<GLubyte>(std::clamp(alpha, 0, 255)));
        spr->setAnchorPoint({0.5f, 0.5f});
    }
    return spr;
}

int surfaceAlpha(float alpha) {
    float opacity = static_cast<float>(std::clamp(runtime().cfg().i("panel-opacity"), 30, 100)) / 100.0f;
    if (runtime().cfg().s("background-style") == "glass") opacity *= 0.82f;
    return static_cast<int>(std::clamp(255.0f * alpha * opacity, 0.0f, 255.0f));
}

cocos2d::extension::CCScale9Sprite* shadowFor(CCSize size, int spread) {
    auto* s = cocos2d::extension::CCScale9Sprite::create(
        resPath("rf_shadow.png").c_str(), CCRectMake(0, 0, 128, 128), CCRectMake(40, 40, 48, 48));
    if (!s) return nullptr;
    s->setContentSize({size.width + spread * 2.0f, size.height + spread * 2.0f});
    s->setColor({0, 0, 0});
    s->setOpacity(static_cast<GLubyte>(pal().light ? 58 : 120));
    s->setAnchorPoint({0.5f, 0.5f});
    return s;
}

geode::Label* label(std::string const& text, float pxSize, rf::Rgb color, bool heading, float maxWidth) {
    auto* l = Label::create(text, heading ? "rf_head.fnt"_spr : "rf_body.fnt"_spr);
    float scale = pxSize * pxMul() / kFontPx;
    if (!l) {
        l = Label::create(text, heading ? "bigFont.fnt" : "chatFont.fnt");
        if (!l) return nullptr;
        float base = heading ? 26.0f : 30.0f;
        l->setScale(pxSize * pxMul() / base);
    } else {
        l->registerFont("bigFont.fnt");
        l->registerFont("chatFont.fnt");
        l->setScale(scale);
    }
    l->setColor(c3(color));
    if (maxWidth > 0.0f) {
        float s = l->getScale();
        l->setMaxWidth(s > 0.0f ? maxWidth / s : maxWidth);
        l->setAlignment(Label::Alignment::Left);
    }
    return l;
}

CCNode* divider(CCSize size) {
    auto* d = roundRect(size, pal().border, 160, true);
    if (d) d->setAnchorPoint({0.0f, 0.5f});
    return d;
}

CCSprite* icon(std::string const& name, float sizePx, rf::Rgb color, int alpha) {
    if (name.empty()) return nullptr;
    auto* spr = CCSprite::create(resPath("icons/rf_" + name + ".png").c_str());
    if (!spr) return nullptr;
    spr->setScale(sizePx / 64.0f);
    spr->setColor(c3(color));
    spr->setOpacity(static_cast<GLubyte>(std::clamp(alpha, 0, 255)));
    return spr;
}

CCSprite* iconAccent(std::string const& name, float sizePx) {
    auto p = pal();
    auto const& style = runtime().cfg().s("icon-style");
    if (style == "mono") return icon(name, sizePx, p.text, 230);
    if (style == "soft") return icon(name, sizePx, mix(p.muted, p.accent, 0.35f), 200);
    return icon(name, sizePx, p.accent, 255);
}

CCMenuItemSpriteExtra* button(CCMenu* menu, std::string const& text, Btn style, CCSize size, std::function<void()> onClick,
                              std::string iconName, float fontSize) {
    auto p = pal();
    auto* container = CCNode::create();
    container->setContentSize(size);
    container->setAnchorPoint({0.5f, 0.5f});

    rf::Rgb bgColor = p.card;
    int bgAlpha = 255;
    rf::Rgb fgColor = p.text;
    bool heading = false;
    switch (style) {
        case Btn::Primary:
            bgColor = p.accent;
            fgColor = p.onAccent;
            heading = true;
            break;
        case Btn::Secondary:
            bgColor = p.light ? rf::Rgb{228, 234, 246} : rf::Rgb{38, 44, 64};
            fgColor = p.text;
            break;
        case Btn::Ghost:
            bgColor = p.light ? rf::Rgb{255, 255, 255} : rf::Rgb{30, 35, 50};
            fgColor = p.text;
            break;
        case Btn::Danger:
            bgColor = p.bad;
            fgColor = {255, 255, 255};
            heading = true;
            bgAlpha = 240;
            break;
    }
    if (style == Btn::Ghost) {
        auto* border = roundRect(size, p.border, p.light ? 170 : 200, true);
        if (border) {
            border->setPosition({size.width * 0.5f, size.height * 0.5f});
            container->addChild(border, 0);
        }
        auto* inner = roundRect({size.width - 2.0f, size.height - 2.0f}, bgColor, 255, true);
        if (inner) {
            inner->setPosition({size.width * 0.5f, size.height * 0.5f});
            container->addChild(inner, 1);
        }
    } else {
        auto* bg = roundRect(size, bgColor, bgAlpha, true);
        if (bg) {
            bg->setPosition({size.width * 0.5f, size.height * 0.5f});
            container->addChild(bg, 0);
        }
    }

    float iconSize = std::min(size.height - 8.0f, 16.0f);
    float textOffset = 0.0f;
    if (!iconName.empty()) {
        auto* ic = icon(iconName, iconSize, fgColor, 255);
        if (ic) {
            ic->setPosition({12.0f + iconSize * 0.5f, size.height * 0.5f});
            container->addChild(ic, 2);
            textOffset = iconSize * 0.5f;
        }
    }
    if (!text.empty()) {
        auto* l = label(text, fontSize, fgColor, heading, 0.0f);
        if (l) {
            l->setAnchorPoint({0.5f, 0.5f});
            l->setPosition({size.width * 0.5f + textOffset, size.height * 0.5f});
            container->addChild(l, 2);
        }
    }

    auto* item = CCMenuItemExt::createSpriteExtra(container, [onClick = std::move(onClick)](CCMenuItemSpriteExtra*) {
        if (onClick) onClick();
    });
#if defined(GEODE_IS_WINDOWS) || defined(GEODE_IS_MACOS)
    if (item) item->useAnimationType(runtime().cfg().b("hover-effects") ? MenuAnimationType::Scale : MenuAnimationType::Move);
#endif
    if (menu) menu->addChild(item);
    return item;
}

CCMenuItemSpriteExtra* iconButton(CCMenu* menu, std::string const& iconName, float sizePx, std::function<void()> onClick,
                                  bool danger) {
    auto p = pal();
    CCSize size = {sizePx, sizePx};
    auto* container = CCNode::create();
    container->setContentSize(size);
    container->setAnchorPoint({0.5f, 0.5f});
    auto* bg = roundRect(size, danger ? p.bad : (p.light ? rf::Rgb{232, 237, 247} : rf::Rgb{34, 40, 58}), danger ? 235 : 255, true);
    if (bg) {
        bg->setPosition({sizePx * 0.5f, sizePx * 0.5f});
        container->addChild(bg, 0);
    }
    auto* ic = icon(iconName, sizePx * 0.42f, danger ? rf::Rgb{255, 255, 255} : p.muted, 255);
    if (ic) {
        ic->setPosition({sizePx * 0.5f, sizePx * 0.5f});
        container->addChild(ic, 1);
    }
    auto* item = CCMenuItemExt::createSpriteExtra(container, [onClick = std::move(onClick)](CCMenuItemSpriteExtra*) {
        if (onClick) onClick();
    });
#if defined(GEODE_IS_WINDOWS) || defined(GEODE_IS_MACOS)
    if (item) item->useAnimationType(runtime().cfg().b("hover-effects") ? MenuAnimationType::Scale : MenuAnimationType::Move);
#endif
    if (menu) menu->addChild(item);
    return item;
}

CCMenuItemSpriteExtra* toggleSwitch(CCMenu* menu, bool initial, std::function<void(bool)> onChange) {
    auto p = pal();
    CCSize size = {46.0f, 26.0f};
    auto* container = CCNode::create();
    container->setContentSize(size);
    container->setAnchorPoint({0.5f, 0.5f});

    auto* bg = roundRect(size, p.accent, 255, true);
    if (bg) {
        bg->setPosition({size.width * 0.5f, size.height * 0.5f});
        container->addChild(bg, 0);
    }
    auto* knob = roundRect({20.0f, 18.0f}, {255, 255, 255}, 255, true);
    if (knob) container->addChild(knob, 1);

    auto state = std::make_shared<bool>(initial);
    auto apply = [bg, knob, state, p, size]() {
        bool on = *state;
        if (bg) bg->setColor(c3(on ? p.accent : (p.light ? rf::Rgb{204, 212, 228} : rf::Rgb{52, 60, 82})));
        if (knob) {
            knob->setPosition({on ? size.width - 14.0f : 14.0f, size.height * 0.5f});
            knob->setColor(c3(on ? rf::Rgb{255, 255, 255} : (p.light ? rf::Rgb{255, 255, 255} : rf::Rgb{186, 194, 214})));
        }
    };
    apply();

    auto* item = CCMenuItemExt::createSpriteExtra(
        container, [state, apply, onChange = std::move(onChange)](CCMenuItemSpriteExtra*) {
            *state = !*state;
            apply();
            if (onChange) onChange(*state);
        });
#if defined(GEODE_IS_WINDOWS) || defined(GEODE_IS_MACOS)
    if (item) item->useAnimationType(runtime().cfg().b("hover-effects") ? MenuAnimationType::Scale : MenuAnimationType::Move);
#endif
    if (menu) menu->addChild(item);
    return item;
}

CCMenuItemSpriteExtra* chipCycler(CCMenu* menu, std::vector<std::string> options, std::string current,
                                  std::function<void(std::string)> onChange, float width, float height) {
    auto p = pal();
    auto* container = CCNode::create();
    container->setContentSize({width, height});
    container->setAnchorPoint({0.5f, 0.5f});
    auto* bg = roundRect({width, height}, p.light ? rf::Rgb{228, 234, 246} : rf::Rgb{34, 40, 58}, 255, true);
    if (bg) {
        bg->setPosition({width * 0.5f, height * 0.5f});
        container->addChild(bg, 0);
    }
    auto makeArrow = [&](bool right) {
        auto* a = icon("down", 8.0f, p.muted, 230);
        if (a) {
            a->setRotation(right ? -90.0f : 90.0f);
            a->setPosition({right ? width - 11.0f : 11.0f, height * 0.5f});
            container->addChild(a, 2);
        }
    };
    makeArrow(false);
    makeArrow(true);

    auto state = std::make_shared<int>(0);
    for (size_t k = 0; k < options.size(); ++k) {
        if (options[k] == current) *state = static_cast<int>(k);
    }
    auto pretty = [](std::string txt) {
        if (!txt.empty() && txt[0] >= 'a' && txt[0] <= 'z') txt[0] = static_cast<char>(txt[0] - 'a' + 'A');
        for (auto& ch : txt) {
            if (ch == '-') ch = ' ';
        }
        return txt;
    };
    geode::Label* valueLabel = label(options.empty() ? "-" : pretty(options[static_cast<size_t>(*state)]), 14.0f, p.text, false,
                                     width - 30.0f);
    if (valueLabel) {
        valueLabel->setAnchorPoint({0.5f, 0.5f});
        valueLabel->setPosition({width * 0.5f, height * 0.5f});
        valueLabel->setAlignment(Label::Alignment::Center);
        container->addChild(valueLabel, 1);
    }
    auto* item = CCMenuItemExt::createSpriteExtra(
        container, [options, state, valueLabel, pretty, onChange = std::move(onChange)](CCMenuItemSpriteExtra*) {
            if (options.empty()) return;
            *state = (*state + 1) % static_cast<int>(options.size());
            if (valueLabel) valueLabel->setText(pretty(options[static_cast<size_t>(*state)]));
            if (onChange) onChange(options[static_cast<size_t>(*state)]);
        });
#if defined(GEODE_IS_WINDOWS) || defined(GEODE_IS_MACOS)
    if (item) item->useAnimationType(runtime().cfg().b("hover-effects") ? MenuAnimationType::Scale : MenuAnimationType::Move);
#endif
    if (menu) menu->addChild(item);
    return item;
}

geode::SliderNode* slider(CCNode* parent, float width, int value, int minV, int maxV, int step, std::function<void(int)> onChange,
                          std::function<void(int)> onRelease) {
    auto p = pal();
    auto snap = [step](float v) {
        int iv = static_cast<int>(std::lround(v));
        if (step > 0) iv = static_cast<int>(std::lround(static_cast<float>(iv) / step)) * step;
        return iv;
    };
    auto* s = SliderNode::create([onChange = std::move(onChange), snap](SliderNode*, float v) {
        if (onChange) onChange(snap(v));
    });
    if (!s) return nullptr;
    if (onRelease) {
        s->setReleaseCallback([onRelease = std::move(onRelease), snap](SliderNode*, float v) { onRelease(snap(v)); });
    }
    s->setContentSize({width, 22.0f});
    s->setMin(static_cast<float>(minV));
    s->setMax(static_cast<float>(maxV));
    s->setSnapStep(step > 0 ? static_cast<float>(step) : 1.0f);
    s->setValue(static_cast<float>(value));
    if (auto* bar = s->getBar()) bar->setColor(c3(p.accent));
    if (auto* thumb = s->getThumb()) thumb->setColor(c3(p.accent));
    if (parent) parent->addChild(s, 6);
    return s;
}

geode::ScrollLayer* scrollArea(CCNode* parent, CCSize size) {
    auto* s = ScrollLayer::create(size, true, true);
    if (!s) return nullptr;
    s->setAnchorPoint({0.5f, 0.5f});
    if (parent) parent->addChild(s, 5);
    return s;
}

void finishScroll(geode::ScrollLayer* scroll, CCSize viewSize, float contentHeight) {
    if (!scroll || !scroll->m_contentLayer) return;
    contentHeight = std::max(contentHeight, 1.0f);
    scroll->m_contentLayer->setContentSize({viewSize.width, contentHeight});
    scroll->scrollToTop();
    // keep mouse wheel and touch clipping disabled when everything fits
    if (contentHeight <= viewSize.height + 1.0f) {
        scroll->m_contentLayer->setPositionY(viewSize.height - contentHeight);
    }
}

CCNode* card(CCSize size, bool highlight, bool withShadow) {
    auto p = pal();
    auto* node = CCNode::create();
    node->setContentSize(size);
    node->setAnchorPoint({0.0f, 0.0f});
    auto const& cfg = runtime().cfg();
    bool effects = !cfg.b("lightweight-mode") && !cfg.b("reduce-effects");
    if (withShadow && effects && std::min(size.width, size.height) >= 64.0f) {
        if (auto* sh = shadowFor(size, 10)) {
            sh->setPosition({size.width * 0.5f, size.height * 0.5f - 3.0f});
            node->addChild(sh, -1);
        }
    }
    rf::Rgb color = p.card;
    if (highlight) color = mix(p.card, p.accent, p.light ? 0.10f : 0.12f);
    int alpha = surfaceAlpha(0.96f);
    auto* bg = roundRect(size, color, alpha);
    if (bg) {
        bg->setPosition({size.width * 0.5f, size.height * 0.5f});
        node->addChild(bg, 0);
    }
    return node;
}

CCNode* emptyState(std::string const& iconName, std::string const& title, std::string const& hint, CCSize box) {
    auto p = pal();
    auto* node = CCNode::create();
    node->setContentSize(box);
    node->setAnchorPoint({0.0f, 0.0f});
    float cx = box.width * 0.5f;
    float cy = box.height * 0.5f;
    if (auto* ic = icon(iconName, 34.0f, p.faint, 220)) {
        ic->setPosition({cx, cy + 26.0f});
        node->addChild(ic, 1);
    }
    if (auto* t = label(title, 18.0f, p.text, true, box.width - 40.0f)) {
        t->setAnchorPoint({0.5f, 0.5f});
        t->setAlignment(Label::Alignment::Center);
        t->setPosition({cx, cy - 6.0f});
        node->addChild(t, 1);
    }
    if (auto* h = label(hint, 13.5f, p.muted, false, box.width - 50.0f)) {
        h->setAnchorPoint({0.5f, 0.5f});
        h->setAlignment(Label::Alignment::Center);
        h->setPosition({cx, cy - 30.0f});
        node->addChild(h, 1);
    }
    return node;
}

void animateIn(CCNode* node, bool fromRight) {
    if (!node) return;
    auto const& cfg = runtime().cfg();
    if (!cfg.b("panel-transitions") || !cfg.animated()) return;
    float dur = cfg.animDuration(0.22f);
    if (dur <= 0.001f) return;
    CCPoint pos = node->getPosition();
    if (fromRight) {
        node->setPosition({pos.x + 22.0f, pos.y});
        node->runAction(cocos2d::CCEaseOut::create(cocos2d::CCMoveTo::create(dur, pos), 2.0f));
    } else {
        node->setScale(0.975f);
        node->runAction(cocos2d::CCEaseBackOut::create(cocos2d::CCScaleTo::create(dur, 1.0f)));
    }
}

CCNode* glowSprite(CCSize size, rf::Rgb color, int alpha) {
    auto* n = CCNode::create();
    n->setContentSize(size);
    n->setAnchorPoint({0.0f, 0.0f});
    auto* spr = CCSprite::create(resPath("rf_glow.png").c_str());
    if (!spr) return n;
    spr->setScaleX(size.width / 256.0f);
    spr->setScaleY(size.height / 256.0f);
    spr->setColor(c3(color));
    spr->setOpacity(static_cast<GLubyte>(std::clamp(alpha, 0, 255)));
    spr->setPosition({size.width * 0.5f, size.height * 0.5f});
    n->addChild(spr, 0);
    return n;
}

float pxMul() {
    if (runtime().initialized()) return runtime().cfg().textMul();
    return 1.0f;
}

float density() {
    if (runtime().initialized() && runtime().cfg().b("compact-mode")) return 0.86f;
    return 1.0f;
}

} // namespace runflow::ui
