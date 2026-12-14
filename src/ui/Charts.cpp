#include "Charts.hpp"

#include <Geode/binding/GJDifficultySprite.hpp>

#include <algorithm>
#include <cmath>

using namespace geode::prelude;
using namespace attstats;

namespace {
    constexpr ccColor4F MARK = {0.31f, 0.66f, 1.f, 1.f};
    constexpr ccColor4F HIGHLIGHT = {1.f, 0.82f, 0.25f, 1.f};
    constexpr ccColor4F STEM = {1.f, 1.f, 1.f, 0.22f};
    constexpr ccColor4F GRID = {1.f, 1.f, 1.f, 0.12f};
    constexpr ccColor4F AXIS = {1.f, 1.f, 1.f, 0.45f};
    constexpr ccColor4F CLEAR = {0.f, 0.f, 0.f, 0.f};
    constexpr ccColor3B MUTED = {190, 190, 190};

    struct Plot {
        CCNode* root;
        CCDrawNode* draw;
        float left, right, bottom, top;

        float width() const { return right - left; }
        float height() const { return top - bottom; }
    };

    Plot makePlot(CCSize size, char const* title, float left, float bottom) {
        auto root = CCNode::create();
        root->setContentSize(size);

        auto draw = CCDrawNode::create();
        draw->setBlendFunc({GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA});
        root->addChild(draw);
        root->addChild(charts::text(title, "bigFont.fnt", .28f, {size.width / 2, size.height - 9}, .5f, size.width - 12));

        return {root, draw, left, size.width - 8, bottom, size.height - 30};
    }

    void hLine(Plot const& plot, float y, ccColor4F color) {
        plot.draw->drawRect(ccp(plot.left, y - .25f), ccp(plot.right, y + .25f), color, 0.f, CLEAR);
    }

    /// Grid lines and labels at 1, 10, 100, ... Returns the axis maximum.
    int logAxis(Plot const& plot, double maxValue) {
        int const axisMax = logAxisMax(maxValue);
        for (long long tick = 1; tick <= axisMax; tick *= 10) {
            float const y = plot.bottom + plot.height() * logFraction(static_cast<double>(tick), axisMax);
            hLine(plot, y, tick == 1 ? AXIS : GRID);
            auto label = charts::text(
                formatShort(static_cast<double>(tick)), "chatFont.fnt", .45f, {plot.left - 4, y}, 1.f, plot.left - 6
            );
            label->setColor(MUTED);
            plot.root->addChild(label);
        }
        return axisMax;
    }

    void caption(Plot const& plot, char const* str, float y) {
        auto label = charts::text(str, "chatFont.fnt", .45f, {(plot.left + plot.right) / 2, y});
        label->setColor(MUTED);
        plot.root->addChild(label);
    }
}

Label* charts::text(std::string str, char const* font, float scale, CCPoint pos, float anchorX, float maxWidth) {
    auto label = Label::create(std::move(str), font);
    label->setAnchorPoint({anchorX, .5f});
    label->setPosition(pos);
    label->setScale(scale);
    if (maxWidth > 0.f) label->setLimitLabelWidth(maxWidth, scale, .05f);
    return label;
}

CCNode* charts::difficultyIcon(CategoryInfo const& info, float height) {
    if (info.iconId == -2) return nullptr;
    auto icon = GJDifficultySprite::create(info.iconId, GJDifficultyName::Short);
    if (!icon) return nullptr;
    // demon faces are wider than tall because of the horns
    auto const size = icon->getContentSize();
    icon->setScale(height / std::max({size.width, size.height, 1.f}));
    return icon;
}

