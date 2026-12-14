#pragma once

#include "../stats/Stats.hpp"

#include <vector>

/// Reads every completed, rated level out of the save data.
std::vector<attstats::LevelEntry> collectCompletedLevels();
