#include "Stats.hpp"

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdio>
#include <unordered_map>
#include <utility>

namespace attstats {
    std::vector<CategoryInfo> const& categories() {
        // icon ids: -1 auto, 1 easy ... 5 insane, 6 hard demon, 7 easy demon,
        // 8 medium demon, 9 insane demon, 10 extreme demon
        static std::vector<CategoryInfo> const list = {
            {LevelCategory::All,          "All Levels",    0, -2, false, false},
            {LevelCategory::Auto,         "Auto",          1, -1, false, true},
            {LevelCategory::Easy,         "Easy",          2,  1, false, true},
            {LevelCategory::Normal,       "Normal",        3,  2, false, true},
            {LevelCategory::Hard,         "Hard",          0,  3, false, false},
            {LevelCategory::Hard4,        "Hard",          4,  3, true,  true},
            {LevelCategory::Hard5,        "Hard",          5,  3, true,  true},
            {LevelCategory::Harder,       "Harder",        0,  4, false, false},
            {LevelCategory::Harder6,      "Harder",        6,  4, true,  true},
            {LevelCategory::Harder7,      "Harder",        7,  4, true,  true},
            {LevelCategory::Insane,       "Insane",        0,  5, false, false},
            {LevelCategory::Insane8,      "Insane",        8,  5, true,  true},
            {LevelCategory::Insane9,      "Insane",        9,  5, true,  true},
            {LevelCategory::Demon,        "All Demons",    0,  6, false, false},
            {LevelCategory::EasyDemon,    "Easy Demon",    0,  7, true,  true},
            {LevelCategory::MediumDemon,  "Medium Demon",  0,  8, true,  true},
            {LevelCategory::HardDemon,    "Hard Demon",    0,  6, true,  true},
            {LevelCategory::InsaneDemon,  "Insane Demon",  0,  9, true,  true},
            {LevelCategory::ExtremeDemon, "Extreme Demon", 0, 10, true,  true},
        };
        return list;
    }

    CategoryInfo const& infoFor(LevelCategory category) {
        for (auto const& info : categories()) {
            if (info.category == category) return info;
        }
        return categories().front();
    }

    bool matches(LevelCategory category, LevelEntry const& level) {
        int const stars = level.stars;
        bool const demon = stars >= 10;
        int const type = level.demonDifficulty;

        switch (category) {
            case LevelCategory::All:          return stars > 0;
            case LevelCategory::Auto:         return stars == 1;
            case LevelCategory::Easy:         return stars == 2;
            case LevelCategory::Normal:       return stars == 3;
            case LevelCategory::Hard:         return stars == 4 || stars == 5;
            case LevelCategory::Hard4:        return stars == 4;
            case LevelCategory::Hard5:        return stars == 5;
            case LevelCategory::Harder:       return stars == 6 || stars == 7;
            case LevelCategory::Harder6:      return stars == 6;
            case LevelCategory::Harder7:      return stars == 7;
            case LevelCategory::Insane:       return stars == 8 || stars == 9;
            case LevelCategory::Insane8:      return stars == 8;
            case LevelCategory::Insane9:      return stars == 9;
            case LevelCategory::Demon:        return demon;
            case LevelCategory::EasyDemon:    return demon && type == 3;
            case LevelCategory::MediumDemon:  return demon && type == 4;
            // GD treats every other value as a hard demon
            case LevelCategory::HardDemon:    return demon && (type < 3 || type > 6);
            case LevelCategory::InsaneDemon:  return demon && type == 5;
            case LevelCategory::ExtremeDemon: return demon && type == 6;
        }
        return false;
    }

