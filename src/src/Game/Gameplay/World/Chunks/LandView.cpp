#include "LandView.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include "../Generation/Noise.h"
#include "../Generation/Infinite.h"
#include "ChunkImages.h"
#include "../MapNames.h"
#include "../Sizes.h"
#include "Base/IO/Assets.h"

using chunks::LandView;

namespace {
	constexpr auto Chunk = units::ChunkBlocks;
	constexpr auto Tile = units::BlockPixels;
	constexpr auto Part = Tile / LandView::Scale;
	std::uint32_t Colour(const std::uint8_t* p) { return (static_cast<std::uint32_t>(p[0]) << 16U) | (static_cast<std::uint32_t>(p[1]) << 8U) | p[2]; }
	constexpr std::uint32_t White = 0xFFFFFF, Key = 0xBE97FF;
	std::vector<std::uint8_t> File(const std::string& path) {
		const auto file = ska::Assets::read(path);
		return file ? std::vector<std::uint8_t>(file->begin(), file->end()) : std::vector<std::uint8_t>{};
	}
	float Smooth(const float a, const float b, const float x) {
		const auto t = std::clamp((x - a) / (b - a), 0.F, 1.F);
		return t * t * (3.F - 2.F * t);
	}
}

LandView::LandView(std::string folder, const std::string& corr, const std::pair<int, int> middle, const Season season) :
	m_folder(std::move(folder)),
	m_corr(worldgen::ReadPng(corr)),
	m_left(middle.first - Width / 2),
	m_top(middle.second - Height / 2),
	m_season(season),
	m_colours(Width * Scale, Height * Scale, 176, 190, 204) {
	for (auto cy = worldgen::FloorDiv(m_top, Chunk); cy <= worldgen::FloorDiv(m_top + Height - 1, Chunk); cy++) {
		for (auto cx = worldgen::FloorDiv(m_left, Chunk); cx <= worldgen::FloorDiv(m_left + Width - 1, Chunk); cx++) {
			m_chunks.emplace_back(cx, cy);
		}
	}
	for (auto y = 0; y < m_corr.height; y++) {
		for (auto x = 0; x < m_corr.width; x++) {
			m_cells.push_back({ Colour(m_corr.at(x, y)), { x, y } });
		}
	}
	std::sort(m_cells.begin(), m_cells.end());
}

bool LandView::step() {
	if (!ready()) {
		const auto [cx, cy] = m_chunks[m_next++];
		m_missing += draw(cx, cy) ? 0 : 1;
	}
	return ready();
}

bool LandView::draw(const int cx, const int cy) {
	const auto name = mapnames::Chunk(cx, cy);
	const auto base = m_folder + name + "/" + name;
	// Its chipset : by its name, beside the world
	auto ini = ska::Assets::stream(base + ".ini");
	auto chipset = std::string{};
	for (auto line = std::string{}; std::getline(ini, line);) {
		if (line.rfind("file=", 0) == 0 && chipset.empty()) {
			chipset = line.substr(line.rfind('/') + 1);
			chipset.erase(chipset.find_last_not_of("\r\n ") + 1);
		}
	}
	if (chipset.empty()) {
		return false;
	}
	try {
		auto tiles = worldgen::DecodePng(File(m_folder + "Chipsets/" + chipset));
		Paint(tiles, m_season);
		for (const auto* layer : { "", "M", "T" }) {
			const auto map = DecodeBmp(File(base + layer + ".bmp"));
			for (auto by = 0; by < std::min(Chunk, map.height); by++) {
				for (auto bx = 0; bx < std::min(Chunk, map.width); bx++) {
					const auto px = (cx * Chunk + bx - m_left) * Scale, py = (cy * Chunk + by - m_top) * Scale;
					const auto colour = Colour(map.at(bx, by));
					if (px < 0 || py < 0 || px >= m_colours.width || py >= m_colours.height || (colour == White && *layer != 0)) {
						continue;
					}
					const auto found = std::lower_bound(m_cells.begin(), m_cells.end(), std::make_pair(colour, std::make_pair(-1, -1)));
					if (found == m_cells.end() || found->first != colour || (found->second.first + 1) * Tile > tiles.width || (found->second.second + 1) * Tile > tiles.height) {
						continue;
					}
					for (auto y = 0; y < Scale; y++) {
						for (auto x = 0; x < Scale; x++) {
							// (The mean of its pixels, but those not drawn)
							auto sum = std::array<int, 3>{};
							auto count = 0;
							for (auto v = 0; v < Part; v++) {
								const auto* p = tiles.at(found->second.first * Tile + x * Part, found->second.second * Tile + y * Part + v);
								for (auto u = 0; u < Part; u++, p += 3) {
									if (Colour(p) != Key) {
										sum = { sum[0] + p[0], sum[1] + p[1], sum[2] + p[2] };
										count++;
									}
								}
							}
							if (count == 0) {
								continue;
							}
							auto* to = m_colours.at(px + x, py + y);
							constexpr auto All = Part * Part;
							for (auto n = std::size_t{ 0 }; n < 3; n++) {
								to[n] = static_cast<std::uint8_t>((to[n] * (All - count) + sum[n]) / All);
							}
						}
					}
				}
			}
		}
	} catch (std::exception&) {
		return false;
	}
	return true;
}

