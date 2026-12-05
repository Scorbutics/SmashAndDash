#include "Season.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include "../Generation/Noise.h"
#include "../Sizes.h"

namespace {
	constexpr int Tile = units::BlockPixels;

	struct Hsv { float h, s, v; };
	Hsv ToHsv(const std::uint8_t* p) {
		const auto r = p[0] / 255.F, g = p[1] / 255.F, b = p[2] / 255.F;
		const auto high = std::max({ r, g, b }), low = std::min({ r, g, b });
		const auto d = high - low;
		auto h = 0.F;
		if (d > 0.F) {
			h = high == r ? (g - b) / d : high == g ? 2.F + (b - r) / d : 4.F + (r - g) / d;
			h *= 60.F;
			h += h < 0.F ? 360.F : 0.F;
		}
		return { h, high > 0.F ? d / high : 0.F, high };
	}
	void ToRgb(const Hsv& c, float* out) {
		const auto i = static_cast<int>(c.h / 60.F) % 6;
		const auto f = c.h / 60.F - std::floor(c.h / 60.F);
		const auto p = c.v * (1.F - c.s), q = c.v * (1.F - c.s * f), t = c.v * (1.F - c.s * (1.F - f));
		const float table[6][3] = { { c.v, t, p }, { q, c.v, p }, { p, c.v, t }, { p, q, c.v }, { t, p, c.v }, { c.v, p, q } };
		std::copy(table[i], table[i] + 3, out);
	}
	float Smooth(float from, float to, float x) {
		const auto t = std::clamp((x - from) / (to - from), 0.F, 1.F);
		return t * t * (3.F - 2.F * t);
	}
	// How green a colour is (the grass, the leaves), 0 .. 1
	float Green(const Hsv& c) {
		return Smooth(48.F, 62.F, c.h) * (1.F - Smooth(125.F, 150.F, c.h)) * Smooth(0.12F, 0.3F, c.s);
	}

	// A colour in a season (the summer : as it is)
	void Tint(chunks::Season season, const std::uint8_t* from, const Hsv& c, float* out) {
		const auto green = Green(c);
		auto target = c;
		switch (season) {
		case chunks::Season::Spring:
			// Fresher, brighter
			target.h = c.h + (124.F - c.h) * 0.5F;
			target.s = c.s * 0.78F;
			target.v = std::min(1.F, c.v * 1.09F);
			break;
		case chunks::Season::Autumn:
			// The light greens to gold, the deep ones to rust
			target.h = 10.F + 26.F * Smooth(0.35F, 0.85F, c.v);
			target.s = std::min(1.F, c.s * 1.02F);
			target.v = std::min(1.F, c.v * 1.04F);
			break;
		case chunks::Season::Winter:
			// Snow over it : what is light the whitest, its shades blue
			target.h = 208.F;
			target.s = 0.16F * (1.F - Smooth(0.45F, 0.85F, c.v));
			target.v = 0.5F + 0.47F * Smooth(0.2F, 0.8F, c.v);
			break;
		default: break;
		}
		auto painted = std::array<float, 3>{};
		ToRgb(target, painted.data());
		// The winter lays some snow on the rest too, thick on what is light and warm (sand, dry earth : a desert in winter is white too, its
		// peaks above all : no snow biome, the snow is the winter)
		const auto sand = (1.F - green) * Smooth(0.42F, 0.72F, c.v) * (c.h > 18.F && c.h < 75.F ? 1.F : 0.F);
		const auto snow = season == chunks::Season::Winter ? 0.22F * (1.F - green) + 0.58F * sand : 0.F;
		const float white[3] = { 0.93F, 0.96F, 1.F };
		for (auto k = 0; k < 3; k++) {
			const auto rest = from[k] / 255.F;
			out[k] = (rest * (1.F - green) + painted[static_cast<std::size_t>(k)] * green) * (1.F - snow) + white[k] * snow * (0.4F + 0.6F * c.v);
		}
	}
	void Ice(const Hsv& c, float* out) {
		ToRgb(Hsv{ 200.F, 0.10F + 0.16F * (1.F - c.v), 0.80F + 0.18F * Smooth(0.3F, 0.95F, c.v) }, out);
	}
}

