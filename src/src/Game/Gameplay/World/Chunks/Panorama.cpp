#include "Panorama.h"
#include <algorithm>
#include <cmath>
#include "../Generation/Noise.h"

using chunks::Panorama;

namespace {
	float Smooth(const float a, const float b, const float x) {
		const auto t = std::clamp((x - a) / (b - a), 0.F, 1.F);
		return t * t * (3.F - 2.F * t);
	}
	float Dice(const int x, const int y, const int salt) { return static_cast<float>(worldgen::H01(x, y, 7000 + salt)); }
}

Panorama::Tone Panorama::Mix(const Tone& a, const Tone& b, const float k) { return { a.r + (b.r - a.r) * k, a.g + (b.g - a.g) * k, a.b + (b.b - a.b) * k }; }
Panorama::Tone Panorama::Times(const Tone& a, const float k) { return { a.r * k, a.g * k, a.b * k }; }

Panorama::Panorama(worldgen::Infinite& plan, const std::pair<int, int> middle) :
	m_plan(plan),
	m_middle(middle),
	m_left(middle.first - Width / 2),
	m_top(middle.second - Height / 2),
	m_height(static_cast<std::size_t>(Columns * Rows)),
	m_wet(m_height),
	m_deep(m_height),
	m_share{ m_height, m_height, m_height, m_height },
	m_biome(m_height.size()),
	m_colours(Width * Scale, Height * Scale),
	m_sketch(Width * Scale, Height * Scale) {
}

float Panorama::at(const std::vector<float>& values, const float x, const float y) const {
	const auto fx = std::clamp(x / Step, 0.F, static_cast<float>(Columns) - 1.01F), fy = std::clamp(y / Step, 0.F, static_cast<float>(Rows) - 1.01F);
	const auto i = static_cast<int>(fx), j = static_cast<int>(fy);
	const auto u = fx - static_cast<float>(i), v = fy - static_cast<float>(j);
	const auto k = static_cast<std::size_t>(j * Columns + i);
	return (values[k] * (1.F - u) + values[k + 1] * u) * (1.F - v) + (values[k + Columns] * (1.F - u) + values[k + Columns + 1] * u) * v;
}

// A tone in the two pictures : as it is, and a sketch (ink on the sheet, by how dark it is)
void Panorama::put(const int px, const int py, const Tone& tone, const float ink, const float k) {
	if (px < 0 || py < 0 || px >= m_colours.width || py >= m_colours.height) {
		return;
	}
	constexpr auto Sheet = Tone{ 232, 220, 192 }, Ink = Tone{ 58, 48, 40 };
	const auto light = (tone.r * 0.3F + tone.g * 0.59F + tone.b * 0.11F) / 255.F;
	const auto set = [k](std::uint8_t* p, const Tone& c) {
		p[0] = static_cast<std::uint8_t>(std::clamp(static_cast<float>(p[0]) * (1.F - k) + c.r * k, 0.F, 255.F));
		p[1] = static_cast<std::uint8_t>(std::clamp(static_cast<float>(p[1]) * (1.F - k) + c.g * k, 0.F, 255.F));
		p[2] = static_cast<std::uint8_t>(std::clamp(static_cast<float>(p[2]) * (1.F - k) + c.b * k, 0.F, 255.F));
	};
	set(m_colours.at(px, py), Mix(tone, Ink, ink * 0.75F));
	set(m_sketch.at(px, py), Mix(Times(Sheet, 0.86F + 0.16F * light), Ink, ink));
}

void Panorama::read(const int row) {
	for (auto i = 0; i < Columns; i++) {
		const auto k = static_cast<std::size_t>(row * Columns + i);
		const auto x = m_left + i * Step, y = m_top + row * Step;
		m_height[k] = static_cast<float>(m_plan.height(x, y));
		m_biome[k] = std::clamp(static_cast<int>(m_plan.biome(x, y)), 0, 3);
		const auto ocean = m_plan.ocean(x, y);
		m_wet[k] = ocean != worldgen::Sea::None || m_height[k] < 0.40F ? 1.F : 0.F;
		m_deep[k] = ocean == worldgen::Sea::Deep ? 1.F : 0.F;
		m_share[m_biome[k]][k] = 1.F;
	}
}

