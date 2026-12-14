#include "ui/StatsPopup.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

class $modify(AttemptStatsMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto menu = this->getChildByID("bottom-menu");
        if (!menu) {
            log::warn("bottom-menu not found, can't add the Attempt Stats button");
            return true;
        }

        auto sprite = CircleButtonSprite::createWithSpriteFrameName(
            "diffIcon_06_btn_001.png", 1.f, CircleBaseColor::Green, CircleBaseSize::MediumAlt
        );
        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(AttemptStatsMenuLayer::onAttemptStats)
        );
        button->setID("attempt-stats-button"_spr);
        menu->addChild(button);
        menu->updateLayout();
        return true;
    }

    void onAttemptStats(CCObject*) {
        if (auto popup = StatsPopup::create()) popup->show();
    }
};