chunks::Season chunks::NaturalSeason(int rx, int ry, std::int64_t seed, int startRx, int startRy) {
	if (rx == startRx && ry == startRy) {
		return Season::Spring;
	}
	return static_cast<Season>(std::min(SeasonCount - 1, static_cast<int>(worldgen::H01(rx, ry, seed + 900) * SeasonCount)));
}

namespace {
	// The wave of a border of seasons at a point of the world (blocks)
	float WaveAt(const double worldX, const double worldY, const std::int64_t salt) {
		return static_cast<float>(worldgen::ValueNoise(worldX / 23., worldY / 23., salt) + 0.5 * worldgen::ValueNoise(worldX / 9., worldY / 9., salt + 1) - 0.75) / 0.75F * chunks::Wave;
	}
}

chunks::SeasonMix chunks::ValleyMix(const int startX, const int startY, const std::int64_t seed, const double worldX, const double worldY) {
	constexpr auto Third = 2. * 3.14159265358979323846 / 3.;
	const auto dx = worldX - startX + WaveAt(worldX, worldY, 951), dy = worldY - startY + WaveAt(worldX, worldY, 961);
	const auto r = std::hypot(dx, dy);
	const auto share = [](const double before) { return Smooth(-Fade, Fade, static_cast<float>(before)); };
	const auto out = share(r - SpringCore);
	auto mix = SeasonMix{};
	mix[static_cast<std::size_t>(Season::Spring)] = 1.F - out;
	// Where it is in the turn, 0 .. 3 : the summer, the autumn, the winter
	auto t = (std::atan2(dy, dx) / Third) + worldgen::H01(startX, startY, seed + 950) * 3.;
	t -= std::floor(t / 3.) * 3.;
	const auto sector = std::min(2, static_cast<int>(t));
	const auto low = share((t - sector) * Third * r), high = share((sector + 1 - t) * Third * r);
	const auto put = [&mix](const int k, const float much) { mix[static_cast<std::size_t>(1 + (k + 3) % 3)] += much; };
	put(sector, out * (low + high - 1.F));
	put(sector - 1, out * (1.F - low));
	put(sector + 1, out * (1.F - high));
	return mix;
}

chunks::SeasonMix chunks::MixAt(const std::array<Season, 9>& around, const float x, const float y, const double worldX, const double worldY) {
	constexpr auto Side = 320.F;
	const auto wave = [worldX, worldY](const std::int64_t salt) { return WaveAt(worldX, worldY, salt); };
	const auto share = [](const float before) { return Smooth(-Fade, Fade, before); };
	const auto px = x + wave(931), py = y + wave(941);
	const float wx[3] = { share(-px), 1.F - share(-px) - share(px - Side), share(px - Side) };
	const float wy[3] = { share(-py), 1.F - share(-py) - share(py - Side), share(py - Side) };
	auto mix = SeasonMix{};
	for (auto j = 0; j < 3; j++) {
		for (auto i = 0; i < 3; i++) {
			mix[static_cast<std::size_t>(around[static_cast<std::size_t>(j * 3 + i)])] += wx[i] * wy[j];
		}
	}
	return mix;
}

chunks::Season chunks::Main(const SeasonMix& mix) {
	return static_cast<Season>(std::max_element(mix.begin(), mix.end()) - mix.begin());
}

