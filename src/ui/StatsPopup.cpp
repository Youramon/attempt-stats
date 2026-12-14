#include "StatsPopup.hpp"

#include "../game/LevelCollector.hpp"
#include "Charts.hpp"

#include <Geode/ui/ScrollLayer.hpp>

#include <cmath>

using namespace geode::prelude;
using namespace attstats;
using charts::text;

namespace {
    constexpr CCSize POPUP_SIZE = {440.f, 280.f};

    constexpr float LIST_X = 12.f;
    constexpr float LIST_Y = 12.f;
    constexpr CCSize LIST_SIZE = {132.f, 222.f};
    constexpr CCSize ROW_SIZE = {126.f, 20.f};
    constexpr float ROW_GAP = 2.f;

    constexpr float DETAIL_X = 152.f;
    constexpr float DETAIL_WIDTH = 276.f;
    constexpr CCSize CHART_SIZE = {DETAIL_WIDTH, 150.f};

    constexpr ccColor3B SELECTED = {70, 140, 230};
    constexpr ccColor3B UNSELECTED = {0, 0, 0};
    constexpr ccColor3B MUTED = {190, 190, 190};

    NineSlice* panel(CCSize size, GLubyte opacity) {
        auto bg = NineSlice::create("square02b_001.png");
        bg->setScaleMultiplier(.25f);
        bg->setContentSize(size);
        bg->setColor(UNSELECTED);
        bg->setOpacity(opacity);
        return bg;
    }

    void markSelected(NineSlice* background, bool selected) {
        background->setColor(selected ? SELECTED : UNSELECTED);
        background->setOpacity(selected ? 220 : 80);
    }

    // one decimal for small averages, full number otherwise
    std::string formatAverage(double value) {
        return value < 99.95 ? formatShort(value) : formatFull(std::llround(value));
    }
}

