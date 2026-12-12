#include "Ford.h"
#include "Places.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>
#include <queue>
#include <tuple>
#include <vector>
#include "../Generation/Noise.h"
#include "../Generation/Region.h"
#include "DungeonFiles.h"
#include "Moat.h"
#include "Layout.h"

namespace {
	// The search goes by steps of this many blocks
	constexpr int Step = 16;
	// A step in the water, for one on the land
	constexpr int WaterCost = 40;
	// The caves : a land whose base faction's masterpiece is a cave across a ford (Data/World/factions cave) ; not a land with a moat (an
	// island) : its moat is the way, by its seasons, no sand across it
	bool IsCave(const std::optional<int> faction) {
		if (!faction || *faction >= borders::LandCount()) {
			return false;
		}
		const auto* kind = borders::FactionKindOf(borders::Like(*faction));
		if (kind == nullptr || !kind->cave) {
			return false;
		}
		return !borders::IsMoatLand(borders::LandOf(*faction));
	}

	bool Wet(worldgen::Infinite& infinite, const int x, const int y) {
		return infinite.ocean(x, y) != worldgen::Sea::None || infinite.height(x, y) < 0.40;
	}
}

bool dungeon::Chosen(const int rx, const int ry, const std::int64_t seed) {
	using namespace worldgen;
	const auto sx = FloorDiv(rx, Square);
	const auto sy = FloorDiv(ry, Square);
	return rx == sx * Square + static_cast<int>(H01(sx, sy, seed + 800) * Square) && ry == sy * Square + static_cast<int>(H01(sx, sy, seed + 801) * Square);
}

bool dungeon::Tower(worldgen::Infinite& infinite, const int rx, const int ry, const std::pair<int, int> home, const std::function<bool(int, int)>& allowed) {
	using namespace worldgen;
	const auto sx = FloorDiv(rx, TowerSquare);
	const auto sy = FloorDiv(ry, TowerSquare);
	const auto first = static_cast<int>(H01(sx, sy, infinite.seed() + 820) * TowerSquare * TowerSquare);
	// (The first of its square, from the one drawn, that can have it)
	for (auto k = 0; k < TowerSquare * TowerSquare; k++) {
		const auto n = (first + k * 7) % (TowerSquare * TowerSquare);
		const auto x = sx * TowerSquare + n % TowerSquare, y = sy * TowerSquare + n / TowerSquare;
		if (Chosen(x, y, infinite.seed()) || std::max(std::abs(x - home.first), std::abs(y - home.second)) < TowerFar || (allowed && !allowed(x, y))) {
			continue;
		}
		auto land = 0;
		for (auto i = 0; i < 25; i++) {
			land += infinite.ocean(x * 320 + 32 + 64 * (i % 5), y * 320 + 32 + 64 * (i / 5)) == Sea::None ? 1 : 0;
		}
		if (land >= 15) {
			return x == rx && y == ry;
		}
	}
	return false;
}

std::optional<dungeon::Ford> dungeon::FindFord(worldgen::Infinite& infinite, const Places& places) {
	using namespace worldgen;
	// (No land with a cave : nothing to walk to, no search (a land with a cave on an island : the search would go over all its reach, 14 s))
	auto caves = false;
	for (auto land = 0; land < borders::LandCount(); land++) {
		caves = caves || IsCave(land);
	}
	if (!caves) {
		return std::nullopt;
	}
	const auto [vi, vj] = infinite.start();
	const auto* village = infinite.village(vi, vj);
	const auto from = village != nullptr ? village->v.center : Block{ Center, Center };
	const auto home = RegionOf(from.first, from.second);
	using Node = std::pair<int, int>;
	const auto start = Node{ FloorDiv(from.first, Step), FloorDiv(from.second, Step) };
	auto moats = std::map<Cell2, std::optional<Block>>{};
	auto wetness = std::map<Node, bool>{};
	const auto wet = [&](const Node& n) {
		const auto found = wetness.find(n);
		return found != wetness.end() ? found->second : wetness.emplace(n, Wet(infinite, n.first * Step, n.second * Step)).first->second;
	};
	// On the land from a step to the next
	const auto dry = [&](const Node& a, const Node& b) {
		for (auto k = 4; k < Step; k += 4) {
			if (Wet(infinite, a.first * Step + (b.first - a.first) * k, a.second * Step + (b.second - a.second) * k)) {
				return false;
			}
		}
		return !wet(b);
	};
	// The nearest to walk to ; on the land alone, else through the water, the least of it
	auto before = std::map<Node, Node>{};
	const auto search = [&](const bool water) -> std::optional<Node> {
		auto cost = std::map<Node, int>{ { start, 0 } };
		before.clear();
		auto queue = std::priority_queue<std::tuple<int, int, int>, std::vector<std::tuple<int, int, int>>, std::greater<>>{};
		queue.emplace(0, start.first, start.second);
		const auto reach = FordReach * Region / Step;
		while (!queue.empty()) {
			const auto [c, x, y] = queue.top();
			queue.pop();
			if (c > cost.at({ x, y })) {
				continue;
			}
			const auto region = RegionOf(x * Step, y * Step);
				// (Beside its entrance : the middle of its moat)
		if (region != home && IsCave(places.at(infinite, region.first, region.second, home))) {
			auto found = moats.find(region);
			if (found == moats.end()) {
				found = moats.emplace(region, MoatOf(infinite, places, region.first, region.second)).first;
			}
			if (found->second && std::abs(x * Step - found->second->first) <= Step && std::abs(y * Step - found->second->second) <= Step && !wet({ x, y })) {
				return Node{ x, y };
			}
		}
		for (const auto& [dx, dy] : { Node{ 1, 0 }, Node{ -1, 0 }, Node{ 0, 1 }, Node{ 0, -1 } }) {
				const auto n = Node{ x + dx, y + dy };
				if (std::abs(n.first - start.first) > reach || std::abs(n.second - start.second) > reach) {
					continue;
				}
				const auto land = dry({ x, y }, n);
				if (!land && !water) {
					continue;
				}
				const auto next = c + (land ? 1 : WaterCost);
				const auto found = cost.find(n);
				if (found == cost.end() || next < found->second) {
					cost[n] = next;
					before[n] = { x, y };
					queue.emplace(next, n.first, n.second);
				}
			}
		}
		return std::nullopt;
	};
	if (search(false)) {
		return Ford{};
	}
	const auto end = search(true);
	if (!end) {
		return std::nullopt;
	}
	auto ford = Ford{};
	ford.end = { end->first * Step, end->second * Step };
	ford.region = RegionOf(ford.end.first, ford.end.second);
	const auto half = FordWidth / 2;
	for (auto n = *end; n != start;) {
		const auto to = before.at(n);
		ford.way.emplace_back(n.first * Step, n.second * Step);
		// From a step to the next : a band, where there is water
		for (auto k = 0; k <= Step; k++) {
			const auto cx = n.first * Step + (to.first - n.first) * k;
			const auto cy = n.second * Step + (to.second - n.second) * k;
			for (auto dy = -half; dy <= half; dy++) {
				for (auto dx = -half; dx <= half; dx++) {
					const auto key = Key(cx + dx, cy + dy);
					if (ford.sand.count(key) == 0 && Wet(infinite, cx + dx, cy + dy)) {
						ford.sand.insert(key);
						ford.water++;
					}
				}
			}
		}
		n = to;
	}
	return ford;
}
