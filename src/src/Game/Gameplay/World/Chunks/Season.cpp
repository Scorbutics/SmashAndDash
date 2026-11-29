#include "Season.h"
#include <algorithm>
#include <cmath>
#include "../Generation/Noise.h"

namespace {
	constexpr int Tile = 48;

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
	void Paint(chunks::Season season, const std::uint8_t* from, const Hsv& c, float* out) {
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
		// The winter lays some snow on the rest too
		const auto snow = season == chunks::Season::Winter ? 0.22F * (1.F - green) : 0.F;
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

chunks::SeasonMix chunks::MixOf(const std::array<Season, 9>& around, int lx, int ly) {
	// The chunks along a border : some of the other side
	const auto share = [](int l, int side) {
		const auto from = side < 0 ? l : 7 - l;
		return from == 0 ? 0.3F : 0.F;
	};
	auto mix = SeasonMix{};
	const float wx[3] = { share(lx, -1), 1.F - share(lx, -1) - share(lx, 1), share(lx, 1) };
	const float wy[3] = { share(ly, -1), 1.F - share(ly, -1) - share(ly, 1), share(ly, 1) };
	for (auto j = 0; j < 3; j++) {
		for (auto i = 0; i < 3; i++) {
			mix[static_cast<std::size_t>(around[static_cast<std::size_t>(j * 3 + i)])] += wx[i] * wy[j];
		}
	}
	return mix;
}

bool chunks::Frozen(const SeasonMix& mix) {
	return mix[static_cast<std::size_t>(Season::Winter)] > 0.5F;
}

bool chunks::WaterCell(int column, int row) {
	return (column < 6 && row < 4) || (column < 3 && row >= 4 && row < 8);
}

void chunks::Apply(Images& images, const SeasonMix& mix) {
	auto& chipset = images.image[Chipset];
	if (mix[static_cast<std::size_t>(Season::Summer)] > 0.999F || chipset.width == 0) {
		return;
	}
	const auto frozen = Frozen(mix);
	// (The painted tiles have few colours next to one another : the last one kept)
	auto last = std::array<std::uint8_t, 3>{ 190, 151, 255 };
	auto lastOut = last;
	auto lastWater = false;
	for (auto y = 0; y < chipset.height; y++) {
		for (auto x = 0; x < chipset.width; x++) {
			auto* p = chipset.at(x, y);
			// The colour key stays
			if (p[0] == 190 && p[1] == 151 && p[2] == 255) {
				continue;
			}
			const auto water = WaterCell(x / Tile, y / Tile);
			if (p[0] == last[0] && p[1] == last[1] && p[2] == last[2] && water == lastWater) {
				std::copy(lastOut.begin(), lastOut.end(), p);
				continue;
			}
			std::copy(p, p + 3, last.begin());
			lastWater = water;
			const auto c = ToHsv(p);
			auto sum = std::array<float, 3>{};
			const auto blue = c.h > 170.F && c.h < 240.F;
			for (auto s = 0; s < SeasonCount; s++) {
				const auto weight = mix[static_cast<std::size_t>(s)];
				if (weight <= 0.F) {
					continue;
				}
				float out[3] = { p[0] / 255.F, p[1] / 255.F, p[2] / 255.F };
				if (water && blue) {
					if (frozen && static_cast<Season>(s) == Season::Winter) {
						Ice(c, out);
					}
				} else {
					Paint(static_cast<Season>(s), p, c, out);
				}
				for (auto k = 0U; k < 3U; k++) {
					sum[k] += weight * out[k];
				}
			}
			for (auto k = 0U; k < 3U; k++) {
				p[k] = static_cast<std::uint8_t>(std::clamp(sum[k] * 255.F + 0.5F, 0.F, 255.F));
			}
			// (Never the colour key by chance)
			if (p[0] == 190 && p[1] == 151 && p[2] == 255) {
				p[0] = 189;
			}
			std::copy(p, p + 3, lastOut.begin());
		}
	}
	if (frozen) {
		auto& col = images.image[Collisions];
		auto& mask = images.image[Mask];
		for (auto y = 0; y < std::min(8, col.height); y++) {
			for (auto x = 0; x < std::min(6, col.width); x++) {
				if (!WaterCell(x, y)) {
					continue;
				}
				// (Walked on, its frames still : 0xAA an animated tile walked on)
				auto* p = col.at(x, y);
				const auto animated = p[0] != 0;
				p[0] = p[1] = p[2] = animated ? 0xAA : 0xFF;
				for (auto m = 0; m < 16 && mask.width >= (x + 1) * 4 && mask.height >= (y + 1) * 4; m++) {
					auto* q = mask.at(x * 4 + m % 4, y * 4 + m / 4);
					q[0] = q[1] = q[2] = 0;
				}
			}
		}
	}
}
