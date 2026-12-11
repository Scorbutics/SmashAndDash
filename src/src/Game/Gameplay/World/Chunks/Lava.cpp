#include "Lava.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <tuple>
#include "../Sizes.h"
#include "Season.h"

namespace {
	constexpr int Tile = units::BlockPixels;
	constexpr std::uint8_t Key[3] = { 190, 151, 255 };
	std::uint32_t ColourKey(const std::uint8_t* p) {
		return (static_cast<std::uint32_t>(p[0]) << 16) | (static_cast<std::uint32_t>(p[1]) << 8) | p[2];
	}
	// The rim of cooled rock toward the ground ; the glow along the lava
	constexpr std::uint8_t Rim[3] = { 58, 50, 64 };
	constexpr std::uint8_t RimLight[3] = { 92, 80, 96 };
	constexpr std::uint8_t Glow[3] = { 255, 150, 52 };
	constexpr std::uint8_t Bank[3] = { 96, 84, 74 };
	constexpr std::uint8_t BankLight[3] = { 142, 128, 112 };

	void AddRow(worldgen::RgbImage& image, const int size, const std::uint8_t value) {
		if (image.width == 0) {
			return;
		}
		image.height += size;
		image.rgb.resize(static_cast<std::size_t>(image.width) * static_cast<std::size_t>(image.height) * 3, value);
	}

	// How far a pixel of a cell is inside, from its sides toward the ground ("open" : a bit a side, up, right, down, left), wavy
	float Inside(const int open, const int x, const int y) {
		const auto wave = [](const int along, const float phase) { return 4.F + 2.F * std::sin(static_cast<float>(along) * 6.2831853F / 24.F + phase); };
		auto inside = 99.F;
		if ((open & 1) != 0) { inside = std::min(inside, static_cast<float>(y) - wave(x, 0.F)); }
		if ((open & 2) != 0) { inside = std::min(inside, static_cast<float>(Tile - 1 - x) - wave(y, 1.7F)); }
		if ((open & 4) != 0) { inside = std::min(inside, static_cast<float>(Tile - 1 - y) - wave(x, 3.1F)); }
		if ((open & 8) != 0) { inside = std::min(inside, static_cast<float>(x) - wave(y, 4.6F)); }
		// (Its corners out rounded : two sides open beside each other, an arc between them)
		constexpr auto Round = static_cast<float>(Tile) * 0.55F;
		for (const auto [vertical, horizontal] : { std::pair{ 1, 2 }, std::pair{ 4, 2 }, std::pair{ 4, 8 }, std::pair{ 1, 8 } }) {
			if ((open & vertical) == 0 || (open & horizontal) == 0) {
				continue;
			}
			const auto cx = horizontal == 2 ? static_cast<float>(Tile - 1) - Round : Round;
			const auto cy = vertical == 1 ? Round : static_cast<float>(Tile - 1) - Round;
			const auto dx = horizontal == 2 ? static_cast<float>(x) - cx : cx - static_cast<float>(x);
			const auto dy = vertical == 1 ? cy - static_cast<float>(y) : static_cast<float>(y) - cy;
			if (dx > 0.F && dy > 0.F) {
				inside = std::min(inside, Round - std::hypot(dx, dy) - 4.F);
			}
		}
		return inside;
	}
}

