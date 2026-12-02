#include "Lake.h"
#include <algorithm>
#include <array>
#include <functional>
#include <map>
#include <queue>
#include <random>
#include <tuple>

bool lake::Walk(const Cell cell, const int season) {
	switch (cell) {
	case Cell::Rock:
	case Cell::Stone:
	case Cell::Crystal:
		return false;
	case Cell::Pool:
		return season == Summer || season == Winter;
	case Cell::Deep:
	case Cell::Goal:
		return season == Winter;
	case Cell::Shelf:
		return season == Spring;
	case Cell::Drift:
		return season == Autumn;
	case Cell::Icefall:
		return season != Winter;
	default:
		return true;
	}
}

lake::Look lake::LookOf(const Cell cell, const int season) {
	switch (cell) {
	case Cell::Rock:
		return Look::Rock;
	case Cell::Crystal:
		return Look::Crystal;
	case Cell::Pool:
		return season == Summer ? Look::Bed : season == Winter ? Look::Ice : Look::Water;
	case Cell::Deep:
	case Cell::Goal:
		return season == Winter ? Look::Ice : Look::Water;
	case Cell::Shelf:
		return season == Spring ? Look::Lily : Look::Water;
	case Cell::Drift:
		return season == Autumn ? Look::Leaves : Look::Water;
	case Cell::Icefall:
		return season == Winter ? Look::IceWall : Look::Floor;
	default:
		return Look::Floor;
	}
}

namespace {
	using lake::Cell;
	constexpr std::array<Cell, 5> Bands = { Cell::Pool, Cell::Deep, Cell::Shelf, Cell::Drift, Cell::Icefall };
	constexpr int PerFloor = lake::GridWidth * lake::GridHeight;

	struct Cost {
		int changes = 0, steps = 0;
		bool operator<(const Cost& o) const { return std::tie(changes, steps) < std::tie(o.changes, o.steps); }
		bool operator>(const Cost& o) const { return o < *this; }
	};

	// The fewest changes, then steps, from (entry, start) to all the states (chamber, season) : their costs, their parents
	struct Search {
		std::vector<Cost> cost;
		std::vector<int> parent;
	};
	Search Explore(const lake::Plan& plan, const int start) {
		const auto n = static_cast<int>(plan.chambers.size());
		auto search = Search{};
		search.cost.assign(static_cast<std::size_t>(n * lake::Seasons), Cost{ 1 << 20, 0 });
		search.parent.assign(search.cost.size(), -1);
		using Item = std::pair<Cost, int>;
		auto queue = std::priority_queue<Item, std::vector<Item>, std::greater<>>{};
		const auto first = plan.entry * lake::Seasons + start;
		search.cost[static_cast<std::size_t>(first)] = {};
		queue.push({ {}, first });
		const auto relax = [&](const int from, const int to, const Cost& c) {
			if (c < search.cost[static_cast<std::size_t>(to)]) {
				search.cost[static_cast<std::size_t>(to)] = c;
				search.parent[static_cast<std::size_t>(to)] = from;
				queue.push({ c, to });
			}
		};
		while (!queue.empty()) {
			const auto [c, state] = queue.top();
			queue.pop();
			if (search.cost[static_cast<std::size_t>(state)] < c) {
				continue;
			}
			const auto chamber = state / lake::Seasons, season = state % lake::Seasons;
			for (const auto& pass : plan.passes) {
				if (pass.a != chamber && pass.b != chamber) {
					continue;
				}
				if (pass.stairs || lake::Walk(pass.kind, season)) {
					relax(state, (pass.a == chamber ? pass.b : pass.a) * lake::Seasons + season, { c.changes, c.steps + 1 });
				}
			}
			if (plan.chambers[static_cast<std::size_t>(chamber)].stone) {
				for (auto s = 0; s < lake::Seasons; s++) {
					if (s != season) {
						relax(state, chamber * lake::Seasons + s, { c.changes + 1, c.steps });
					}
				}
			}
		}
		return search;
	}

	int Distance(const lake::Chamber& a, const lake::Chamber& b) {
		return std::abs(a.x - b.x) + std::abs(a.y - b.y);
	}
}