// A row of blocks : their tone once, their shores and their terraces a pixel at a time
void Panorama::ground(const int blockRow) {
	constexpr Tone Ground[] = { { 150, 186, 92 }, { 190, 152, 78 }, { 226, 232, 236 }, { 226, 196, 128 } };
	constexpr auto Shallow = Tone{ 108, 172, 204 }, Deep = Tone{ 62, 112, 160 }, Sand = Tone{ 232, 212, 158 }, Rock = Tone{ 168, 156, 142 };
	for (auto bx = 0; bx < Width; bx++) {
		const auto x = static_cast<float>(bx) + 0.5F, y = static_cast<float>(blockRow) + 0.5F;
		const auto h = at(m_height, x, y);
		auto c = Tone{};
		auto sum = 0.F;
		for (auto b = std::size_t{ 0 }; b < 4; b++) {
			const auto s = at(m_share[b], x, y);
			c = { c.r + Ground[b].r * s, c.g + Ground[b].g * s, c.b + Ground[b].b * s };
			sum += s;
		}
		c = sum > 0.01F ? Times(c, 1.F / sum) : Sand;
		// The relief, lit from the north west
		const auto slope = at(m_height, x + 2.F, y + 2.F) - at(m_height, x - 2.F, y - 2.F);
		c = Mix(c, Rock, Smooth(0.66F, 0.80F, h));
		c = Times(c, 1.F - std::clamp(slope * 4.F, -0.14F, 0.28F));
		const auto deep = at(m_deep, x, y);
		const auto around = at(m_wet, x, y);
		const auto shore = around > 0.02F && around < 0.98F;
		const auto next = at(m_height, x + 1.F, y), below = at(m_height, x, y + 1.F);
		const auto bend = (Dice((m_left + bx) / 3, (m_top + blockRow) / 3, 1) - 0.5F) * 0.9F;
		for (auto q = 0; q < Scale; q++) {
			for (auto p = 0; p < Scale; p++) {
				const auto u = static_cast<float>(p) / Scale, v = static_cast<float>(q) / Scale;
				const auto water = shore ? at(m_wet, static_cast<float>(bx) + u + bend, static_cast<float>(blockRow) + v - bend) : around;
				auto tone = Mix(c, Sand, Smooth(0.22F, 0.5F, water) * 0.85F);
				auto ink = 0.F;
				const auto level = (h + (next - h) * u + (below - h) * v) * 14.F;
				if (h > 0.58F && level - std::floor(level) < 0.07F) {
					ink = 0.30F * Smooth(0.58F, 0.7F, h);
				}
				const auto px = bx * Scale + p, py = blockRow * Scale + q;
				if (water > 0.5F) {
					tone = Mix(Shallow, Deep, deep);
					// (A few strokes of waves)
					if (q == 1 && Dice((m_left * Scale + px) / 14, m_top + blockRow, 3) > 0.93F) {
						ink = 0.16F;
					}
				}
				ink = std::max(ink, 0.75F * (1.F - std::clamp(std::abs(water - 0.5F) / 0.07F, 0.F, 1.F)));
				put(px, py, tone, ink);
			}
		}
	}
}

// What stands on a row, from the back : the trees, the peaks
void Panorama::stands(const int blockRow) {
	constexpr Tone Trees[] = { { 92, 148, 66 }, { 196, 104, 56 }, { 128, 156, 168 }, { 150, 160, 84 } };
	constexpr float Thick[] = { 0.20F, 0.62F, 0.30F, 0.06F };
	constexpr auto Rock = Tone{ 168, 156, 142 }, Snow = Tone{ 244, 240, 232 };
	for (auto bx = 0; bx < Width; bx += 3) {
		const auto gx = m_left + bx, gy = m_top + blockRow;
		const auto x = static_cast<float>(bx) + Dice(gx, gy, 11) * 3.F, y = static_cast<float>(blockRow) + Dice(gx, gy, 12) * 3.F;
		if (at(m_wet, x, y) > 0.15F) {
			continue;
		}
		const auto i = static_cast<std::size_t>(static_cast<int>(y) / Step * Columns + static_cast<int>(x) / Step);
		const auto b = static_cast<std::size_t>(m_biome[i]);
		const auto cx = static_cast<int>(x * Scale), cy = static_cast<int>(y * Scale);
		if (m_height[i] > 0.76F) {
			if (Dice(gx, gy, 13) < 0.22F) {
				const auto size = 5 + static_cast<int>(Dice(gx, gy, 14) * 5.F);
				for (auto r = 0; r < size; r++) {
					for (auto q = -r; q <= r; q++) {
						put(cx + q, cy - size + r, Times(Mix(Rock, Snow, r < size / 3 ? 0.8F : 0.F), q > 0 ? 0.78F : 1.04F), std::abs(q) == r ? 0.65F : 0.F);
					}
				}
			}
			continue;
		}
		if (Dice(gx, gy, 15) > Thick[b]) {
			continue;
		}
		const auto size = 2 + static_cast<int>(Dice(gx, gy, 16) * 2.F);
		for (auto q = -size; q <= size; q++) {
			for (auto p = -size; p <= size; p++) {
				const auto d = std::hypot(static_cast<float>(p), static_cast<float>(q));
				if (d <= static_cast<float>(size) + 0.3F) {
					put(cx + p, cy + q, Times(Trees[b], 1.08F - 0.07F * static_cast<float>(p + q)), d > static_cast<float>(size) - 0.6F ? 0.5F : 0.F);
				}
			}
		}
		put(cx, cy + size + 1, Times(Trees[b], 0.5F), 0.4F);
	}
}

