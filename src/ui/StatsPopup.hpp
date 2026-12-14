#pragma once

#include "../stats/Stats.hpp"

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>

#include <string>
#include <vector>

class StatsPopup : public geode::Popup {
public:
    static StatsPopup* create();

protected:
    enum class View { Ranges, Levels, Compare };

    struct TextButton {
        geode::Button* button = nullptr;
        geode::NineSlice* background = nullptr;
        geode::Label* label = nullptr;
    };

    struct Row {
        attstats::LevelCategory category;
        geode::NineSlice* background = nullptr;
        geode::Label* average = nullptr;
        cocos2d::CCSprite* star = nullptr;
        cocos2d::CCSprite* moon = nullptr;
    };

    struct Tab {
        View view;
        TextButton button;
    };

    bool init();

    void buildList();
    geode::Button* buildRow(attstats::CategoryInfo const& info);
    void buildTabs();
    TextButton makeTextButton(
        std::string text, cocos2d::CCSize size, geode::Function<void(geode::Button*)> callback
    );

    void refreshList();
    void refreshDetail();
    void showInfo();

    std::vector<attstats::LevelEntry> m_levels;
    attstats::LevelCategory m_category = attstats::LevelCategory::All;
    View m_view = View::Ranges;
    bool m_platformer = false;

    std::vector<Row> m_rows;
    std::vector<Tab> m_tabs;
    TextButton m_modeButton;
    cocos2d::CCNode* m_detail = nullptr;
};