std::optional<lake::Way> lake::Solve(const Plan& plan, const int start, const int to) {
	const auto target = to < 0 ? plan.goal : to;
	const auto search = Explore(plan, start);
	// (The goal : its pool, in winter ; another chamber : in any season)
	auto best = -1;
	for (auto s = 0; s < Seasons; s++) {
		if (to < 0 && s != Winter) {
			continue;
		}
		const auto state = target * Seasons + s;
		if (search.cost[static_cast<std::size_t>(state)].changes < (1 << 20) && (best < 0 || search.cost[static_cast<std::size_t>(state)] < search.cost[static_cast<std::size_t>(best)])) {
			best = state;
		}
	}
	if (best < 0) {
		return std::nullopt;
	}
	auto way = Way{};
	for (auto state = best; state >= 0; state = search.parent[static_cast<std::size_t>(state)]) {
		const auto parent = search.parent[static_cast<std::size_t>(state)];
		if (parent >= 0 && parent / Seasons == state / Seasons) {
			way.seasons.push_back(state % Seasons);
		} else {
			way.chambers.push_back(state / Seasons);
		}
	}
	std::reverse(way.seasons.begin(), way.seasons.end());
	std::reverse(way.chambers.begin(), way.chambers.end());
	return way;
}

lake::Plan lake::Make(const std::uint64_t seed, const int least) {
	for (auto attempt = 0ULL;; attempt++) {
		auto rng = std::mt19937_64{ seed * 0x9E3779B97F4A7C15ULL + attempt };
		const auto pick = [&](const int n) { return static_cast<int>(rng() % static_cast<std::uint64_t>(n)); };
		auto plan = Plan{};
		plan.seed = seed;
		for (auto f = 0; f < Floors; f++) {
			for (auto y = 0; y < GridHeight; y++) {
				for (auto x = 0; x < GridWidth; x++) {
					plan.chambers.push_back({ f, x, y, false });
				}
			}
		}
		const auto band = [&]() { return pick(10) < 3 ? Cell::Floor : Bands[static_cast<std::size_t>(pick(static_cast<int>(Bands.size())))]; };
		// Each floor : a tree over its grid (its walls knocked down at random), a loop sometimes
		for (auto f = 0; f < Floors; f++) {
			auto walls = std::vector<std::pair<int, int>>{};
			for (auto y = 0; y < GridHeight; y++) {
				for (auto x = 0; x < GridWidth; x++) {
					if (x + 1 < GridWidth) walls.emplace_back(plan.at(f, x, y), plan.at(f, x + 1, y));
					if (y + 1 < GridHeight) walls.emplace_back(plan.at(f, x, y), plan.at(f, x, y + 1));
				}
			}
			std::shuffle(walls.begin(), walls.end(), rng);
			auto group = std::vector<int>(plan.chambers.size());
			for (auto k = 0u; k < group.size(); k++) group[k] = static_cast<int>(k);
			const std::function<int(int)> root = [&](const int k) { return group[static_cast<std::size_t>(k)] == k ? k : group[static_cast<std::size_t>(k)] = root(group[static_cast<std::size_t>(k)]); };
			auto loop = pick(2) == 0;
			for (const auto& [a, b] : walls) {
				if (root(a) != root(b)) {
					group[static_cast<std::size_t>(root(a))] = root(b);
					plan.passes.push_back({ a, b, band(), false });
				} else if (loop) {
					loop = false;
					plan.passes.push_back({ a, b, band(), false });
				}
			}
		}
		// The entry : the middle of the bottom of the first floor ; stairs from each floor to the next, at a place of the grid ; the goal on
		// the last floor, the farthest from its stairs
		plan.entry = plan.at(0, GridWidth / 2, GridHeight - 1);
		auto arrive = plan.entry;
		for (auto f = 0; f + 1 < Floors; f++) {
			auto x = pick(GridWidth), y = pick(GridHeight);
			// (Never the chamber the floor is come in by)
			for (auto tries = 0; plan.at(f, x, y) == arrive && tries < 10; tries++) {
				x = pick(GridWidth);
				y = pick(GridHeight);
			}
			if (plan.at(f, x, y) == arrive) {
				continue;
			}
			plan.passes.push_back({ plan.at(f, x, y), plan.at(f + 1, x, y), Cell::Floor, true });
			arrive = plan.at(f + 1, x, y);
		}
		auto far = -1;
		for (auto x = 0; x < GridWidth; x++) {
			for (auto y = 0; y < GridHeight; y++) {
				const auto c = plan.at(Floors - 1, x, y);
				if (c != arrive && (far < 0 || Distance(plan.chambers[static_cast<std::size_t>(c)], plan.chambers[static_cast<std::size_t>(arrive)]) >
					Distance(plan.chambers[static_cast<std::size_t>(far)], plan.chambers[static_cast<std::size_t>(arrive)]))) {
					far = c;
				}
			}
		}
		plan.goal = far;
		// Its stones : at the entry, and 2 or 3 more (never the goal)
		plan.chambers[static_cast<std::size_t>(plan.entry)].stone = true;
		for (auto stones = 2 + pick(2); stones > 0;) {
			const auto c = pick(static_cast<int>(plan.chambers.size()));
			if (c != plan.goal && !plan.chambers[static_cast<std::size_t>(c)].stone) {
				plan.chambers[static_cast<std::size_t>(c)].stone = true;
				stones--;
			}
		}
		// Whatever the season it is come in with : the goal at "least" changes at least ; every chamber reached
		auto good = true;
		for (const auto start : { Spring, Summer, Autumn }) {
			const auto way = Solve(plan, start);
			good = good && way && static_cast<int>(way->seasons.size()) >= least;
		}
		if (good) {
			const auto search = Explore(plan, Spring);
			for (auto c = 0; good && c < static_cast<int>(plan.chambers.size()); c++) {
				auto reached = false;
				for (auto s = 0; s < Seasons; s++) reached = reached || search.cost[static_cast<std::size_t>(c * Seasons + s)].changes < (1 << 20);
				good = reached;
			}
		}
		if (good) {
			return plan;
		}
	}
}

