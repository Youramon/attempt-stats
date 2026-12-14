#include "../src/stats/Stats.hpp"
#include <cmath>
#include <iostream>

using namespace attstats;

static int failures = 0;
#define CHECK(expr) do { if (!(expr)) { ++failures; \
    std::cerr << "FAIL line " << __LINE__ << ": " << #expr << "\n"; } } while (0)

static LevelEntry lvl(int id, int stars, int attempts, int demon = 0, bool plat = false) {
    return {id, "L" + std::to_string(id), stars, demon, attempts, plat};
}

int main() {
    // star -> category
    CHECK(matches(LevelCategory::Auto, lvl(1, 1, 5)));
    CHECK(matches(LevelCategory::Hard4, lvl(1, 4, 5)) && !matches(LevelCategory::Hard5, lvl(1, 4, 5)));
    CHECK(matches(LevelCategory::Hard, lvl(1, 4, 5)) && matches(LevelCategory::Hard, lvl(1, 5, 5)));
    CHECK(matches(LevelCategory::Harder, lvl(1, 7, 5)) && !matches(LevelCategory::Harder, lvl(1, 8, 5)));
    CHECK(matches(LevelCategory::Insane8, lvl(1, 8, 5)) && matches(LevelCategory::Insane9, lvl(1, 9, 5)));
    CHECK(!matches(LevelCategory::Insane, lvl(1, 10, 5, 5))); // insane demon is not insane
    // demons
    CHECK(matches(LevelCategory::HardDemon, lvl(1, 10, 5, 0)));
    CHECK(matches(LevelCategory::EasyDemon, lvl(1, 10, 5, 3)));
    CHECK(matches(LevelCategory::MediumDemon, lvl(1, 10, 5, 4)));
    CHECK(matches(LevelCategory::InsaneDemon, lvl(1, 10, 5, 5)));
    CHECK(matches(LevelCategory::ExtremeDemon, lvl(1, 10, 5, 6)));
    CHECK(matches(LevelCategory::Demon, lvl(1, 10, 5, 6)));
    // every rated level is in exactly one overview column
    for (int stars = 1; stars <= 10; ++stars) for (int d = 0; d <= 7; ++d) {
        int n = 0;
        for (auto const& c : categories()) n += c.inOverview && matches(c.category, lvl(1, stars, 1, d));
        CHECK(n == 1);
    }
    CHECK(!matches(LevelCategory::All, lvl(1, 0, 5))); // unrated
    for (auto const& c : categories()) CHECK(infoFor(c.category).name == c.name);

    // summary
    std::vector<LevelEntry> ls{lvl(1, 4, 10), lvl(2, 4, 30), lvl(3, 4, 110), lvl(4, 5, 1000), lvl(5, 4, 7, 0, true), lvl(6, 4, 0)};
    auto s = summarize(ls, LevelCategory::Hard4, false);
    CHECK(s.count == 3 && s.total == 150 && s.average == 50.0 && s.median == 30.0);
    CHECK(s.min == 10 && s.max == 110 && s.mostAttemptsName == "L3");
    CHECK((s.sortedAttempts == std::vector<int>{10, 30, 110}));
    CHECK(summarize(ls, LevelCategory::Hard, false).median == 70.0); // even count
    CHECK(summarize(ls, LevelCategory::Hard4, true).count == 1);
    auto empty = summarize(ls, LevelCategory::ExtremeDemon, false);
    CHECK(empty.count == 0 && empty.average == 0.0 && empty.sortedAttempts.empty());
    std::vector<LevelEntry> big{lvl(1, 10, 2000000000), lvl(2, 10, 2000000000)};
    CHECK(summarize(big, LevelCategory::Demon, false).total == 4000000000LL);

    // dedupe
    auto d = dedupe({lvl(1, 4, 10), lvl(2, 4, 5), lvl(1, 4, 90)});
    CHECK(d.size() == 2);
    CHECK(summarize(d, LevelCategory::Hard4, false).max == 90);

    // buckets
    CHECK(makeBuckets({}).empty());
    auto one = makeBuckets({1});
    CHECK(one.size() == 1 && one[0].from == 1 && one[0].count == 1);
    auto b = makeBuckets({50, 100, 101, 250, 300, 420, 500, 600, 650, 9000});
    CHECK(b.size() == 8 && b[0].from == 1 && b[0].to == 100 && b[0].count == 2);
    CHECK(b[1].from == 101 && b[1].to == 200 && b[1].count == 1);
    CHECK(b.back().from == 701 && b.back().to == -1 && b.back().count == 1);
    for (auto const& data : std::vector<std::vector<int>>{{1, 2, 3}, {5, 5, 5, 5}, {1, 100000}, {40, 41, 2000000000}, {2147483647}}) {
        auto bs = makeBuckets(data);
        int sum = 0;
        for (size_t i = 0; i < bs.size(); ++i) {
            sum += bs[i].count;
            if (i) CHECK(bs[i].from == bs[i - 1].to + 1);
        }
        CHECK(sum == (int)data.size() && bs.size() <= 8);
    }

    // formatting
    CHECK(bucketLabel({1, 100, 0}) == "1-100");
    CHECK(bucketLabel({1001, 2000, 0}) == "1k-2k");
    CHECK(bucketLabel({251, 500, 0}) == "251-500");
    CHECK(bucketLabel({7001, -1, 0}) == "7k+");
    CHECK(bucketLabel({701, -1, 0}) == "701+");
    CHECK(formatShort(0) == "0" && formatShort(12.34) == "12.3" && formatShort(950) == "950");
    CHECK(formatShort(1234) == "1.2k" && formatShort(15300) == "15k" && formatShort(2500000) == "2.5M");
    CHECK(formatShort(999.7) == "1k" && formatShort(99.96) == "100" && formatShort(999999) == "1M");
    CHECK(formatFull(7) == "7" && formatFull(1234567) == "1,234,567" && formatFull(123456) == "123,456");

    // log axis
    CHECK(logAxisMax(0) == 10 && logAxisMax(10) == 10 && logAxisMax(11) == 100 && logAxisMax(5000) == 10000);
    CHECK(std::abs(logFraction(100, 10000) - 0.5) < 1e-9);
    CHECK(logFraction(0, 100) == 0.0 && logFraction(1000, 100) == 1.0);

    if (failures) { std::cerr << failures << " checks failed\n"; return 1; }
    std::cout << "all stats tests passed\n";
}
