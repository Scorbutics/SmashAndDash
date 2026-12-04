#include "Climb.h"
#include <cmath>
#include <deque>
#include <tuple>
#include <vector>
#include "Region.h"

namespace {
	using namespace worldgen;
	constexpr auto Far = 1 << 20;
	struct Search {
		int x0 = 0, y0 = 0, side = 0, margin = 0;
		std::vector<int> cost, from;
		int& at(int x, int y) { return cost[static_cast<std::size_t>((y - y0) * side + (x - x0))]; }
		std::size_t index(int x, int y) const { return static_cast<std::size_t>((y - y0) * side + (x - x0)); }
	};

	// The fewest climbs from the edge of a box Margin wider than the region to each block ("walk" : a block walked on ; "open" : a block a climb goes over, not walked on)
	// (It starts "margin" blocks outside the region : a player comes from a neighbour, and climbs a cliff on the edge as any other ; a climb counts
	// a dab a level, as the game hops one terrace at a time)
	// (And from every shore of the box : a player surfs to it ; "water" : a block of water)
	Search Climbs(int rx, int ry, int margin, const std::function<bool(int, int)>& walk, const std::function<int(int, int)>& level, const std::function<bool(int, int)>& water) {
		const auto Side = Region + 2 * margin;
		auto s = Search{ rx * Region - margin, ry * Region - margin, Side, margin, std::vector<int>(static_cast<std::size_t>(Side * Side), Far), std::vector<int>(static_cast<std::size_t>(Side * Side), -1) };
		const auto in = [&](int x, int y) { return x >= s.x0 && x < s.x0 + Side && y >= s.y0 && y < s.y0 + Side; };
		auto queue = std::deque<std::pair<int, int>>{};
		for (auto k = 0; k < Side; k++) {
			for (const auto& [x, y] : { std::pair{ s.x0 + k, s.y0 }, std::pair{ s.x0 + k, s.y0 + Side - 1 }, std::pair{ s.x0, s.y0 + k }, std::pair{ s.x0 + Side - 1, s.y0 + k } }) {
				if (walk(x, y) && s.at(x, y) > 0) {
					s.at(x, y) = 0;
					queue.emplace_back(x, y);
				}
			}
		}
		for (auto y = s.y0 + 1; y < s.y0 + Side - 1; y++) {
			for (auto x = s.x0 + 1; x < s.x0 + Side - 1; x++) {
				if (s.at(x, y) > 0 && walk(x, y) && (water(x + 1, y) || water(x - 1, y) || water(x, y + 1) || water(x, y - 1))) {
					s.at(x, y) = 0;
					queue.emplace_back(x, y);
				}
			}
		}
		constexpr int Sides[4][2] = { { 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 } };
		while (!queue.empty()) {
			const auto [x, y] = queue.front();
			queue.pop_front();
			const auto c = s.at(x, y);
			for (const auto& d : Sides) {
				const auto nx = x + d[0], ny = y + d[1];
				if (in(nx, ny) && walk(nx, ny) && s.at(nx, ny) > c) {
					s.at(nx, ny) = c;
					s.from[s.index(nx, ny)] = static_cast<int>(s.index(x, y));
					queue.emplace_front(nx, ny);
				}
				// (Over the cliff ahead : up, a climb ; down, a drop)
				auto k = 1;
				while (k <= 3 && in(x + d[0] * k, y + d[1] * k) && !walk(x + d[0] * k, y + d[1] * k)) {
					k++;
				}
				const auto tx = x + d[0] * k, ty = y + d[1] * k;
				if (k >= 2 && k <= 4 && in(tx, ty) && walk(tx, ty)) {
					const auto up = level(tx, ty) > level(x, y);
					const auto next = c + (up ? level(tx, ty) - level(x, y) : 0);
					if (s.at(tx, ty) > next) {
						s.at(tx, ty) = next;
						s.from[s.index(tx, ty)] = static_cast<int>(s.index(x, y));
						up ? queue.emplace_back(tx, ty) : queue.emplace_front(tx, ty);
					}
				}
			}
		}
		return s;
	}

