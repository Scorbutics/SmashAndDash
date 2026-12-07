#include "Journey.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <vector>

namespace {
	// The washes of the grounds (the tones of the painted tiles, lighter : a map, not the world)
	constexpr std::uint8_t Washes[6][3] = {
		{ 156, 192, 112 }, // meadow
		{ 202, 152, 92 },  // woods (autumn)
		{ 228, 234, 238 }, // snow
		{ 226, 200, 140 }, // desert
		{ 84, 128, 172 },  // sea
		{ 132, 178, 200 }, // shallow water
	};

	// A grain of the paper, fixed to the world (it does not swim as the player walks) : -1 .. 1
	int grain(const int x, const int y) {
		auto h = static_cast<std::uint32_t>(x) * 73856093U ^ static_cast<std::uint32_t>(y) * 19349663U;
		h ^= h >> 13;
		h *= 0x5bd1e995U;
		h ^= h >> 15;
		return static_cast<int>(h % 3U) - 1;
	}

	void put(std::uint8_t* pixel, const std::uint8_t* colour, const int shade) {
		for (auto c = 0; c < 3; c++) {
			pixel[c] = static_cast<std::uint8_t>(std::clamp(colour[c] + shade, 0, 255));
		}
	}

	void blend(std::uint8_t* pixel, const std::uint8_t* colour, const int percent) {
		for (auto c = 0; c < 3; c++) {
			pixel[c] = static_cast<std::uint8_t>((pixel[c] * (100 - percent) + colour[c] * percent) / 100);
		}
	}
}

namespace {
	// The block of the first painted cell of a pixel (a pixel is painted when one of its cells is), none
	bool firstPainted(const chunks::Painted& painted, const int x0, const int y0, const int scale, std::pair<int, int>& out) {
		for (auto y = y0; y < y0 + scale; y += chunks::Painted::Cell) {
			for (auto x = x0; x < x0 + scale; x += chunks::Painted::Cell) {
				if (painted.painted(x, y)) {
					out = { x, y };
					return true;
				}
			}
		}
		return false;
	}
}

std::vector<chunks::JourneyMark> chunks::JourneyMarks(const Painted& painted, const JourneyView& view, const std::vector<JourneySpot>& spots, const std::function<int(int, int)>& landAt) {
	const auto w = std::max(1, view.width), h = std::max(1, view.height), scale = std::max(1, view.scale);
	const auto left = view.middleX - (w / 2) * scale, top = view.middleY - (h / 2) * scale;
	auto marks = std::vector<JourneyMark>{};
	const auto found = [&](const int x, const int y) {
		for (auto dy = -SpotReach; dy <= SpotReach; dy++) {
			for (auto dx = -SpotReach; dx <= SpotReach; dx++) {
				if (painted.painted(x + dx, y + dy)) {
					return true;
				}
			}
		}
		return false;
	};
	for (const auto& spot : spots) {
		const auto px = static_cast<int>(std::floor(static_cast<double>(spot.x - left) / scale));
		const auto py = static_cast<int>(std::floor(static_cast<double>(spot.y - top) / scale));
		if (px < 0 || py < 0 || px >= w || py >= h) {
			continue;
		}
		auto seen = spot.seen.empty() ? found(spot.x, spot.y) : false;
		for (const auto& [x, y] : spot.seen) {
			seen = seen || found(x, y);
		}
		if (seen) {
			marks.push_back({ spot.what, px, py });
		}
	}
	// The lands : their painted pixels (sums, then the one nearest to their middle)
	struct Sum {
		long long x = 0, y = 0;
		int count = 0;
	};
	auto sums = std::map<int, Sum>{};
	auto lands = std::vector<int>(static_cast<std::size_t>(w) * static_cast<std::size_t>(h), -1);
	for (auto py = 0; py < h; py++) {
		for (auto px = 0; px < w; px++) {
			auto block = std::pair<int, int>{};
			if (!firstPainted(painted, left + px * scale, top + py * scale, scale, block)) {
				continue;
			}
			const auto land = landAt(block.first, block.second);
			if (land < 0) {
				continue;
			}
			lands[static_cast<std::size_t>(py * w + px)] = land;
			auto& sum = sums[land];
			sum.x += px;
			sum.y += py;
			sum.count++;
		}
	}
	for (const auto& [land, sum] : sums) {
		if (sum.count < LandPixels) {
			continue;
		}
		const auto mx = static_cast<double>(sum.x) / sum.count, my = static_cast<double>(sum.y) / sum.count;
		auto best = -1.;
		auto at = std::pair<int, int>{};
		for (auto py = 0; py < h; py++) {
			for (auto px = 0; px < w; px++) {
				if (lands[static_cast<std::size_t>(py * w + px)] != land) {
					continue;
				}
				const auto d = (px - mx) * (px - mx) + (py - my) * (py - my);
				if (best < 0 || d < best) {
					best = d;
					at = { px, py };
				}
			}
		}
		marks.push_back({ "land " + std::to_string(land), at.first, at.second });
	}
	return marks;
}