int chunks::Lava(Images& images, const worldgen::RgbImage& corr, const LavaTextures& textures, const std::function<LavaKind(int, int)>& kind,
	const int originX, const int originY) {
	auto& chipset = images.image[Chipset];
	auto& middle = images.image[Middle];
	const auto perRow = chipset.width / Tile;
	const auto first = chipset.height / Tile;
	if (chipset.height == 0 || perRow == 0 || images.image[Collisions].height != first || corr.width < perRow || middle.width == 0
		|| std::any_of(textures.begin(), textures.end(), [](const worldgen::RgbImage* t) { return t == nullptr || t->width != 2 * Tile || t->height != 2 * Tile; })) {
		return 0;
	}
	// The cells used (the texture, textureOf ; the sides toward the ground, or toward the crust ; the quarter), in their order of first use
	auto cells = std::map<std::tuple<int, int, int>, int>{};
	auto count = 0;
	// (The stream is not drawn over the water : a volcano on an island, its arc flooded all the same)
	auto cellOf = std::map<std::uint32_t, std::pair<int, int>>{};
	for (auto y = 0; y < corr.height; y++) {
		for (auto x = 0; x < corr.width; x++) {
			cellOf.emplace(ColourKey(corr.at(x, y)), std::make_pair(x, y));
		}
	}
	const auto& ground = images.image[Ground];
	const auto water = [&](const int x, const int y) {
		if (x < 0 || y < 0 || x >= ground.width || y >= ground.height) {
			return false;
		}
		const auto found = cellOf.find(ColourKey(ground.at(x, y)));
		return found != cellOf.end() && WaterCell(found->second.first, found->second.second);
	};
	const auto kindOf = [&](const int x, const int y) {
		const auto k = kind(x, y);
		return (k == LavaKind::Stream || k == LavaKind::Bed) && water(x, y) ? LavaKind::None : k;
	};
	const auto isMolten = [](const LavaKind k) { return k == LavaKind::Molten || k == LavaKind::Pool; };
	const auto isCrust = [](const LavaKind k) { return k == LavaKind::Crust || k == LavaKind::Rim; };
	// (Its texture : 0 the lava, 1 the crust, 2 the stream, 3 its bed ; 4 the lava amid its crust only, the crust past its edge)
	const auto textureOf = [&](const LavaKind k) { return isMolten(k) ? 0 : isCrust(k) ? 1 : k == LavaKind::Stream ? 2 : 3; };
	for (auto y = 0; y < middle.height; y++) {
		for (auto x = 0; x < middle.width; x++) {
			const auto k = kindOf(x, y);
			if (k == LavaKind::None) {
				continue;
			}
			const LavaKind around[4] = { kindOf(x, y - 1), kindOf(x + 1, y), kindOf(x, y + 1), kindOf(x - 1, y) };
			auto open = 0;
			auto which = textureOf(k);
			for (auto side = 0; side < 4; side++) {
				open += around[side] == LavaKind::None ? 1 << side : 0;
			}
			if (isMolten(k) && open == 0) {
				for (auto side = 0; side < 4; side++) {
					open += isCrust(around[side]) ? 1 << side : 0;
				}
				which = open != 0 ? 4 : which;
			}
			const auto quarter = (((originX + x) % 2 + 2) % 2) + 2 * (((originY + y) % 2 + 2) % 2);
			const auto cell = cells.emplace(std::make_tuple(which, open, quarter), static_cast<int>(cells.size())).first->second;
			const auto row = first + cell / perRow;
			if (row >= corr.height) {
				continue;
			}
			std::copy(corr.at(cell % perRow, row), corr.at(cell % perRow, row) + 3, middle.at(x, y));
			count++;
		}
	}
	if (count == 0) {
		return 0;
	}
	const auto rows = (static_cast<int>(cells.size()) + perRow - 1) / perRow;
	AddRow(chipset, rows * Tile, 0);
	AddRow(images.image[Collisions], rows, 255);
	AddRow(images.image[Properties], rows, 0);
	auto& mask = images.image[Mask];
	AddRow(mask, 4 * rows, 0);
	for (const auto& [what, cell] : cells) {
		const auto [which, open, quarter] = what;
		const auto& texture = *textures[static_cast<std::size_t>(which == 4 ? 0 : which)];
		const auto molten = which == 0 || which == 4;
		// (The banks of the stream : stones)
		const auto* rim = which == 2 || which == 3 ? Bank : Rim;
		const auto* rimLight = which == 2 || which == 3 ? BankLight : RimLight;
		const auto cx = cell % perRow, cy = first + cell / perRow;
		const auto qx = (quarter % 2) * Tile, qy = (quarter / 2) * Tile;
		for (auto y = 0; y < Tile; y++) {
			for (auto x = 0; x < Tile; x++) {
				const auto inside = Inside(open, x, y);
				const std::uint8_t* from = texture.at(qx + x, qy + y);
				if (inside < 0.F) {
					from = which == 4 ? textures[1]->at(qx + x, qy + y) : Key;
				} else if (inside < 1.5F) {
					from = rim;
				} else if (inside < 3.F) {
					from = rimLight;
				} else if (inside < 4.F && molten) {
					from = Glow;
				}
				std::copy(from, from + 3, chipset.at(cx * Tile + x, cy * Tile + y));
			}
		}
		// The lava : a wall all over ; its crust, the stream and its bed walked on (the ground under is flat)
		if (molten) {
			std::fill(images.image[Collisions].at(cx, cy), images.image[Collisions].at(cx, cy) + 3, 0);
			if (mask.width >= (cx + 1) * 4) {
				for (auto y = 0; y < 4; y++) {
					std::fill(mask.at(cx * 4, cy * 4 + y), mask.at(cx * 4, cy * 4 + y) + 12, 255);
				}
			}
		}
	}
	return count;
}
