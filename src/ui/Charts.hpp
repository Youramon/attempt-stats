#pragma once

#include "../stats/Stats.hpp"

#include <Geode/Geode.hpp>

#include <vector>

// Each function returns a finished, non-interactive node of the given size.
namespace charts {
    /// How many levels fall into each attempt range.
    cocos2d::CCNode* ranges(cocos2d::CCSize size, attstats::Summary const& summary);

    /// One dot per level, sorted by attempts, on a log axis.
    cocos2d::CCNode* levels(cocos2d::CCSize size, attstats::Summary const& summary);

    /// Average of every difficulty next to each other, on a log axis.
    cocos2d::CCNode* compare(
        cocos2d::CCSize size, std::vector<attstats::LevelEntry> const& levels,
        bool platformer, attstats::LevelCategory selected
    );

    /// Difficulty face scaled to the given height, nullptr if there is none.
    cocos2d::CCNode* difficultyIcon(attstats::CategoryInfo const& info, float height);

    /// Small text helper shared with the popup.
    geode::Label* text(
        std::string str, char const* font, float scale, cocos2d::CCPoint pos,
        float anchorX = .5f, float maxWidth = 0.f
    );
}