chunks::ChunkSeasons chunks::SeasonsOf(const std::array<Season, 9>& around, const int lx, const int ly, const int originX, const int originY, const OwnMix& own) {
	auto result = ChunkSeasons{};
	const auto at = [&](const float x, const float y) {
		if (own) {
			if (const auto mix = own(originX + static_cast<double>(x), originY + static_cast<double>(y)); mix) {
				return *mix;
			}
		}
		return MixAt(around, static_cast<float>(lx * units::ChunkBlocks) + x, static_cast<float>(ly * units::ChunkBlocks) + y, originX + static_cast<double>(x), originY + static_cast<double>(y));
	};
	constexpr auto Line = units::ChunkBlocks + 1;
	auto corners = std::vector<SeasonMix>{};
	corners.reserve(Line * Line);
	auto sum = SeasonMix{};
	for (auto y = 0; y < Line; y++) {
		for (auto x = 0; x < Line; x++) {
			corners.push_back(at(static_cast<float>(x), static_cast<float>(y)));
			for (auto s = 0U; s < sum.size(); s++) {
				sum[s] += corners.back()[s];
			}
		}
	}
	result.base = Main(sum);
	result.blocks.reserve(units::ChunkBlocks * units::ChunkBlocks);
	for (auto y = 0; y < units::ChunkBlocks; y++) {
		for (auto x = 0; x < units::ChunkBlocks; x++) {
			result.blocks.push_back(Main(corners[static_cast<std::size_t>(y * Line + x)]));
		}
	}
	// Each one covers the ones before by its part of the sum so far
	auto before = std::vector<float>(corners.size());
	for (auto i = 0U; i < corners.size(); i++) {
		before[i] = corners[i][static_cast<std::size_t>(result.base)];
	}
	for (auto s = 0; s < SeasonCount; s++) {
		if (static_cast<Season>(s) == result.base || sum[static_cast<std::size_t>(s)] < 0.004F) {
			continue;
		}
		auto over = ChunkSeasons::Over{ static_cast<Season>(s), {} };
		over.weights.reserve(corners.size());
		for (auto i = 0U; i < corners.size(); i++) {
			const auto w = corners[i][static_cast<std::size_t>(s)];
			before[i] += w;
			over.weights.push_back(before[i] > 0.0001F ? static_cast<std::uint8_t>(std::lround(std::clamp(w / before[i], 0.F, 1.F) * 255.F)) : 0);
		}
		result.over.push_back(std::move(over));
	}
	return result;
}

bool chunks::WaterCell(int column, int row) {
	return (column < 6 && row < 4) || (column < 3 && row >= 4 && row < 8);
}

namespace {
	// The pixels x0 .. x1 - 1 of the rows y0 .. y1 - 1 of a chipset, in a season (not the summer)
	void PaintArea(worldgen::RgbImage& chipset, const chunks::Season season, const int x0, const int x1, const int y0, const int y1) {
		using chunks::SeasonCount;
		using chunks::WaterCell;
		// (The same colours come back all over : what each one becomes is kept, in its place by its bits)
		constexpr auto Bits = 15U;
		struct Known {
			std::uint32_t from = 0xFFFFFFFFU;
			std::array<std::uint8_t, 3> to{};
			bool blue = false;
		};
		// (A table a season, kept from a chunk to the next)
		static auto tables = std::array<std::vector<Known>, SeasonCount>{};
		auto& table = tables[static_cast<std::size_t>(season)];
		table.resize(std::size_t{ 1 } << Bits);
		for (auto y = y0; y < y1; y++) {
			for (auto x = x0; x < x1; x++) {
				auto* p = chipset.at(x, y);
				const auto colour = (static_cast<std::uint32_t>(p[0]) << 16U) | (static_cast<std::uint32_t>(p[1]) << 8U) | p[2];
				// The colour key stays
				if (colour == ((190U << 16U) | (151U << 8U) | 255U)) {
					continue;
				}
				auto& known = table[(colour * 2654435761U) >> (32U - Bits)];
				if (known.from != colour) {
					float out[3];
					const auto hsv = ToHsv(p);
					known.blue = hsv.h > 170.F && hsv.h < 240.F;
					Tint(season, p, hsv, out);
					known.from = colour;
					for (auto k = 0U; k < 3U; k++) {
						known.to[k] = static_cast<std::uint8_t>(std::clamp(out[k] * 255.F + 0.5F, 0.F, 255.F));
					}
					// (Never the colour key by chance)
					if (known.to[0] == 190 && known.to[1] == 151 && known.to[2] == 255) {
						known.to[0] = 189;
					}
				}
				// (The blue of the water cells stays)
				if (known.blue && WaterCell(x / Tile, y / Tile)) {
					continue;
				}
				std::copy(known.to.begin(), known.to.end(), p);
			}
		}
	}
}

void chunks::Paint(worldgen::RgbImage& chipset, const Season season, const int keepFrom, const int keepTo) {
	if (season == Season::Summer || chipset.width == 0) {
		return;
	}
	for (auto row = 0; row * Tile < chipset.height; row++) {
		if (row < keepFrom || row >= keepTo) {
			PaintArea(chipset, season, 0, chipset.width, row * Tile, std::min((row + 1) * Tile, chipset.height));
		}
	}
}