    Summary summarize(std::vector<LevelEntry> const& levels, LevelCategory category, bool platformer) {
        Summary out;
        for (auto const& level : levels) {
            // 0 attempts on a completed level means the save data got lost
            if (level.platformer != platformer || level.attempts <= 0) continue;
            if (!matches(category, level)) continue;

            out.total += level.attempts;
            out.sortedAttempts.push_back(level.attempts);
            if (level.attempts > out.max) {
                out.max = level.attempts;
                out.mostAttemptsName = level.name;
            }
        }

        auto& sorted = out.sortedAttempts;
        if (sorted.empty()) return out;
        std::sort(sorted.begin(), sorted.end());

        auto const n = sorted.size();
        out.count = static_cast<int>(n);
        out.min = sorted.front();
        out.average = static_cast<double>(out.total) / static_cast<double>(n);
        out.median = n % 2
            ? sorted[n / 2]
            : (static_cast<double>(sorted[n / 2 - 1]) + sorted[n / 2]) / 2.0;
        return out;
    }

    std::vector<LevelEntry> dedupe(std::vector<LevelEntry> levels) {
        std::vector<LevelEntry> out;
        std::unordered_map<int, size_t> indexById;
        for (auto& level : levels) {
            auto [it, inserted] = indexById.try_emplace(level.id, out.size());
            if (inserted) {
                out.push_back(std::move(level));
            }
            else if (level.attempts > out[it->second].attempts) {
                out[it->second] = std::move(level);
            }
        }
        return out;
    }

    static long long niceStep(long long minimum) {
        for (long long base = 1;; base *= 10) {
            for (long long step : {base, base * 2, base * 5}) {
                if (step >= 5 && step >= minimum) return step;
            }
        }
    }

    std::vector<Bucket> makeBuckets(std::vector<int> const& sorted, int maxBuckets) {
        if (sorted.empty() || maxBuckets < 2) return {};

        size_t const p90Index = (sorted.size() * 9 + 9) / 10 - 1;
        long long const p90 = sorted[p90Index];
        long long const step = niceStep((p90 + maxBuckets - 2) / (maxBuckets - 1));
        long long const needed = (static_cast<long long>(sorted.back()) + step - 1) / step;
        int const count = static_cast<int>(std::min<long long>(needed, maxBuckets));
        bool const openEnd = needed > maxBuckets;

        std::vector<Bucket> out(count);
        for (int i = 0; i < count; ++i) {
            out[i].from = static_cast<int>(i * step + 1);
            out[i].to = static_cast<int>(std::min<long long>((i + 1) * step, INT_MAX));
        }
        if (openEnd) out.back().to = -1;

        for (int attempts : sorted) {
            long long const index = (static_cast<long long>(attempts) - 1) / step;
            ++out[std::clamp<long long>(index, 0, count - 1)].count;
        }
        return out;
    }

    static std::string trimmed(double value, char const* suffix) {
        char buf[32];
        std::snprintf(buf, sizeof(buf), value < 9.95 || *suffix == '\0' ? "%.1f" : "%.0f", value);
        std::string text = buf;
        if (text.size() > 2 && text.ends_with(".0")) text.resize(text.size() - 2);
        return text + suffix;
    }

    std::string formatShort(double value) {
        if (value < 99.95) return trimmed(value, "");
        if (value < 999.5) return trimmed(std::round(value), "");
        if (value < 999500.0) return trimmed(value / 1000.0, "k");
        return trimmed(value / 1000000.0, "M");
    }

    std::string formatFull(long long value) {
        auto text = std::to_string(value);
        for (int i = static_cast<int>(text.size()) - 3; i > 0; i -= 3) text.insert(i, ",");
        return text;
    }

    std::string bucketLabel(Bucket const& bucket) {
        // ranges of 1000+ read better as 1k-2k than 1001-2000
        auto const start = bucket.from > 1000 ? formatShort(bucket.from - 1) : std::to_string(bucket.from);
        if (bucket.to < 0) return start + "+";
        return start + "-" + (bucket.to >= 1000 ? formatShort(bucket.to) : std::to_string(bucket.to));
    }

    int logAxisMax(double value) {
        int axis = 10;
        while (axis < value && axis < 1000000000) axis *= 10;
        return axis;
    }

    double logFraction(double value, int axisMax) {
        if (value <= 1.0 || axisMax <= 1) return 0.0;
        return std::clamp(std::log10(value) / std::log10(static_cast<double>(axisMax)), 0.0, 1.0);
    }
}