	// The highest block reached (its block below too), the nearest to "top" between two as high
	std::optional<Block> Highest(Search& s, const std::function<bool(int, int)>& walk, const std::function<int(int, int)>& level, const Block& top) {
		auto best = std::optional<std::tuple<int, double, int, int>>{};
		for (auto y = s.y0 + s.margin + 4; y < s.y0 + s.margin + Region - 4; y++) {
			for (auto x = s.x0 + s.margin + 4; x < s.x0 + s.margin + Region - 4; x++) {
				if (s.at(x, y) < Far && walk(x, y + 1) && s.at(x, y + 1) < Far) {
					const auto key = std::make_tuple(-level(x, y), std::hypot(x - top.first, y - top.second), y, x);
					if (!best || key < *best) {
						best = key;
					}
				}
			}
		}
		return best ? std::optional<Block>{ Block{ std::get<3>(*best), std::get<2>(*best) } } : std::nullopt;
	}
}

std::optional<worldgen::Summit> worldgen::SummitOf(const World& world, const int rx, const int ry, const Block& top, const std::function<bool(int, int)>& iced, const int margin) {
	const auto walk = [&](int x, int y) { return world.walk(x, y) && !(iced && iced(x, y)); };
	const auto level = [&](int x, int y) { return world.terrain().level(x, y); };
	const auto water = [&](int x, int y) { return world.terrain().inside(x, y) && world.terrain().ground(x, y) == Ground::Water; };
	auto s = Climbs(rx, ry, margin, walk, level, water);
	const auto at = Highest(s, walk, level, top);
	if (!at) {
		return std::nullopt;
	}
	return Summit{ *at, s.at(at->first, at->second) };
}

std::vector<worldgen::Block> worldgen::WayUp(const Terrain& terrain, const int rx, const int ry, const Block& top, const std::function<bool(int, int)>& iced, const int margin) {
	// (The ground only : no water, no cliff, the stairs iced ; what stands on it ignored)
	const auto walk = [&](int x, int y) {
		if (!terrain.inside(x, y) || (iced && iced(x, y))) {
			return false;
		}
		const auto ground = terrain.ground(x, y);
		const auto low = terrain.lowMask(x, y);
		return ground != Ground::Water && ground != Ground::Reef && !(low[0] || low[1] || low[2] || low[3]);
	};
	const auto level = [&](int x, int y) { return terrain.level(x, y); };
	const auto water = [&](int x, int y) { return terrain.inside(x, y) && terrain.ground(x, y) == Ground::Water; };
	auto s = Climbs(rx, ry, margin, walk, level, water);
	const auto at = Highest(s, walk, level, top);
	auto way = std::vector<Block>{};
	if (!at) {
		return way;
	}
	// (Back to the edge ; the block below the summit too : its cairn's way)
	way.emplace_back(at->first, at->second + 1);
	for (auto i = static_cast<int>(s.index(at->first, at->second)); i >= 0; i = s.from[static_cast<std::size_t>(i)]) {
		way.emplace_back(s.x0 + i % s.side, s.y0 + i / s.side);
	}
	return way;
}

std::vector<int> worldgen::GroundClimbs(const Terrain& terrain, const int rx, const int ry, const std::function<bool(int, int)>& iced, const int margin) {
	const auto walk = [&](int x, int y) {
		if (!terrain.inside(x, y) || (iced && iced(x, y))) {
			return false;
		}
		const auto ground = terrain.ground(x, y);
		const auto low = terrain.lowMask(x, y);
		return ground != Ground::Water && ground != Ground::Reef && !(low[0] || low[1] || low[2] || low[3]);
	};
	// (The region's own blocks, out of the search's box)
	const auto box = Climbs(rx, ry, margin, walk, [&](int x, int y) { return terrain.level(x, y); }, [&](int x, int y) { return terrain.inside(x, y) && terrain.ground(x, y) == Ground::Water; });
	auto out = std::vector<int>(static_cast<std::size_t>(Region * Region), Far);
	for (auto j = 0; j < Region; j++) {
		for (auto i = 0; i < Region; i++) {
			out[static_cast<std::size_t>(j * Region + i)] = box.cost[static_cast<std::size_t>((j + margin) * box.side + i + margin)];
		}
	}
	return out;
}
