#include "Moat.h"
#include <algorithm>
#include <cstdlib>
#include "../Generation/Noise.h"
#include "../Generation/Region.h"
#include "Ford.h"
#include "Places.h"
#include "Layout.h"

std::string dungeon::MoatFile(const int rx, const int ry) {
	return "moat_" + std::to_string(rx) + "_" + std::to_string(ry) + ".txt";
}

bool dungeon::CaveRegion(worldgen::Infinite& plain, const Places& places, const int rx, const int ry) {
	constexpr auto Cave = 3;
	const auto [i, j] = plain.start();
	const auto* village = plain.village(i, j);
	const auto from = village != nullptr ? village->v.center : worldgen::Block{ worldgen::Center, worldgen::Center };
	const auto home = worldgen::RegionOf(from.first, from.second);
	return places.at(plain, rx, ry, home) == Cave;
}

std::optional<worldgen::Block> dungeon::MoatOf(worldgen::Infinite& plain, const Places& places, const int rx, const int ry) {
	using namespace worldgen;
	if (!CaveRegion(plain, places, rx, ry)) {
		return std::nullopt;
	}
	constexpr auto Margin = 40;
	constexpr auto Tries = 400;
	const auto seed = plain.seed();
	for (auto k = 0; k < Tries; k++) {
		const auto x = rx * Region + Margin + static_cast<int>(H01(rx * 1000 + k, ry, seed + 820) * (Region - 2 * Margin));
		const auto y = ry * Region + Margin + static_cast<int>(H01(rx * 1000 + k, ry, seed + 821) * (Region - 2 * Margin));
		// (Not on the edge of a chunk : its entrance and what is around are of one chunk)
		const auto lx = FloorMod(x, Chunk), ly = FloorMod(y, Chunk);
		if (lx < 4 || lx > Chunk - 5 || ly < 5 || ly > Chunk - 5) {
			continue;
		}
		auto ok = true;
		for (auto dy = -MoatGround - 3; dy <= MoatGround + 3 && ok; dy += 2) {
			for (auto dx = -MoatGround - 3; dx <= MoatGround + 3 && ok; dx += 2) {
				ok = plain.ocean(x + dx, y + dy) == Sea::None && plain.height(x + dx, y + dy) >= 0.42;
			}
		}
		for (auto dy = -MoatGround - 1; dy <= MoatGround + 1 && ok; dy++) {
			for (auto dx = -MoatGround - 1; dx <= MoatGround + 1 && ok; dx++) {
				ok = !plain.onRoad(x + dx, y + dy);
			}
		}
		for (const auto dy : { -24, 0, 24 }) {
			for (const auto dx : { -24, 0, 24 }) {
				const auto* v = ok ? plain.villageOf(x + dx, y + dy) : nullptr;
				ok = ok && (v == nullptr || std::max(std::abs(v->v.center.first - x), std::abs(v->v.center.second - y)) > 52);
			}
		}
		if (ok) {
			return Block{ x, y };
		}
	}
	return std::nullopt;
}

std::optional<worldgen::Pond> dungeon::LakeSite(worldgen::Infinite& plain, const int rx, const int ry, const std::function<bool(int, int)>& keep) {
	using namespace worldgen;
	constexpr auto Margin = 48;
	constexpr auto Tries = 120;
	const auto seed = plain.seed();
	for (auto k = 0; k < Tries; k++) {
		const auto x = rx * Region + Margin + static_cast<int>(H01(rx * 1000 + k, ry, seed + 840) * (Region - 2 * Margin));
		const auto y = ry * Region + Margin + static_cast<int>(H01(rx * 1000 + k, ry, seed + 841) * (Region - 2 * Margin));
		// (Its islet in the middle of a chunk : the mouth and the block before it of one chunk)
		const auto lx = FloorMod(x, Chunk), ly = FloorMod(y, Chunk);
		if (lx < 4 || lx > Chunk - 5 || ly < 5 || ly > Chunk - 5) {
			continue;
		}
		auto ok = true;
		for (auto dy = -LakeGround - 3; dy <= LakeGround + 3 && ok; dy += 3) {
			for (auto dx = -LakeGround - 3; dx <= LakeGround + 3 && ok; dx += 3) {
				ok = plain.ocean(x + dx, y + dy) == Sea::None && plain.height(x + dx, y + dy) >= 0.42 && keep(x + dx, y + dy);
			}
		}
		for (auto dy = -LakeGround - 1; dy <= LakeGround + 1 && ok; dy++) {
			for (auto dx = -LakeGround - 1; dx <= LakeGround + 1 && ok; dx++) {
				ok = !plain.onRoad(x + dx, y + dy);
			}
		}
		for (const auto dy : { -30, 0, 30 }) {
			for (const auto dx : { -30, 0, 30 }) {
				const auto* v = ok ? plain.villageOf(x + dx, y + dy) : nullptr;
				ok = ok && (v == nullptr || std::max(std::abs(v->v.center.first - x), std::abs(v->v.center.second - y)) > 60);
			}
		}
		if (ok) {
			return Pond{ Block{ x, y }, LakeIsland, LakeWater, LakeGround };
		}
	}
	return std::nullopt;
}

std::optional<worldgen::Block> dungeon::HoleSite(worldgen::Infinite& plain, const int rx, const int ry, const std::function<bool(int, int)>& keep) {
	using namespace worldgen;
	constexpr auto Margin = 40;
	constexpr auto Tries = 120;
	const auto seed = plain.seed();
	for (auto k = 0; k < Tries; k++) {
		const auto x = rx * Region + Margin + static_cast<int>(H01(rx * 1000 + k, ry, seed + 990) * (Region - 2 * Margin));
		const auto y = ry * Region + Margin + static_cast<int>(H01(rx * 1000 + k, ry, seed + 991) * (Region - 2 * Margin));
		auto ok = true;
		for (auto dy = -HoleRadius; dy <= HoleRadius && ok; dy += 2) {
			for (auto dx = -HoleRadius; dx <= HoleRadius && ok; dx += 2) {
				// (Flat : the ground level 0 there, the heart reached on foot : Terrain::cell, its terraces and its plateaus)
				const auto h = plain.height(x + dx, y + dy);
				const auto a = plain.relief(x + dx, y + dy);
				const auto m = (h - 0.43) * 14 * a + 1.2 * a * (Fbm((x + dx) / 7.0, (y + dy) / 7.0, seed + 330, 2) - 0.5);
				const auto core = std::abs(dx) <= HoleCore + 2 && std::abs(dy) <= HoleCore + 2;
				const auto flat = !core || (m < 0.9 && (h <= 0.47 || Fbm((x + dx) / 15.0, (y + dy) / 15.0, seed + 60, 3) <= 0.6));
				ok = plain.ocean(x + dx, y + dy) == Sea::None && h >= 0.43 && flat && !plain.onRoad(x + dx, y + dy) && keep(x + dx, y + dy);
			}
		}
		for (const auto dy : { -24, 0, 24 }) {
			for (const auto dx : { -24, 0, 24 }) {
				const auto* v = ok ? plain.villageOf(x + dx, y + dy) : nullptr;
				ok = ok && (v == nullptr || std::max(std::abs(v->v.center.first - x), std::abs(v->v.center.second - y)) > 50);
			}
		}
		if (ok) {
			return Block{ x, y };
		}
	}
	return std::nullopt;
}