StatsPopup* StatsPopup::create() {
    auto ret = new StatsPopup();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool StatsPopup::init() {
    if (!Popup::init(POPUP_SIZE)) return false;
    this->setID("attempt-stats-popup"_spr);
    this->setTitle("Attempt Stats", "goldFont.fnt", .7f, 16.f);

    m_levels = collectCompletedLevels();

    this->buildList();
    this->buildTabs();

    m_modeButton = this->makeTextButton("Classic", {74.f, 18.f}, [this](Button*) {
        m_platformer = !m_platformer;
        m_modeButton.label->setText(m_platformer ? "Platformer" : "Classic");
        this->refreshList();
        this->refreshDetail();
    });
    m_modeButton.button->setPosition({POPUP_SIZE.width - 72.f, POPUP_SIZE.height - 17.f});
    m_mainLayer->addChild(m_modeButton.button);

    auto info = Button::createWithSpriteFrameName("GJ_infoIcon_001.png", [this](Button*) {
        this->showInfo();
    });
    info->setScale(.65f);
    info->setPosition({POPUP_SIZE.width - 20.f, POPUP_SIZE.height - 17.f});
    m_mainLayer->addChild(info);

    this->refreshList();
    this->refreshDetail();
    return true;
}

StatsPopup::TextButton StatsPopup::makeTextButton(
    std::string str, CCSize size, geode::Function<void(Button*)> callback
) {
    TextButton out;
    out.button = Button::create(std::move(callback));
    out.button->setContentSize(size);
    out.button->setAnchorPoint({.5f, .5f});

    out.background = panel(size, 80);
    out.background->setPosition(size / 2.f);
    out.button->addChild(out.background);

    out.label = text(std::move(str), "bigFont.fnt", .32f, size / 2.f, .5f, size.width - 8.f);
    out.button->addChild(out.label);
    return out;
}

void StatsPopup::buildList() {
    auto header = text("Average attempts", "chatFont.fnt", .5f, {LIST_X + LIST_SIZE.width - 6.f, 241.f}, 1.f);
    header->setColor(MUTED);
    m_mainLayer->addChild(header);

    auto bg = panel(LIST_SIZE, 60);
    bg->setPosition({LIST_X + LIST_SIZE.width / 2, LIST_Y + LIST_SIZE.height / 2});
    m_mainLayer->addChild(bg);

    auto scroll = ScrollLayer::create(CCSize{LIST_SIZE.width, LIST_SIZE.height - 6.f});
    scroll->setPosition(bg->getPosition());
    m_mainLayer->addChild(scroll);

    auto const& infos = categories();
    float const height = infos.size() * (ROW_SIZE.height + ROW_GAP) - ROW_GAP;
    scroll->m_contentLayer->setContentSize({LIST_SIZE.width, height});

    float y = height - ROW_SIZE.height / 2;
    for (auto const& info : infos) {
        auto row = this->buildRow(info);
        row->setPosition({LIST_SIZE.width / 2, y});
        scroll->m_contentLayer->addChild(row);
        y -= ROW_SIZE.height + ROW_GAP;
    }
    scroll->scrollToTop();
}

Button* StatsPopup::buildRow(CategoryInfo const& info) {
    Row row{info.category};

    auto button = Button::create([this, category = info.category](Button*) {
        if (m_category == category) return;
        m_category = category;
        this->refreshList();
        this->refreshDetail();
    });
    button->setContentSize(ROW_SIZE);
    button->setAnchorPoint({.5f, .5f});
    button->setAnimationType(Button::AnimationType::None);
    // let drags through to the scroll layer
    button->setSwallowTouches(false);
    button->setDragCancelDistance(8.f);

    row.background = panel(ROW_SIZE, 80);
    row.background->setPosition(ROW_SIZE / 2.f);
    button->addChild(row.background);

    float const mid = ROW_SIZE.height / 2;
    float const indent = info.isSubEntry ? 8.f : 0.f;
    if (auto icon = charts::difficultyIcon(info, 16.f)) {
        icon->setPosition({indent + 12.f, mid});
        button->addChild(icon);
    }

    bool const hasStars = info.stars > 0;
    float const nameX = info.iconId == -2 ? 6.f : indent + 23.f;
    button->addChild(text(info.name, "bigFont.fnt", .3f, {nameX, mid}, 0.f, hasStars ? 36.f : 86.f - nameX));

    if (hasStars) {
        button->addChild(text(std::to_string(info.stars), "bigFont.fnt", .3f, {nameX + 43.f, mid}));
        for (auto [slot, frame] : {
            std::pair{&row.star, "star_small01_001.png"}, std::pair{&row.moon, "moon_small01_001.png"},
        }) {
            *slot = CCSprite::createWithSpriteFrameName(frame);
            if (!*slot) continue;
            (*slot)->setScale(.6f);
            (*slot)->setPosition({nameX + 51.f, mid});
            button->addChild(*slot);
        }
    }

    row.average = text("-", "goldFont.fnt", .4f, {ROW_SIZE.width - 5.f, mid}, 1.f, 34.f);
    button->addChild(row.average);

    m_rows.push_back(row);
    return button;
}

void StatsPopup::buildTabs() {
    constexpr std::pair<View, char const*> TABS[] = {
        {View::Ranges, "Ranges"}, {View::Levels, "Per Level"}, {View::Compare, "Compare"},
    };
    constexpr float GAP = 4.f;
    float const width = (DETAIL_WIDTH - 2 * GAP) / 3.f;

    float x = DETAIL_X + width / 2;
    for (auto [view, name] : TABS) {
        auto button = this->makeTextButton(name, {width, 17.f}, [this, view](Button*) {
            m_view = view;
            this->refreshDetail();
        });
        button.button->setPosition({x, LIST_Y + CHART_SIZE.height + 12.f});
        m_mainLayer->addChild(button.button);
        m_tabs.push_back({view, button});
        x += width + GAP;
    }
}

void StatsPopup::refreshList() {
    for (auto& row : m_rows) {
        auto const summary = summarize(m_levels, row.category, m_platformer);
        row.average->setText(summary.count ? formatAverage(summary.average) : "-");
        markSelected(row.background, row.category == m_category);
        if (row.star) row.star->setVisible(!m_platformer);
        if (row.moon) row.moon->setVisible(m_platformer);
    }
}

void StatsPopup::refreshDetail() {
    for (auto& tab : m_tabs) markSelected(tab.button.background, tab.view == m_view);

    if (m_detail) m_detail->removeFromParent();
    m_detail = CCNode::create();
    m_detail->setPosition({DETAIL_X, LIST_Y});
    m_mainLayer->addChild(m_detail);

    auto const& info = infoFor(m_category);
    auto const summary = summarize(m_levels, m_category, m_platformer);

    std::string title = info.name;
    if (info.stars > 0) {
        title += fmt::format(" ({} {}{})", info.stars, m_platformer ? "Moon" : "Star", info.stars == 1 ? "" : "s");
    }
    m_detail->addChild(text(title, "goldFont.fnt", .5f, {0.f, 218.f}, 0.f, 130.f));
    if (summary.count) {
        auto most = text("Most: " + summary.mostAttemptsName, "chatFont.fnt", .55f, {DETAIL_WIDTH, 218.f}, 1.f, 138.f);
        most->setColor(MUTED);
        m_detail->addChild(most);
    }

    std::pair<char const*, std::string> const tiles[] = {
        {"Average", formatAverage(summary.average)},
        {"Median", formatAverage(summary.median)},
        {"Lowest", formatFull(summary.min)},
        {"Highest", formatFull(summary.max)},
        {"Levels", formatFull(summary.count)},
        {"Total", formatShort(static_cast<double>(summary.total))},
    };
    float const tileWidth = DETAIL_WIDTH / std::size(tiles);
    float x = tileWidth / 2;
    for (auto const& [name, value] : tiles) {
        auto bg = panel({tileWidth - 3.f, 30.f}, 80);
        bg->setPosition({x, 191.f});
        m_detail->addChild(bg);

        bool const show = summary.count > 0 || std::string_view(name) == "Levels";
        m_detail->addChild(text(show ? value : "-", "bigFont.fnt", .36f, {x, 195.f}, .5f, tileWidth - 8.f));
        auto label = text(name, "chatFont.fnt", .45f, {x, 182.f}, .5f, tileWidth - 8.f);
        label->setColor(MUTED);
        m_detail->addChild(label);
        x += tileWidth;
    }

    auto chartBg = panel(CHART_SIZE, 80);
    chartBg->setPosition(CHART_SIZE / 2.f);
    m_detail->addChild(chartBg);

    if (m_view == View::Compare) {
        m_detail->addChild(charts::compare(CHART_SIZE, m_levels, m_platformer, m_category));
    }
    else if (summary.count == 0) {
        m_detail->addChild(text("No completed levels here yet", "bigFont.fnt", .35f, CHART_SIZE / 2.f, .5f, CHART_SIZE.width - 20.f));
    }
    else {
        m_detail->addChild(
            m_view == View::Ranges ? charts::ranges(CHART_SIZE, summary) : charts::levels(CHART_SIZE, summary)
        );
    }
}

void StatsPopup::showInfo() {
    FLAlertLayer::create(
        "Attempt Stats",
        "Counts every <cg>completed</c> and <cy>rated</c> level in your save.\n"
        "Geometry Dash only stores <cr>total attempts</c>, so attempts made "
        "after beating a level are included.",
        "OK"
    )->show();
}