namespace {
	lake::Spot Corner(const lake::Chamber& c) {
		return { 1 + c.x * (lake::ChamberWidth + lake::Gap), 1 + c.y * (lake::ChamberHeight + lake::Gap) };
	}
}

lake::Spot lake::Middle(const Plan& plan, const int chamber) {
	const auto o = Corner(plan.chambers[static_cast<std::size_t>(chamber)]);
	return { o.x + ChamberWidth / 2, o.y + ChamberHeight / 2 };
}

lake::Spot lake::StoneSpot(const Plan& plan, const int chamber) {
	const auto o = Corner(plan.chambers[static_cast<std::size_t>(chamber)]);
	return { o.x + ChamberWidth - 3, o.y + ChamberHeight - 2 };
}

lake::Spot lake::StairsSpot(const Plan& plan, const int chamber, const bool down) {
	const auto o = Corner(plan.chambers[static_cast<std::size_t>(chamber)]);
	// (In the rock of its top wall, a recess : walked onto from the chamber only, never on the way elsewhere)
	return down ? Spot{ o.x + 2, o.y - 1 } : Spot{ o.x + ChamberWidth - 3, o.y - 1 };
}

lake::Blocks lake::Draw(const Plan& plan, const int floor) {
	auto blocks = Blocks{};
	blocks.cells.assign(static_cast<std::size_t>(blocks.width * blocks.height), Cell::Rock);
	const auto set = [&](const int x, const int y, const Cell cell) { blocks.cells[static_cast<std::size_t>(y * blocks.width + x)] = cell; };
	for (auto c = 0; c < static_cast<int>(plan.chambers.size()); c++) {
		const auto& chamber = plan.chambers[static_cast<std::size_t>(c)];
		if (chamber.floor != floor) {
			continue;
		}
		const auto o = Corner(chamber);
		for (auto y = 0; y < ChamberHeight; y++) {
			for (auto x = 0; x < ChamberWidth; x++) {
				set(o.x + x, o.y + y, Cell::Floor);
			}
		}
		// (A cave : its corners rock ; a cluster of crystals by one of them, 2 chambers in 3)
		for (const auto& [x, y] : { std::pair{ 0, 0 }, std::pair{ ChamberWidth - 1, 0 }, std::pair{ 0, ChamberHeight - 1 }, std::pair{ ChamberWidth - 1, ChamberHeight - 1 } }) {
			set(o.x + x, o.y + y, Cell::Rock);
		}
		const auto crystals = static_cast<int>((plan.seed * 2654435761ULL + static_cast<std::uint64_t>(c) * 40503ULL) >> 5U) % 6;
		if (crystals % 3 != 0) {
			set(o.x + 1, o.y + ChamberHeight - 2, Cell::Crystal);
		}
		if (crystals >= 3 && c != plan.goal) {
			set(o.x + ChamberWidth - 2, o.y + 1, Cell::Crystal);
		}
		if (chamber.stone) {
			const auto s = StoneSpot(plan, c);
			set(s.x, s.y, Cell::Stone);
		}
		if (c == plan.entry) {
			set(o.x + ChamberWidth / 2, o.y + ChamberHeight - 1, Cell::Entry);
		}
		if (c == plan.goal) {
			// The frozen pool : 5 x 5 of deep water, the goal in its middle
			const auto m = Middle(plan, c);
			for (auto dy = -2; dy <= 2; dy++) {
				for (auto dx = -2; dx <= 2; dx++) {
					set(m.x + dx, m.y + dy, dx == 0 && dy == 0 ? Cell::Goal : Cell::Deep);
				}
			}
		}
	}
	for (const auto& pass : plan.passes) {
		const auto& a = plan.chambers[static_cast<std::size_t>(pass.a)];
		const auto& b = plan.chambers[static_cast<std::size_t>(pass.b)];
		if (pass.stairs) {
			if (a.floor == floor) {
				const auto s = StairsSpot(plan, pass.a, true);
				set(s.x, s.y, Cell::Down);
			}
			if (b.floor == floor) {
				const auto s = StairsSpot(plan, pass.b, false);
				set(s.x, s.y, Cell::Up);
			}
			continue;
		}
		if (a.floor != floor) {
			continue;
		}
		const auto oa = Corner(a);
		if (b.x != a.x) {
			// Across the rock on the right of a, in the middle of its rows
			const auto top = oa.y + ChamberHeight / 2 - PassWidth / 2;
			for (auto y = top; y < top + PassWidth; y++) {
				for (auto x = oa.x + ChamberWidth; x < oa.x + ChamberWidth + Gap; x++) set(x, y, pass.kind);
			}
		} else {
			const auto left = oa.x + ChamberWidth / 2 - PassWidth / 2;
			for (auto x = left; x < left + PassWidth; x++) {
				for (auto y = oa.y + ChamberHeight; y < oa.y + ChamberHeight + Gap; y++) set(x, y, pass.kind);
			}
		}
	}
	return blocks;
}

