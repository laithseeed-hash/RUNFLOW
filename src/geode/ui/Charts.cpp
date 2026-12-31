#include "Charts.hpp"
#include "../Runtime.hpp"

#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace runflow::ui {

namespace {

constexpr float kPi = 3.14159265358979323846f;

} // namespace

CCNode* progressChart(std::vector<int> const& values, CCSize size, bool area, int maxValue) {
    auto p = pal();
    auto* node = CCNode::create();
    node->setContentSize(size);
    node->setAnchorPoint({0.0f, 0.0f});
    if (maxValue <= 0) maxValue = 100;

    float pad = 4.0f;
    float plotH = std::max(4.0f, size.height - pad * 2.0f);

    for (int g = 0; g <= 4; ++g) {
        float y = pad + plotH * static_cast<float>(g) / 4.0f;
        if (auto* line = roundRect({size.width, 1.0f}, p.border, p.light ? 150 : 120, true)) {
            line->setPosition({size.width * 0.5f, y});
            node->addChild(line, 0);
        }
    }

    int n = static_cast<int>(values.size());
    if (n == 0) return node;

    auto xAt = [&](int i) {
        if (n == 1) return size.width * 0.5f;
        return size.width * static_cast<float>(i) / static_cast<float>(n - 1);
    };
    auto yAt = [&](int v) {
        int c = std::clamp(v, 0, maxValue);
        return pad + plotH * static_cast<float>(c) / static_cast<float>(maxValue);
    };

    bool lightweight = runtime().cfg().b("lightweight-mode");

    if (area) {
        float bw = std::clamp(size.width / static_cast<float>(std::max(1, n)) * 0.6f, 2.0f, 16.0f);
        int step = 1;
        if (lightweight && n > 60) step = n / 60;
        for (int i = 0; i < n; i += step) {
            float h = yAt(values[static_cast<size_t>(i)]) - pad;
            if (h < 1.0f) continue;
            if (auto* bar = roundRect({bw, h}, p.accent, p.light ? 56 : 44, true)) {
                bar->setPosition({xAt(i), pad + h * 0.5f});
                node->addChild(bar, 1);
            }
        }
    }

    if (n >= 2) {
        int step = 1;
        if (lightweight && n > 80) step = n / 80;
        for (int i = step; i < n; i += step) {
            CCPoint a{xAt(i - step), yAt(values[static_cast<size_t>(i - step)])};
            CCPoint b{xAt(i), yAt(values[static_cast<size_t>(i)])};
            float dx = b.x - a.x;
            float dy = b.y - a.y;
            float len = std::sqrt(dx * dx + dy * dy);
            if (len < 0.4f) continue;
            if (auto* seg = roundRect({len + 1.0f, 2.6f}, p.accent, 255, true)) {
                seg->setAnchorPoint({0.0f, 0.5f});
                seg->setPosition(a);
                seg->setRotation(-std::atan2(dy, dx) * 180.0f / kPi);
                node->addChild(seg, 2);
            }
        }
    }

    if (!lightweight && n <= 40) {
        int step = n > 20 ? n / 20 : 1;
        for (int i = 0; i < n; i += step) {
            bool last = (i + step >= n);
            float r = last ? 7.0f : 4.6f;
            if (auto* dot = roundRect({r, r}, last ? p.accent : mix(p.accent, p.card, 0.25f), 255, true)) {
                dot->setPosition({xAt(i), yAt(values[static_cast<size_t>(i)])});
                node->addChild(dot, 3);
            }
        }
    }
    return node;
}

