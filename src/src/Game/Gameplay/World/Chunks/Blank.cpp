#include "Blank.h"
#include <algorithm>
#include <cstdint>
#include <map>

namespace {
	constexpr int Tile = 48;
	constexpr unsigned char Empty[3] = { 255, 255, 255 };

	void AddRow(worldgen::RgbImage& image, const int size, const std::uint8_t value) {
		if (image.width == 0) {
			return;
		}
		image.height += size;
		image.rgb.resize(static_cast<std::size_t>(image.width) * static_cast<std::size_t>(image.height) * 3, value);
	}

	std::uint32_t Key(const std::uint8_t* p) {
		return static_cast<std::uint32_t>(p[0]) << 16U | static_cast<std::uint32_t>(p[1]) << 8U | p[2];
	}
}

int chunks::Blank(Images& images, const worldgen::RgbImage& corr, const std::function<bool(int, int)>& paper) {
	auto& chipset = images.image[Chipset];
	auto& ground = images.image[Ground];
	const auto perRow = chipset.width / Tile;
	const auto firstRow = chipset.height / Tile;
	if (chipset.height == 0 || perRow == 0 || images.image[Collisions].height != firstRow || corr.width < perRow) {
		return 0;
	}
	// The cell of each colour of the map (corr : the colour of each cell)
	auto cellOf = std::map<std::uint32_t, std::pair<int, int>>{};
	for (auto y = 0; y < corr.height; y++) {
		for (auto x = 0; x < corr.width; x++) {
			cellOf.emplace(Key(corr.at(x, y)), std::make_pair(x, y));
		}
	}
	// The cells of the ground of the paper, and their solid copy (their order of first use)
	auto copyOf = std::map<std::pair<int, int>, int>{};
	auto blocks = std::vector<std::pair<int, int>>{};
	for (auto y = 0; y < ground.height; y++) {
		for (auto x = 0; x < ground.width; x++) {
			if (!paper(x, y)) {
				continue;
			}
			const auto found = cellOf.find(Key(ground.at(x, y)));
			if (found == cellOf.end() || found->second.second >= firstRow) {
				continue;
			}
			const auto copy = copyOf.emplace(found->second, static_cast<int>(copyOf.size())).first->second;
			const auto row = firstRow + copy / perRow;
			if (row >= corr.height) {
				continue;
			}
			blocks.emplace_back(x, y);
			std::copy(corr.at(copy % perRow, row), corr.at(copy % perRow, row) + 3, ground.at(x, y));
		}
	}
	if (blocks.empty()) {
		return 0;
	}
	const auto rows = (static_cast<int>(copyOf.size()) + perRow - 1) / perRow;
	AddRow(chipset, Tile * rows, 0);
	AddRow(images.image[Collisions], rows, 255);
	AddRow(images.image[Properties], rows, 0);
	auto& mask = images.image[Mask];
	AddRow(mask, 4 * rows, 0);
	for (const auto& [cell, copy] : copyOf) {
		const auto cx = copy % perRow, cy = firstRow + copy / perRow;
		for (auto y = 0; y < Tile; y++) {
			std::copy(chipset.at(cell.first * Tile, cell.second * Tile + y), chipset.at(cell.first * Tile, cell.second * Tile + y) + Tile * 3, chipset.at(cx * Tile, cy * Tile + y));
		}
		std::fill(images.image[Collisions].at(cx, cy), images.image[Collisions].at(cx, cy) + 3, 0);
		if (mask.width >= (cx + 1) * 4) {
			for (auto y = 0; y < 4; y++) {
				std::fill(mask.at(cx * 4, cy * 4 + y), mask.at(cx * 4, cy * 4 + y) + 12, 255);
			}
		}
	}
	// Nothing stands on the paper
	for (const auto& [x, y] : blocks) {
		for (const auto layer : { Middle, Top }) {
			auto& image = images.image[layer];
			if (x < image.width && y < image.height) {
				std::copy(Empty, Empty + 3, image.at(x, y));
			}
		}
	}
	return static_cast<int>(blocks.size());
}