namespace {
	// The way on the blocks : its states (floor, x, y, season) from the entry to the goal ; empty : none
	using State = std::array<int, 4>;
	std::vector<State> PathBlocks(const lake::Plan& plan, const int start) {
		using namespace lake;
		auto floors = std::vector<Blocks>{};
		for (auto f = 0; f < Floors; f++) floors.push_back(Draw(plan, f));
		// The stairs : a block of a floor to the one of the next (and back)
		auto stairs = std::map<std::tuple<int, int, int>, std::tuple<int, int, int>>{};
		for (const auto& pass : plan.passes) {
			if (pass.stairs) {
				const auto down = StairsSpot(plan, pass.a, true), up = StairsSpot(plan, pass.b, false);
				const auto fa = plan.chambers[static_cast<std::size_t>(pass.a)].floor, fb = plan.chambers[static_cast<std::size_t>(pass.b)].floor;
				stairs[{ fa, down.x, down.y }] = { fb, up.x, up.y };
				stairs[{ fb, up.x, up.y }] = { fa, down.x, down.y };
			}
		}
		const auto key = [](const int f, const int x, const int y, const int s) { return ((f * FloorHeight + y) * FloorWidth + x) * Seasons + s; };
		const auto size = static_cast<std::size_t>(Floors * FloorWidth * FloorHeight * Seasons);
		auto cost = std::vector<Cost>(size, Cost{ 1 << 20, 0 });
		auto parent = std::vector<int>(size, -1);
		using Item = std::pair<Cost, State>;
		auto queue = std::priority_queue<Item, std::vector<Item>, std::greater<>>{};
		const auto entry = Corner(plan.chambers[static_cast<std::size_t>(plan.entry)]);
		const auto push = [&](const Cost& c, const int from, const int f, const int x, const int y, const int s) {
			const auto k = static_cast<std::size_t>(key(f, x, y, s));
			if (c < cost[k]) {
				cost[k] = c;
				parent[k] = from;
				queue.push({ c, { f, x, y, s } });
			}
		};
		push({}, -1, 0, entry.x + ChamberWidth / 2, entry.y + ChamberHeight - 1, start);
		constexpr std::array<std::pair<int, int>, 4> Sides = { { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } } };
		while (!queue.empty()) {
			const auto [c, at] = queue.top();
			queue.pop();
			const auto [f, x, y, s] = at;
			const auto here = key(f, x, y, s);
			if (cost[static_cast<std::size_t>(here)] < c) {
				continue;
			}
			const auto& blocks = floors[static_cast<std::size_t>(f)];
			if (blocks.at(x, y) == Cell::Goal) {
				auto path = std::vector<State>{};
				for (auto k = here; k >= 0; k = parent[static_cast<std::size_t>(k)]) {
					const auto season = k % Seasons, rest = k / Seasons;
					path.push_back({ rest / (FloorWidth * FloorHeight), rest % FloorWidth, (rest / FloorWidth) % FloorHeight, season });
				}
				std::reverse(path.begin(), path.end());
				return path;
			}
			if (const auto found = stairs.find({ f, x, y }); found != stairs.end()) {
				const auto [g, u, v] = found->second;
				push({ c.changes, c.steps + 1 }, here, g, u, v, s);
			}
			for (const auto& [dx, dy] : Sides) {
				const auto cell = blocks.at(x + dx, y + dy);
				if (cell == Cell::Stone) {
					for (auto t = 0; t < Seasons; t++) {
						if (t != s) push({ c.changes + 1, c.steps }, here, f, x, y, t);
					}
				} else if (Walk(cell, s)) {
					push({ c.changes, c.steps + 1 }, here, f, x + dx, y + dy, s);
				}
			}
		}
		return {};
	}
}