void chunks::PaintFrom(worldgen::RgbImage& chipset, const worldgen::RgbImage& read, const worldgen::RgbImage& ahead, const Season season, const int keepFrom, const int keepTo) {
	if (season == Season::Summer || chipset.width == 0) {
		return;
	}
	const auto same = chipset.width == read.width && ahead.width == read.width && ahead.height == read.height;
	for (auto row = 0; row * Tile < chipset.height; row++) {
		if (row >= keepFrom && row < keepTo) {
			continue;
		}
		const auto bottom = std::min((row + 1) * Tile, chipset.height);
		for (auto x = 0; x < chipset.width; x += Tile) {
			const auto right = std::min(x + Tile, chipset.width);
			const auto bytes = static_cast<std::size_t>(right - x) * 3;
			auto unchanged = same && bottom <= read.height;
			for (auto y = row * Tile; unchanged && y < bottom; y++) {
				unchanged = std::memcmp(chipset.at(x, y), read.at(x, y), bytes) == 0;
			}
			if (!unchanged) {
				PaintArea(chipset, season, x, right, row * Tile, bottom);
				continue;
			}
			for (auto y = row * Tile; y < bottom; y++) {
				std::memcpy(chipset.at(x, y), ahead.at(x, y), bytes);
			}
		}
	}
}

chunks::Images chunks::Prepare(const Files& files, const unsigned int seasons) {
	auto images = Decode(files);
	for (auto season = 0; images.error.empty() && season < SeasonCount; season++) {
		if ((seasons & (1U << season)) != 0 && static_cast<Season>(season) != Season::Summer) {
			auto& one = images.repainted.emplace_back(Repainted{ season, images.image[Chipset] });
			Paint(one.chipset, static_cast<Season>(season));
		}
	}
	return images;
}

namespace {
	// The bed : cracked earth, seamless ; "wet" : the sides beside deep water (bits : north, east, south, west)
	void DrawBed(worldgen::RgbImage& chipset, const int column, const int row, const int wet) {
		const auto near = [](int x, int y) {
			// The two nearest of a jittered lattice (4 x 4, wrapping) : the cracks are between its cells
			auto first = 1e9F, second = 1e9F;
			auto cell = 0;
			for (auto j = -1; j <= 4; j++) {
				for (auto i = -1; i <= 4; i++) {
					const auto wi = (i + 4) % 4, wj = (j + 4) % 4;
					const auto px = (static_cast<float>(i) + 0.2F + 0.6F * static_cast<float>(worldgen::H01(wi, wj, 911))) * 12.F;
					const auto py = (static_cast<float>(j) + 0.2F + 0.6F * static_cast<float>(worldgen::H01(wi, wj, 912))) * 12.F;
					const auto d = std::hypot(static_cast<float>(x) + 0.5F - px, static_cast<float>(y) + 0.5F - py);
					if (d < first) {
						second = first;
						first = d;
						cell = wj * 4 + wi;
					} else {
						second = std::min(second, d);
					}
				}
			}
			return std::make_pair(second - first, cell);
		};
		for (auto y = 0; y < Tile; y++) {
			for (auto x = 0; x < Tile; x++) {
				const auto [gap, cell] = near(x, y);
				const auto tone = 0.97F + 0.06F * static_cast<float>(worldgen::H01(cell, 3, 913));
				float c[3] = { 206.F * tone, 172.F * tone, 118.F * tone };
				if (gap < 1.3F) {
					c[0] = 164.F; c[1] = 128.F; c[2] = 84.F;
				}
				// The water beside it : a wavy edge, its foam
				const auto wave = [](int along) { return 9.F + 2.5F * std::sin(static_cast<float>(along) * 6.2831853F / 24.F); };
				auto inside = 99.F;
				if ((wet & 1) != 0) { inside = std::min(inside, static_cast<float>(y) - wave(x)); }
				if ((wet & 2) != 0) { inside = std::min(inside, static_cast<float>(Tile - 1 - x) - wave(y)); }
				if ((wet & 4) != 0) { inside = std::min(inside, static_cast<float>(Tile - 1 - y) - wave(x)); }
				if ((wet & 8) != 0) { inside = std::min(inside, static_cast<float>(x) - wave(y)); }
				if (inside < -3.F) {
					c[0] = 94.F; c[1] = 162.F; c[2] = 190.F;
				} else if (inside < 0.F) {
					c[0] = 228.F; c[1] = 238.F; c[2] = 232.F;
				} else if (inside < 4.F) {
					c[0] *= 0.82F; c[1] *= 0.82F; c[2] *= 0.82F;
				}
				auto* p = chipset.at(column * Tile + x, row * Tile + y);
				for (auto k = 0; k < 3; k++) {
					p[k] = static_cast<std::uint8_t>(std::clamp(c[k], 0.F, 255.F));
				}
			}
		}
	}
	// The cells of the bed : 16 by the water beside it, a burrow
	constexpr int BedCells = 17;
	// A hole, its rim of earth thrown out
	void DrawBurrow(worldgen::RgbImage& image, const int column) {
		for (auto y = 0; y < Tile; y++) {
			for (auto x = 0; x < Tile; x++) {
				const auto dx = (static_cast<float>(x) - 23.5F) / 15.F, dy = (static_cast<float>(y) - 26.F) / 10.F;
				const auto d = std::sqrt(dx * dx + dy * dy) + 0.05F * std::sin(std::atan2(dy, dx) * 5.F);
				if (d > 1.F) {
					continue;
				}
				auto* p = image.at(column * Tile + x, y);
				const std::uint8_t rim[3] = { 222, 190, 136 }, ink[3] = { 72, 50, 38 }, hole[3] = { 40, 28, 24 };
				const auto* c = d > 0.9F ? ink : d > 0.66F ? rim : d > 0.58F ? ink : hole;
				std::copy(c, c + 3, p);
			}
		}
	}
	void AddRow(worldgen::RgbImage& image, const int size, const std::uint8_t value) {
		if (image.width == 0) {
			return;
		}
		image.height += size;
		image.rgb.resize(static_cast<std::size_t>(image.width) * static_cast<std::size_t>(image.height) * 3, value);
	}
}