int chunks::Obstacle(Images& images, const worldgen::RgbImage& corr, const worldgen::RgbImage& drawing, const std::function<bool(int, int)>& there) {
	auto& chipset = images.image[Chipset];
	auto& middle = images.image[Middle];
	const auto row = chipset.height / Tile;
	if (chipset.height == 0 || drawing.width != Tile || drawing.height != Tile || images.image[Collisions].height != row || row >= corr.height || middle.width == 0) {
		return 0;
	}
	auto count = 0;
	for (auto y = 0; y < middle.height; y++) {
		for (auto x = 0; x < middle.width; x++) {
			if (there(x, y)) {
				std::copy(corr.at(0, row), corr.at(0, row) + 3, middle.at(x, y));
				count++;
			}
		}
	}
	if (count == 0) {
		return 0;
	}
	AddRow(chipset, Tile, 0);
	for (auto y = 0; y < Tile; y++) {
		std::copy(drawing.at(0, y), drawing.at(0, y) + Tile * 3, chipset.at(0, row * Tile + y));
	}
	AddRow(images.image[Collisions], 1, 255);
	std::fill(images.image[Collisions].at(0, row), images.image[Collisions].at(0, row) + 3, 0);
	AddRow(images.image[Properties], 1, 0);
	auto& mask = images.image[Mask];
	AddRow(mask, 4, 0);
	if (mask.width >= 4) {
		for (auto y = 0; y < 4; y++) {
			std::fill(mask.at(0, row * 4 + y), mask.at(0, row * 4 + y) + 12, 255);
		}
	}
	return count;
}

worldgen::RgbImage chunks::CellOfSheet(const worldgen::RgbImage& sheet) {
	auto cell = worldgen::RgbImage{ Tile, Tile };
	if (sheet.width < Frame || sheet.height < Frame) {
		return {};
	}
	// (Nearest : the colour key stays a key, never blended with the drawing)
	for (auto y = 0; y < Tile; y++) {
		for (auto x = 0; x < Tile; x++) {
			const auto* from = sheet.at(x * Frame / Tile, y * Frame / Tile);
			std::copy(from, from + 3, cell.at(x, y));
		}
	}
	return cell;
}

int chunks::Floor(Images& images, const worldgen::RgbImage& corr, const worldgen::RgbImage& drawing, const int column, const int row, const std::function<bool(int, int)>& there,
	const bool solid) {
	auto& chipset = images.image[Chipset];
	auto& ground = images.image[Ground];
	const auto added = chipset.height / Tile;
	if (chipset.height == 0 || drawing.width != Tile || drawing.height != Tile || images.image[Collisions].height != added || added >= corr.height
		|| (column + 1) * Tile > chipset.width || (row + 1) * Tile > chipset.height) {
		return 0;
	}
	auto count = 0;
	for (auto y = 0; y < ground.height; y++) {
		for (auto x = 0; x < ground.width; x++) {
			if (!there(x, y)) {
				continue;
			}
			std::copy(corr.at(0, added), corr.at(0, added) + 3, ground.at(x, y));
			for (const auto layer : { Middle, Top }) {
				auto& image = images.image[layer];
				if (x < image.width && y < image.height) {
					std::copy(Empty, Empty + 3, image.at(x, y));
				}
			}
			count++;
		}
	}
	if (count == 0) {
		return 0;
	}
	AddRow(chipset, Tile, 0);
	constexpr std::uint8_t Key[3] = { 190, 151, 255 };
	for (auto y = 0; y < Tile; y++) {
		for (auto x = 0; x < Tile; x++) {
			const auto* over = drawing.at(x, y);
			const auto keyed = over[0] == Key[0] && over[1] == Key[1] && over[2] == Key[2];
			const auto* from = keyed ? chipset.at(column * Tile + x, row * Tile + y) : over;
			std::copy(from, from + 3, chipset.at(x, added * Tile + y));
		}
	}
	AddRow(images.image[Collisions], 1, 255);
	AddRow(images.image[Properties], 1, 0);
	auto& mask = images.image[Mask];
	AddRow(mask, 4, 0);
	if (solid) {
		std::fill(images.image[Collisions].at(0, added), images.image[Collisions].at(0, added) + 3, 0);
		if (mask.width >= 4) {
			for (auto y = 0; y < 4; y++) {
				std::fill(mask.at(0, added * 4 + y), mask.at(0, added * 4 + y) + 12, 255);
			}
		}
	}
	return count;
}