CCNode* charts::ranges(CCSize size, Summary const& summary) {
    auto plot = makePlot(size, "Levels per attempt range", 10, 24);
    auto const buckets = makeBuckets(summary.sortedAttempts);
    hLine(plot, plot.bottom, AXIS);
    caption(plot, "Attempts", 6);
    if (buckets.empty()) return plot.root;

    int const maxCount = std::ranges::max(buckets, {}, &Bucket::count).count;
    float const slot = plot.width() / buckets.size();
    float const barWidth = std::min(slot - 3.f, 26.f);

    for (size_t i = 0; i < buckets.size(); ++i) {
        auto const& bucket = buckets[i];
        float const x = plot.left + slot * (i + .5f);

        auto range = text(bucketLabel(bucket), "chatFont.fnt", .45f, {x, plot.bottom - 7}, .5f, slot - 2);
        plot.root->addChild(range);
        if (bucket.count == 0) continue;

        float const top = plot.bottom + std::max(1.f, plot.height() * bucket.count / maxCount);
        plot.draw->drawRect(ccp(x - barWidth / 2, plot.bottom), ccp(x + barWidth / 2, top), MARK, 0.f, CLEAR);
        plot.root->addChild(text(std::to_string(bucket.count), "bigFont.fnt", .28f, {x, top + 7}, .5f, slot - 2));
    }
    return plot.root;
}

CCNode* charts::levels(CCSize size, Summary const& summary) {
    auto plot = makePlot(size, "Attempts of every level (log scale)", 28, 18);
    int const axisMax = logAxis(plot, summary.max);
    caption(plot, "Levels, from fewest to most attempts", 8);
    auto const& attempts = summary.sortedAttempts;
    if (attempts.empty()) return plot.root;

    float const slot = plot.width() / attempts.size();
    float const radius = std::clamp(slot * .4f, 1.f, 3.f);
    for (size_t i = 0; i < attempts.size(); ++i) {
        float const y = plot.bottom + plot.height() * logFraction(attempts[i], axisMax);
        plot.draw->drawDot(ccp(plot.left + slot * (i + .5f), y), radius, MARK);
    }

    float const avgY = plot.bottom + plot.height() * logFraction(summary.average, axisMax);
    for (float x = plot.left; x < plot.right; x += 7.f) {
        plot.draw->drawRect(ccp(x, avgY - .4f), ccp(std::min(x + 4.f, plot.right), avgY + .4f), HIGHLIGHT, 0.f, CLEAR);
    }
    // the dots start at the bottom left, so the label sits free above the line there
    plot.root->addChild(text("Average " + formatShort(summary.average), "chatFont.fnt", .5f, {plot.left + 3, avgY + 6}, 0.f));
    return plot.root;
}

CCNode* charts::compare(CCSize size, std::vector<LevelEntry> const& levels, bool platformer, LevelCategory selected) {
    auto plot = makePlot(size, "Average attempts by difficulty (log scale)", 28, 32);

    struct Column { CategoryInfo const* info; Summary summary; };
    std::vector<Column> columns;
    double highest = 0.0;
    for (auto const& info : categories()) {
        if (!info.inOverview) continue;
        columns.push_back({&info, summarize(levels, info.category, platformer)});
        highest = std::max(highest, columns.back().summary.average);
    }

    int const axisMax = logAxis(plot, highest);
    float const slot = plot.width() / columns.size();

    for (size_t i = 0; i < columns.size(); ++i) {
        auto const& [info, summary] = columns[i];
        float const x = plot.left + slot * (i + .5f);

        if (auto icon = difficultyIcon(*info, 14.f)) {
            icon->setPosition({x, plot.bottom - 12});
            plot.root->addChild(icon);
        }
        if (info->stars > 0) {
            plot.root->addChild(text(std::to_string(info->stars), "bigFont.fnt", .25f, {x, 7}));
        }
        if (summary.count == 0) continue;

        float const y = plot.bottom + plot.height() * logFraction(summary.average, axisMax);
        plot.draw->drawRect(ccp(x - .75f, plot.bottom), ccp(x + .75f, y), STEM, 0.f, CLEAR);
        plot.draw->drawDot(ccp(x, y), 3.5f, info->category == selected ? HIGHLIGHT : MARK);
        plot.root->addChild(text(formatShort(summary.average), "bigFont.fnt", .25f, {x, y + 8}, .5f, slot - 1));
    }
    return plot.root;
}