int chunks::Dry(Images& images, const worldgen::RgbImage& corr, const std::function<Depth(int, int)>& depth, const int originX, const int originY) {
	auto& chipset = images.image[Chipset];
	auto& ground = images.image[Ground];
	const auto row = chipset.height / Tile;
	// (The colours name 64 rows ; a row holds the 16 cells of the bed)
	if (chipset.height == 0 || images.image[Collisions].height != row || row >= corr.height || chipset.width < BedCells * Tile || corr.width < BedCells) {
		return 0;
	}
	const auto same = [](const std::uint8_t* a, const std::uint8_t* b) { return a[0] == b[0] && a[1] == b[1] && a[2] == b[2]; };
	const auto isWater = [&](const std::uint8_t* p) {
		for (auto y = 0; y < 8; y++) {
			for (auto x = 0; x < 6; x++) {
				if (WaterCell(x, y) && same(p, corr.at(x, y))) {
					return true;
				}
			}
		}
		return false;
	};
	// (Each asked once, its neighbours outside the chunk too)
	const auto stride = ground.width + 2;
	auto known = std::vector<signed char>(static_cast<std::size_t>(stride) * static_cast<std::size_t>(ground.height + 2), -1);
	const auto at = [&](const int x, const int y) {
		auto& k = known[static_cast<std::size_t>((y + 1) * stride + x + 1)];
		if (k < 0) {
			k = static_cast<signed char>(depth(x, y));
		}
		return static_cast<Depth>(k);
	};
	auto dried = 0;
	for (auto y = 0; y < ground.height; y++) {
		for (auto x = 0; x < ground.width; x++) {
			auto* p = ground.at(x, y);
			if (!isWater(p) || at(x, y) != Depth::Shallow) {
				continue;
			}
			const auto wet = (at(x, y - 1) == Depth::Deep ? 1 : 0) + (at(x + 1, y) == Depth::Deep ? 2 : 0) + (at(x, y + 1) == Depth::Deep ? 4 : 0) + (at(x - 1, y) == Depth::Deep ? 8 : 0);
			// A burrow : in the middle of the bed, 1 block in 18
			const auto burrow = wet == 0 && worldgen::H01(originX + x, originY + y, 921) < 1. / 18.;
			const auto cell = burrow ? 16 : wet;
			std::copy(corr.at(cell, row), corr.at(cell, row) + 3, p);
			dried++;
		}
	}
	if (dried > 0) {
		AddRow(chipset, Tile, 0);
		AddRow(images.image[Collisions], 1, 255);
		auto& properties = images.image[Properties];
		AddRow(properties, 1, 0);
		for (auto x = 0; x < std::min(properties.width, BedCells) && properties.height > row; x++) {
			properties.at(x, row)[0] = x == 16 ? BedProperty + BurrowProperty : BedProperty;
		}
		AddRow(images.image[Mask], 4, 0);
		// (The same for every chunk : drawn once)
		static const auto bed = [] {
			auto image = worldgen::RgbImage{ BedCells * Tile, Tile };
			for (auto wet = 0; wet < 16; wet++) {
				DrawBed(image, wet, 0, wet);
			}
			DrawBed(image, 16, 0, 0);
			DrawBurrow(image, 16);
			return image;
		}();
		for (auto y = 0; y < Tile; y++) {
			std::copy(bed.at(0, y), bed.at(0, y) + static_cast<std::ptrdiff_t>(bed.width) * 3, chipset.at(0, row * Tile + y));
		}
	}
	return dried;
}