CCNode* sessionBars(std::vector<int> const& values, CCSize size, int highlight, bool showLabels) {
    auto p = pal();
    auto* node = CCNode::create();
    node->setContentSize(size);
    node->setAnchorPoint({0.0f, 0.0f});
    int n = static_cast<int>(values.size());
    if (n == 0) return node;
    if (n > 12) {
        values.size();
        // keep the most recent 12
        std::vector<int> tail(values.end() - 12, values.end());
        return sessionBars(tail, size, highlight >= 0 ? highlight - (n - 12) : -1, showLabels);
    }
    float labelH = showLabels ? 16.0f : 0.0f;
    float plotH = std::max(6.0f, size.height - labelH);
    float slot = size.width / static_cast<float>(n);
    float bw = std::clamp(slot * 0.56f, 4.0f, 26.0f);
    for (int i = 0; i < n; ++i) {
        float x = slot * (static_cast<float>(i) + 0.5f);
        int v = std::clamp(values[static_cast<size_t>(i)], 0, 100);
        // track
        if (auto* track = roundRect({bw, plotH}, p.border, p.light ? 90 : 70, true)) {
            track->setAnchorPoint({0.5f, 0.0f});
            track->setPosition({x, 0.0f});
            node->addChild(track, 0);
        }
        float h = std::max(2.0f, plotH * static_cast<float>(v) / 100.0f);
        rf::Rgb col = (i == highlight) ? p.accent : mix(p.accent, p.muted, 0.55f);
        if (auto* bar = roundRect({bw, h}, col, i == highlight ? 255 : 200, true)) {
            bar->setAnchorPoint({0.5f, 0.0f});
            bar->setPosition({x, 0.0f});
            node->addChild(bar, 1);
        }
        if (showLabels) {
            if (auto* l = label(std::to_string(v), 10.0f, i == highlight ? p.text : p.muted, i == highlight, 0.0f)) {
                l->setAnchorPoint({0.5f, 0.0f});
                l->setPosition({x, plotH + 2.0f});
                node->addChild(l, 2);
            }
        }
    }
    return node;
}

CCNode* miniBarStrip(std::vector<int> const& values, CCSize size) {
    auto p = pal();
    auto* node = CCNode::create();
    node->setContentSize(size);
    node->setAnchorPoint({0.0f, 0.0f});
    if (values.empty()) return node;
    size_t start = values.size() > 36 ? values.size() - 36 : 0;
    size_t n = values.size() - start;
    float slot = size.width / static_cast<float>(n);
    float bw = std::max(1.5f, slot * 0.62f);
    for (size_t i = 0; i < n; ++i) {
        int v = std::clamp(values[start + i], 0, 100);
        float h = std::max(2.0f, size.height * static_cast<float>(v) / 100.0f);
        float t = static_cast<float>(i) / static_cast<float>(std::max<size_t>(1, n - 1));
        rf::Rgb col = mix(mix(p.accent, p.muted, 0.5f), p.accent, t);
        if (auto* bar = roundRect({bw, h}, col, 235, true)) {
            bar->setAnchorPoint({0.5f, 0.0f});
            bar->setPosition({slot * (static_cast<float>(i) + 0.5f), 0.0f});
            node->addChild(bar, 1);
        }
    }
    return node;
}

CCNode* meterBar(CCSize size, float fraction, rf::Rgb fill) {
    auto p = pal();
    auto* node = CCNode::create();
    node->setContentSize(size);
    node->setAnchorPoint({0.0f, 0.0f});
    if (auto* track = roundRect(size, p.light ? rf::Rgb{216, 223, 238} : rf::Rgb{38, 44, 62}, 255, true)) {
        track->setPosition({size.width * 0.5f, size.height * 0.5f});
        node->addChild(track, 0);
    }
    fraction = std::clamp(fraction, 0.0f, 1.0f);
    float w = std::max(size.height, size.width * fraction);
    if (fraction > 0.001f) {
        if (auto* bar = roundRect({w, size.height}, fill, 255, true)) {
            bar->setAnchorPoint({0.0f, 0.5f});
            bar->setPosition({0.0f, size.height * 0.5f});
            node->addChild(bar, 1);
        }
    }
    return node;
}

} // namespace runflow::ui