int lake::SolveBlocks(const Plan& plan, const int start) {
	const auto path = PathBlocks(plan, start);
	if (path.empty()) {
		return -1;
	}
	auto changes = 0;
	for (auto k = 1u; k < path.size(); k++) changes += path[k][3] != path[k - 1][3] ? 1 : 0;
	return changes;
}

std::vector<std::string> lake::WayBlocks(const Plan& plan, const int start) {
	const auto path = PathBlocks(plan, start);
	auto way = std::vector<std::string>{};
	const auto S = [](const int v) { return std::to_string(v); };
	for (auto k = 1u; k < path.size(); k++) {
		const auto& a = path[k - 1];
		const auto& b = path[k];
		if (b[3] != a[3]) {
			way.push_back("stone " + S(a[0]) + " " + S(a[1]) + " " + S(a[2]) + " " + S(b[3]));
		} else if (b[0] != a[0]) {
			way.push_back("stairs " + S(a[0]) + " " + S(a[1]) + " " + S(a[2]));
		}
	}
	if (!path.empty()) {
		way.push_back("goal " + S(path.back()[1]) + " " + S(path.back()[2]));
	}
	return way;
}

std::string lake::Text(const Plan& plan, const int floor, const int season) {
	const auto blocks = Draw(plan, floor);
	auto out = std::string{};
	for (auto y = 0; y < blocks.height; y++) {
		for (auto x = 0; x < blocks.width; x++) {
			const auto cell = blocks.at(x, y);
			auto c = static_cast<char>(cell);
			if (cell != Cell::Rock && cell != Cell::Floor && cell != Cell::Stone && cell != Cell::Up && cell != Cell::Down && cell != Cell::Entry && cell != Cell::Crystal) {
				switch (LookOf(cell, season)) {
				case Look::Water: c = '~'; break;
				case Look::Ice: c = cell == Cell::Goal ? 'G' : '='; break;
				case Look::Bed: c = ','; break;
				case Look::Lily: c = 'o'; break;
				case Look::Leaves: c = '%'; break;
				case Look::IceWall: c = 'I'; break;
				case Look::Crystal: c = 'c'; break;
				default: c = '.'; break;
				}
			}
			out += c;
		}
		out += '\n';
	}
	return out;
}