worldgen::RgbImage LandView::shown(const Painted& painted) const {
	auto image = m_colours;
	const auto light = [this](const int x, const int y) {
		const auto* p = m_colours.at(std::clamp(x, 0, m_colours.width - 1), std::clamp(y, 0, m_colours.height - 1));
		return (static_cast<float>(p[0]) * 0.3F + static_cast<float>(p[1]) * 0.59F + static_cast<float>(p[2]) * 0.11F) / 255.F;
	};
	for (auto py = 0; py < image.height; py++) {
		for (auto px = 0; px < image.width; px++) {
			const auto bx = static_cast<float>(m_left) + static_cast<float>(px) / Scale, by = static_cast<float>(m_top) + static_cast<float>(py) / Scale;
			const auto soak = static_cast<float>(worldgen::H01((m_left * Scale + px) / 4, (m_top * Scale + py) / 4, 7100)) - 0.5F;
			const auto k = Smooth(0.3F, 0.7F, painted.at(bx, by) + soak * 0.3F);
			auto* p = image.at(px, py);
			float c[3] = { static_cast<float>(p[0]), static_cast<float>(p[1]), static_cast<float>(p[2]) };
			if (k < 1.F) {
				// The sketch of Shaders/paper : the lines where the light changes, the dark parts washed, on the sheet
				const auto l = light(px, py);
				const auto gx = light(px + 1, py) - light(px - 1, py), gy = light(px, py + 1) - light(px, py - 1);
				const auto line = std::max(Smooth(0.10F, 0.34F, std::sqrt(gx * gx + gy * gy)), 0.85F * Smooth(0.26F, 0.12F, l));
				const auto hatch = std::fmod(static_cast<float>(px + py) / 9.F, 1.F) > 0.72F ? Smooth(0.5F, 0.3F, l) * 0.35F : 0.F;
				const auto wash = 0.80F + 0.20F * Smooth(0.15F, 0.75F, l);
				const auto ink = std::clamp(std::max(line * 0.8F, hatch), 0.F, 1.F);
				constexpr float Sheet[] = { 236.F, 222.F, 194.F }, Ink[] = { 51.F, 43.F, 36.F };
				for (auto n = 0; n < 3; n++) {
					const auto sketch = Sheet[n] * wash * (1.F - ink) + Ink[n] * ink;
					c[n] = sketch * (1.F - k) + c[n] * k;
				}
			}
			// (The haze of the height, thicker away from under the tower)
			const auto dx = static_cast<float>(px) / static_cast<float>(image.width) - 0.5F, dy = static_cast<float>(py) / static_cast<float>(image.height) - 0.5F;
			const auto haze = std::min(0.55F, 0.16F + 1.2F * (dx * dx + dy * dy));
			constexpr float Haze[] = { 176.F, 190.F, 212.F };
			for (auto n = 0; n < 3; n++) {
				p[n] = static_cast<std::uint8_t>(std::clamp(c[n] * (1.F - haze) + Haze[n] * haze, 0.F, 255.F));
			}
		}
	}
	return image;
}