// The roads, one at a call, then the villages
void Panorama::built() {
	const auto i0 = worldgen::FloorDiv(m_left, worldgen::VillageCell), i1 = worldgen::FloorDiv(m_left + Width, worldgen::VillageCell);
	const auto j0 = worldgen::FloorDiv(m_top, worldgen::VillageCell), j1 = worldgen::FloorDiv(m_top + Height, worldgen::VillageCell);
	if (!m_listed) {
		m_roads = m_plan.roads(i0, j0, i1, j1);
		m_listed = true;
		return;
	}
	if (!m_roads.empty()) {
		const auto [a, b] = m_roads.back();
		m_roads.pop_back();
		if (const auto* path = m_plan.roadPath(a, b)) {
			for (const auto& [rx, ry] : *path) {
				for (auto q = 0; q < 4; q++) {
					for (auto p = 0; p < 4; p++) {
						put((rx - m_left) * Scale + p, (ry - m_top) * Scale + q, Tone{ 222, 204, 164 }, q == 3 || p == 3 ? 0.22F : 0.02F, 0.85F);
					}
				}
			}
		}
		return;
	}
	for (auto j = j0; j <= j1; j++) {
		for (auto i = i0; i <= i1; i++) {
			const auto* village = m_plan.village(i, j);
			for (auto n = 0; village != nullptr && n < 9; n++) {
				const auto x = static_cast<float>(village->v.center.first - m_left) + (Dice(i * 31 + n, j, 21) - 0.5F) * 20.F;
				const auto y = static_cast<float>(village->v.center.second - m_top) + (static_cast<float>(n) / 9.F - 0.5F) * 16.F;
				const auto cx = static_cast<int>(x * Scale), cy = static_cast<int>(y * Scale);
				const auto roof = n % 3 == 0 ? Tone{ 188, 84, 64 } : n % 3 == 1 ? Tone{ 82, 110, 168 } : Tone{ 88, 138, 112 };
				for (auto q = -4; q <= 4; q++) {
					for (auto p = -5; p <= 5; p++) {
						put(cx + p, cy + q, q <= 1 ? roof : Tone{ 226, 208, 172 }, std::abs(p) == 5 || q == -4 || q == 4 || q == 1 ? 0.7F : 0.F);
					}
				}
			}
		}
	}
	m_stage++;
}

bool Panorama::step() {
	const auto next = [this](const int count) {
		if (++m_row >= count) {
			m_row = 0;
			m_stage++;
		}
	};
	switch (m_stage) {
	case 0: read(m_row); next(Rows); break;
	case 1: ground(m_row); next(Height); break;
	case 2:
		if (m_row % 3 == 0) {
			stands(m_row);
		}
		next(Height);
		break;
	case 3: built(); break;
	default: break;
	}
	return ready();
}

worldgen::RgbImage Panorama::shown(const Painted& painted) const {
	auto image = m_sketch;
	for (auto by = 0; by < Height; by++) {
		for (auto bx = 0; bx < Width; bx++) {
			// (The four corners : most blocks are all one or all the other)
			const auto x = static_cast<float>(m_left + bx), y = static_cast<float>(m_top + by);
			const float a = painted.at(x, y), b = painted.at(x + 1.F, y), c = painted.at(x, y + 1.F), d = painted.at(x + 1.F, y + 1.F);
			if (a <= 0.F && b <= 0.F && c <= 0.F && d <= 0.F) {
				continue;
			}
			for (auto q = 0; q < Scale; q++) {
				for (auto p = 0; p < Scale; p++) {
					const auto u = static_cast<float>(p) / Scale, v = static_cast<float>(q) / Scale;
					const auto px = bx * Scale + p, py = by * Scale + q;
					const auto soak = (Dice(m_left * 2 + px / 2, m_top * 2 + py / 2, 5) - 0.5F) * 0.3F;
					const auto k = Smooth(0.3F, 0.7F, (a * (1.F - u) + b * u) * (1.F - v) + (c * (1.F - u) + d * u) * v + soak);
					const auto* from = m_colours.at(px, py);
					auto* to = image.at(px, py);
					for (auto n = 0; n < 3; n++) {
						to[n] = static_cast<std::uint8_t>(static_cast<float>(to[n]) * (1.F - k) + static_cast<float>(from[n]) * k);
					}
				}
			}
		}
	}
	return image;
}