worldgen::RgbImage chunks::Journey(const Painted& painted, const JourneyView& view, const std::function<MapGround(int, int)>& ground) {
	const auto w = std::max(1, view.width), h = std::max(1, view.height), scale = std::max(1, view.scale);
	auto image = worldgen::RgbImage{ w, h };
	// The first block of the picture : the middle one at its middle pixel
	const auto left = view.middleX - (w / 2) * scale, top = view.middleY - (h / 2) * scale;
	const auto blockX = [&](const int px) { return left + px * scale; };
	const auto blockY = [&](const int py) { return top + py * scale; };
	// -1 : not painted ; else its ground
	auto shown = std::vector<int>(static_cast<std::size_t>(w) * static_cast<std::size_t>(h), -1);
	// (A pixel is painted when one of its cells is : a narrow way stays whole, however far the map looks ; its ground is that cell's)
	for (auto py = 0; py < h; py++) {
		for (auto px = 0; px < w; px++) {
			auto found = false;
			for (auto y = blockY(py); y < blockY(py) + scale && !found; y += Painted::Cell) {
				for (auto x = blockX(px); x < blockX(px) + scale && !found; x += Painted::Cell) {
					if (painted.painted(x, y)) {
						shown[static_cast<std::size_t>(py * w + px)] = static_cast<int>(ground(x, y));
						found = true;
					}
				}
			}
		}
	}
	const auto at = [&](const int px, const int py) {
		return px < 0 || py < 0 || px >= w || py >= h ? -1 : shown[static_cast<std::size_t>(py * w + px)];
	};
	const auto water = [](const int g) { return g >= static_cast<int>(MapGround::Sea); };
	for (auto py = 0; py < h; py++) {
		for (auto px = 0; px < w; px++) {
			auto* pixel = image.at(px, py);
			const auto here = at(px, py);
			// (The grain by the block, a wash by the region of 4 x 4 pixels : the brush did not go evenly)
			const auto fine = grain(blockX(px), blockY(py)) * 4;
			const auto wash = grain(blockX(px) / (4 * scale), blockY(py) / (4 * scale)) * 5;
			if (here < 0) {
				put(pixel, Parchment, fine);
				// The ink at the edge of what is painted (the outside of it : the painted cells stay whole)
				auto near = 0;
				for (const auto& d : { std::pair{ -1, 0 }, std::pair{ 1, 0 }, std::pair{ 0, -1 }, std::pair{ 0, 1 } }) {
					near += at(px + d.first, py + d.second) >= 0 ? 1 : 0;
				}
				if (near > 0) {
					blend(pixel, Ink, near > 1 ? 80 : 62);
				}
				continue;
			}
			put(pixel, Washes[here], fine + wash);
			// The shores : the land darker where it meets the water
			for (const auto& d : { std::pair{ -1, 0 }, std::pair{ 1, 0 }, std::pair{ 0, -1 }, std::pair{ 0, 1 } }) {
				const auto there = at(px + d.first, py + d.second);
				if (there >= 0 && water(there) != water(here) && !water(here)) {
					blend(pixel, Ink, 45);
					break;
				}
			}
		}
	}
	// The player : a seal, ringed with ink
	const auto cx = w / 2, cy = h / 2;
	for (auto dy = -5; dy <= 5; dy++) {
		for (auto dx = -5; dx <= 5; dx++) {
			const auto x = cx + dx, y = cy + dy, d = dx * dx + dy * dy;
			if (x < 0 || y < 0 || x >= w || y >= h) {
				continue;
			}
			if (d <= 9) {
				put(image.at(x, y), Seal, 0);
			} else if (d <= 20) {
				blend(image.at(x, y), Ink, 85);
			}
		}
	}
	return image;
}
