#pragma once

// Pure statistics code. Deliberately free of Geode / cocos2d includes so that
// it can be unit tested on any machine (see tests/).

#include <string>
#include <vector>

namespace attstats {
    /// One completed level.
    struct LevelEntry {
        int id = 0;
        std::string name;
        int stars = 0;           // stars, or moons for platformer levels
        int demonDifficulty = 0; // raw GD value: 0 hard, 3 easy, 4 medium, 5 insane, 6 extreme
        int attempts = 0;
        bool platformer = false;
    };

    enum class LevelCategory {
        All,
        Auto,
        Easy,
        Normal,
        Hard, Hard4, Hard5,
        Harder, Harder6, Harder7,
        Insane, Insane8, Insane9,
        Demon, EasyDemon, MediumDemon, HardDemon, InsaneDemon, ExtremeDemon,
    };

    struct CategoryInfo {
        LevelCategory category;
        char const* name;
        int stars;        // 0 if the category spans several star values
        int iconId;       // difficulty id understood by GJDifficultySprite, -2 for none
        bool isSubEntry;  // part of the group listed above it
        bool inOverview;  // shown as its own column in the comparison chart
    };

    /// All categories in display order.
    std::vector<CategoryInfo> const& categories();
    CategoryInfo const& infoFor(LevelCategory category);

    bool matches(LevelCategory category, LevelEntry const& level);

    struct Summary {
        int count = 0;
        long long total = 0;
        double average = 0.0;
        double median = 0.0;
        int min = 0;
        int max = 0;
        std::string mostAttemptsName;
        std::vector<int> sortedAttempts; // ascending
    };

    Summary summarize(std::vector<LevelEntry> const& levels, LevelCategory category, bool platformer);

    /// Keeps one entry per level ID (the one with the most attempts), since the
    /// same level can be saved as a normal, daily and gauntlet copy.
    std::vector<LevelEntry> dedupe(std::vector<LevelEntry> levels);

    struct Bucket {
        int from = 0;
        int to = 0; // inclusive, -1 means open ended
        int count = 0;
    };

    /// Equal-width ranges (1-100, 101-200, ...) with a round width picked so that
    /// ~90% of the levels are spread out; outliers land in an open last range.
    std::vector<Bucket> makeBuckets(std::vector<int> const& sortedAttempts, int maxBuckets = 8);

    std::string bucketLabel(Bucket const& bucket);

    /// 950 -> "950", 1234 -> "1.2k", 15300 -> "15k", 2500000 -> "2.5M"
    std::string formatShort(double value);
    /// 1234567 -> "1,234,567"
    std::string formatFull(long long value);

    /// Smallest power of ten >= value, at least 10. Top of the log axis.
    int logAxisMax(double value);
    /// Position of value on a log axis from 1 to axisMax, clamped to 0..1.
    double logFraction(double value, int axisMax);
}