int chunks::Freeze(Images& images, const worldgen::RgbImage& corr, const std::function<bool(int, int)>& frozen) {
	auto& chipset = images.image[Chipset];
	auto& ground = images.image[Ground];
	const auto row = chipset.height / Tile;
	constexpr auto Cells = 16;
	if (chipset.height == 0 || images.image[Collisions].height != row || row >= corr.height || chipset.width < Cells * Tile || corr.width < Cells) {
		return 0;
	}
	auto waterCell = std::pair<int, int>{ -1, -1 };
	const auto isWater = [&](const std::uint8_t* p) {
		for (auto y = 0; y < 8; y++) {
			for (auto x = 0; x < 6; x++) {
				const auto* q = corr.at(x, y);
				if (WaterCell(x, y) && p[0] == q[0] && p[1] == q[1] && p[2] == q[2]) {
					waterCell = waterCell.first < 0 ? std::make_pair(x, y) : waterCell;
					return true;
				}
			}
		}
		return false;
	};
	auto count = 0;
	for (auto y = 0; y < ground.height; y++) {
		for (auto x = 0; x < ground.width; x++) {
			auto* p = ground.at(x, y);
			if (!frozen(x, y) || !isWater(p)) {
				continue;
			}
			// (Its sides where the water is not ice)
			const auto wet = (frozen(x, y - 1) ? 0 : 1) + (frozen(x + 1, y) ? 0 : 2) + (frozen(x, y + 1) ? 0 : 4) + (frozen(x - 1, y) ? 0 : 8);
			std::copy(corr.at(wet, row), corr.at(wet, row) + 3, p);
			count++;
		}
	}
	if (count == 0) {
		return 0;
	}
	AddRow(chipset, Tile, 0);
	AddRow(images.image[Collisions], 1, 255);
	AddRow(images.image[Properties], 1, 0);
	AddRow(images.image[Mask], 4, 0);
	for (auto wet = 0; wet < Cells; wet++) {
		for (auto y = 0; y < Tile; y++) {
			for (auto x = 0; x < Tile; x++) {
				const auto wave = [](int along) { return 6.F + 2.F * std::sin(static_cast<float>(along) * 6.2831853F / 24.F); };
				auto inside = 99.F;
				if ((wet & 1) != 0) { inside = std::min(inside, static_cast<float>(y) - wave(x)); }
				if ((wet & 2) != 0) { inside = std::min(inside, static_cast<float>(Tile - 1 - x) - wave(y)); }
				if ((wet & 4) != 0) { inside = std::min(inside, static_cast<float>(Tile - 1 - y) - wave(x)); }
				if ((wet & 8) != 0) { inside = std::min(inside, static_cast<float>(x) - wave(y)); }
				const auto* from = chipset.at(waterCell.first * Tile + x, waterCell.second * Tile + y);
				auto* p = chipset.at(wet * Tile + x, row * Tile + y);
				if (inside < 0.F) {
					std::copy(from, from + 3, p);
				} else {
					float out[3];
					Ice(ToHsv(from), out);
					for (auto k = 0; k < 3; k++) {
						p[k] = inside < 3.F ? static_cast<std::uint8_t>(248 - 6 * (2 - k)) : static_cast<std::uint8_t>(std::clamp(out[k] * 255.F, 0.F, 255.F));
					}
				}
			}
		}
	}
	return count;
}
