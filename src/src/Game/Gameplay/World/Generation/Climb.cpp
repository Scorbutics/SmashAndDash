#include "Climb.h"
#include <cmath>
#include <deque>
#include <tuple>
#include <vector>
#include "Region.h"

std::optional<worldgen::Summit> worldgen::SummitOf(const World& world, const int rx, const int ry, const Block& top, const std::function<bool(int, int)>& iced) {
	constexpr auto Side = Region;
	const auto x0 = rx * Side, y0 = ry * Side;
	const auto in = [&](int x, int y) { return x >= x0 && x < x0 + Side && y >= y0 && y < y0 + Side; };
	const auto walk = [&](int x, int y) { return world.walk(x, y) && !(iced && iced(x, y)); };
	constexpr auto Far = 1 << 20;
	auto cost = std::vector<int>(static_cast<std::size_t>(Side * Side), Far);
	const auto at = [&](int x, int y) -> int& { return cost[static_cast<std::size_t>((y - y0) * Side + (x - x0))]; };
	auto queue = std::deque<std::pair<int, int>>{};
	for (auto k = 0; k < Side; k++) {
		for (const auto& [x, y] : { std::pair{ x0 + k, y0 }, std::pair{ x0 + k, y0 + Side - 1 }, std::pair{ x0, y0 + k }, std::pair{ x0 + Side - 1, y0 + k } }) {
			if (walk(x, y) && at(x, y) > 0) {
				at(x, y) = 0;
				queue.emplace_back(x, y);
			}
		}
	}
	constexpr int Sides[4][2] = { { 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 } };
	while (!queue.empty()) {
		const auto [x, y] = queue.front();
		queue.pop_front();
		const auto c = at(x, y);
		for (const auto& d : Sides) {
			const auto nx = x + d[0], ny = y + d[1];
			if (in(nx, ny) && walk(nx, ny) && at(nx, ny) > c) {
				at(nx, ny) = c;
				queue.emplace_front(nx, ny);
			}
			// (Over the cliff ahead : up, a climb ; down, a drop)
			auto k = 1;
			while (k <= 3 && in(x + d[0] * k, y + d[1] * k) && !world.walk(x + d[0] * k, y + d[1] * k)) {
				k++;
			}
			const auto tx = x + d[0] * k, ty = y + d[1] * k;
			if (k >= 2 && k <= 4 && in(tx, ty) && walk(tx, ty)) {
				const auto up = world.terrain().level(tx, ty) > world.terrain().level(x, y);
				const auto next = c + (up ? 1 : 0);
				if (at(tx, ty) > next) {
					at(tx, ty) = next;
					up ? queue.emplace_back(tx, ty) : queue.emplace_front(tx, ty);
				}
			}
		}
	}
	auto best = std::optional<std::tuple<int, double, int, int>>{};
	for (auto y = y0 + 4; y < y0 + Side - 4; y++) {
		for (auto x = x0 + 4; x < x0 + Side - 4; x++) {
			if (at(x, y) < Far && walk(x, y + 1) && at(x, y + 1) < Far) {
				const auto key = std::make_tuple(-world.terrain().level(x, y), std::hypot(x - top.first, y - top.second), y, x);
				if (!best || key < *best) {
					best = key;
				}
			}
		}
	}
	if (!best) {
		return std::nullopt;
	}
	const auto x = std::get<3>(*best), y = std::get<2>(*best);
	return Summit{ Block{ x, y }, at(x, y) };
}
