#include "LevelCollector.hpp"

#include <Geode/Geode.hpp>
#include <Geode/binding/GJGameLevel.hpp>
#include <Geode/binding/GameLevelManager.hpp>

using namespace geode::prelude;
using attstats::LevelEntry;

static LevelEntry toEntry(GJGameLevel* level) {
    LevelEntry entry;
    entry.id = level->m_levelID.value();
    entry.name = level->m_levelName;
    entry.stars = level->m_stars.value();
    entry.demonDifficulty = level->m_demonDifficulty;
    entry.attempts = level->m_attempts.value();
    entry.platformer = level->isPlatformer();
    return entry;
}

static std::vector<GJGameLevel*> completedIn(CCDictionary* dict) {
    std::vector<GJGameLevel*> out;
    if (!dict) return out;
    for (auto [_, level] : CCDictionaryExt<std::string_view, GJGameLevel*>(dict)) {
        if (level && level->m_normalPercent.value() >= 100) out.push_back(level);
    }
    return out;
}

std::vector<LevelEntry> collectCompletedLevels() {
    auto glm = GameLevelManager::get();
    std::vector<LevelEntry> entries;

    // RobTop's own levels: the save only holds the progress, name and stars
    // come from getMainLevel. That call may touch m_mainLevels, so it must not
    // happen while iterating (completedIn returns a copy).
    for (auto level : completedIn(glm->m_mainLevels)) {
        auto entry = toEntry(level);
        if (auto info = glm->getMainLevel(entry.id, true)) {
            entry.name = info->m_levelName;
            entry.stars = info->m_stars.value();
            entry.demonDifficulty = info->m_demonDifficulty;
            entry.platformer = info->isPlatformer();
        }
        entries.push_back(std::move(entry));
    }

    for (auto dict : {glm->m_onlineLevels, glm->m_dailyLevels, glm->m_gauntletLevels}) {
        for (auto level : completedIn(dict)) entries.push_back(toEntry(level));
    }

    // Unrated levels have no agreed difficulty
    std::erase_if(entries, [](LevelEntry const& entry) { return entry.stars <= 0; });
    return attstats::dedupe(std::move(entries));
}
