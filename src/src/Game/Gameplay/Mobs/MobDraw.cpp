#include <algorithm>
#include <cstdlib>
#include "Game/__internalConfig/LoggerConfig.h"
#include "MobDraw.h"
#include "MobSpawner.h"
#include "Base/IO/Readers/IniReader.h"
#include "Base/Values/Numbers/NumberUtils.h"

// An index, as often as its weight (-1 : no weight)
int GetRandom(std::vector<int>& weights) {
	auto total = 0;
	for (const auto weight : weights) {
		total += std::max(0, weight);
	}
	if (total <= 0) {
		return -1;
	}
	auto r = ska::NumberUtils::random(0, total - 1);
	for (auto i = 0U; i < weights.size(); i++) {
		r -= std::max(0, weights[i]);
		if (r < 0) {
			return static_cast<int>(i);
		}
	}
	return -1;
}

ska::IniReader* GetRandomMobSettings(MobSpawner& w) {
	ska::IniReader* reader = nullptr;
	// The chance of each species in its place, by how common it is ; a rare one by its chance alone (x 100 : a few in 1000 of its place, whatever
	// its capture rate : tools/worldgen/data/spawns.txt rare)
	constexpr auto RareWeight = 100;
	auto weights = std::vector<int>{};
	for (auto& mob : w.getMobSettings()) {
		const auto rare = mob.exists("Spawn rare") && mob.get<int>("Spawn rare") != 0;
		weights.push_back(mob.get<int>("Spawn probability_percent") * (rare ? RareWeight : w.commonness(mob.get<int>("Data id"))));
	}
	const auto drawn = GetRandom(weights);
	if (drawn >= 0) {
		reader = &w.getMobSettings()[static_cast<std::size_t>(drawn)];
	}
	return reader;
}
