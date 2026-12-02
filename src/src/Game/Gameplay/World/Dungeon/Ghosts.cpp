#include "Ghosts.h"
#include <algorithm>
#include <cmath>
#include <deque>
#include <random>
#include <unordered_map>

namespace {
	using ghosts::Block;
	constexpr Block Sides[4] = { { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 } };
	constexpr Block Facings[8] = { { 1, 0 }, { 1, 1 }, { 0, 1 }, { -1, 1 }, { -1, 0 }, { -1, -1 }, { 0, -1 }, { 1, -1 } };

	int Far(const Block& a, const Block& b) {
		return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y);
	}

	int GhostAt(const ghosts::State& s, const Block& b) {
		for (auto k = 0u; k < s.ghosts.size(); k++) {
			if (s.ghosts[k] == b) {
				return static_cast<int>(k);
			}
		}
		return -1;
	}
}

ghosts::State ghosts::Start(const Room& room) {
	auto s = State{};
	s.trainer = room.door;
	s.facing = { 0, room.door == room.top && room.top != room.bottom ? 1 : -1 };
	s.ghosts = room.ghosts;
	s.painted.assign(room.ghosts.size(), false);
	s.filled.assign(room.outlines.size(), false);
	return s;
}

bool ghosts::Seen(const Block& trainer, const Block& facing, const Block& ghost) {
	const auto vx = ghost.x - trainer.x, vy = ghost.y - trainer.y;
	const auto dot = vx * facing.x + vy * facing.y;
	if (dot <= 0) {
		return false;
	}
	// cos 60 = 1 / 2 : dot^2 >= |v|^2 |f|^2 / 4
	return 4 * dot * dot >= (vx * vx + vy * vy) * (facing.x * facing.x + facing.y * facing.y);
}

void ghosts::Reset(const Room& room, State& state) {
	state.trainer = room.door;
	state.facing = { 0, room.door == room.top && room.top != room.bottom ? 1 : -1 };
	state.clock = 0;
	for (auto k = 0u; k < state.ghosts.size(); k++) {
		if (!state.painted[k]) {
			state.ghosts[k] = room.ghosts[k];
		}
	}
	// (A restless one back where it started : that block taken by one painted since, it waits beside... never : the outlines are never
	// where the ghosts start)
}

bool ghosts::Cleared(const State& state) {
	return std::all_of(state.filled.begin(), state.filled.end(), [](const bool f) { return f; });
}

ghosts::Event ghosts::Move(const Room& room, State& state) {
	auto event = Event::None;
	for (auto k = 0u; k < state.ghosts.size(); k++) {
		const auto at = state.ghosts[k];
		if (state.painted[k] || Seen(state.trainer, state.facing, at)) {
			continue;
		}
		auto best = Far(at, state.trainer);
		auto to = at;
		for (const auto& side : Sides) {
			const auto n = Block{ at.x + side.x, at.y + side.y };
			if (room.wallAt(n.x, n.y) || GhostAt(state, n) >= 0) {
				continue;
			}
			if (const auto far = Far(n, state.trainer); far < best) {
				best = far;
				to = n;
			}
		}
		if (to == at) {
			continue;
		}
		if (to == state.trainer) {
			Reset(room, state);
			return Event::Touched;
		}
		state.ghosts[k] = to;
		for (auto o = 0u; o < room.outlines.size(); o++) {
			if (!state.filled[o] && room.outlines[o] == to) {
				state.filled[o] = true;
				state.painted[k] = true;
				event = Event::Painted;
				break;
			}
		}
	}
	return event == Event::Painted && Cleared(state) ? Event::Cleared : event;
}

ghosts::Event ghosts::Act(const Room& room, State& state, const Action& action) {
	if (action.kind == Action::Step) {
		state.facing = action.d;
		const auto to = Block{ state.trainer.x + action.d.x, state.trainer.y + action.d.y };
		if (const auto g = GhostAt(state, to); g >= 0) {
			if (!state.painted[static_cast<std::size_t>(g)]) {
				Reset(room, state);
				return Event::Touched;
			}
		} else if (!room.wallAt(to.x, to.y)) {
			state.trainer = to;
		}
	} else if (action.kind == Action::Turn) {
		state.facing = action.d;
	}
	if (++state.clock < Tick) {
		return Event::None;
	}
	state.clock = 0;
	return Move(room, state);
}

ghosts::Room ghosts::Make(const std::uint32_t seed, const int count, const int width, const int height) {
	auto rng = std::mt19937{ seed };
	const auto pick = [&](const int n) { return static_cast<int>(rng() % static_cast<std::uint32_t>(n)); };
	for (;;) {
		auto room = Room{};
		room.width = width;
		room.height = height;
		room.wall.assign(static_cast<std::size_t>(width * height), 0);
		for (auto y = 0; y < height; y++) {
			for (auto x = 0; x < width; x++) {
				if (x == 0 || y == 0 || x == width - 1 || y == height - 1) {
					room.wall[static_cast<std::size_t>(y * width + x)] = 1;
				}
			}
		}
		room.bottom = { width / 2, height - 2 };
		room.top = { width / 2, 1 };
		room.door = room.bottom;
		const auto free = [&](const Block& b) {
			if (room.wallAt(b.x, b.y) || b == room.bottom || b == room.top) {
				return false;
			}
			for (const auto& o : room.outlines) if (o == b) return false;
			for (const auto& g : room.ghosts) if (g == b) return false;
			return true;
		};
		const auto cheb = [](const Block& a, const Block& b) { return std::max(std::abs(a.x - b.x), std::abs(a.y - b.y)); };
		// A few rocks, never by the door
		for (auto rocks = 3 + pick(4); rocks > 0;) {
			const auto b = Block{ 1 + pick(width - 2), 1 + pick(height - 2) };
			if (free(b) && cheb(b, room.bottom) > 2 && cheb(b, room.top) > 2) {
				room.wall[static_cast<std::size_t>(b.y * width + b.x)] = 1;
				rocks--;
			}
		}
		auto tries = 0;
		while (static_cast<int>(room.outlines.size()) < count && tries++ < 400) {
			const auto b = Block{ 1 + pick(width - 2), 1 + pick(height - 2) };
			auto apart = cheb(b, room.bottom) >= 3 && cheb(b, room.top) >= 3;
			for (const auto& o : room.outlines) apart = apart && cheb(o, b) >= 2;
			if (free(b) && apart) {
				room.outlines.push_back(b);
			}
		}
		while (static_cast<int>(room.ghosts.size()) < count && tries++ < 800) {
			const auto b = Block{ 1 + pick(width - 2), 1 + pick(height - 2) };
			auto apart = cheb(b, room.bottom) >= 4 && cheb(b, room.top) >= 4;
			for (const auto& o : room.outlines) apart = apart && cheb(o, b) >= 2;
			for (const auto& g : room.ghosts) apart = apart && cheb(g, b) >= 2;
			if (free(b) && apart) {
				room.ghosts.push_back(b);
			}
		}
		if (static_cast<int>(room.ghosts.size()) < count) {
			continue;
		}
		// All of it reached from the door
		auto seen = std::vector<std::uint8_t>(room.wall.size(), 0);
		auto queue = std::deque<Block>{ room.door };
		seen[static_cast<std::size_t>(room.door.y * width + room.door.x)] = 1;
		while (!queue.empty()) {
			const auto b = queue.front();
			queue.pop_front();
			for (const auto& side : Sides) {
				const auto n = Block{ b.x + side.x, b.y + side.y };
				if (!room.wallAt(n.x, n.y) && !seen[static_cast<std::size_t>(n.y * width + n.x)]) {
					seen[static_cast<std::size_t>(n.y * width + n.x)] = 1;
					queue.push_back(n);
				}
			}
		}
		auto reached = seen[static_cast<std::size_t>(room.top.y * width + room.top.x)] != 0;
		for (const auto& b : room.outlines) reached = reached && seen[static_cast<std::size_t>(b.y * width + b.x)];
		for (const auto& b : room.ghosts) reached = reached && seen[static_cast<std::size_t>(b.y * width + b.x)];
		if (reached) {
			return room;
		}
	}
}

ghosts::Room ghosts::Entered(Room room, const bool top) {
	room.door = top ? room.top : room.bottom;
	return room;
}

namespace {
	// A state as a number : the trainer, where it faces, the clock, each ghost (its block), what is painted
	std::uint64_t Key(const ghosts::Room& room, const ghosts::State& s) {
		const auto cell = [&](const Block& b) { return static_cast<std::uint64_t>(b.y * room.width + b.x); };
		auto facing = 0u;
		for (auto k = 0u; k < 8; k++) if (Facings[k] == s.facing) facing = k;
		auto key = cell(s.trainer) | (static_cast<std::uint64_t>(facing) << 8) | (static_cast<std::uint64_t>(s.clock) << 11);
		auto shift = 12u;
		for (auto k = 0u; k < s.ghosts.size(); k++, shift += 9) {
			key |= (cell(s.ghosts[k]) | (static_cast<std::uint64_t>(s.painted[k]) << 8)) << shift;
		}
		return key;
	}
}

std::optional<std::vector<ghosts::Action>> ghosts::Solve(const Room& room, const std::size_t most) {
	struct Node {
		State state;
		std::size_t parent;
		Action action;
	};
	auto actions = std::vector<Action>{ { Action::Wait, {} } };
	for (const auto& side : Sides) actions.push_back({ Action::Step, side });
	for (const auto& facing : Facings) actions.push_back({ Action::Turn, facing });
	auto nodes = std::vector<Node>{ { Start(room), 0, {} } };
	auto seen = std::unordered_map<std::uint64_t, std::size_t>{ { Key(room, nodes[0].state), 0 } };
	for (auto i = std::size_t{ 0 }; i < nodes.size() && nodes.size() < most; i++) {
		for (const auto& action : actions) {
			if (action.kind == Action::Turn && action.d == nodes[i].state.facing) {
				continue;
			}
			auto next = nodes[i].state;
			const auto event = Act(room, next, action);
			if (event == Event::Touched) {
				continue;
			}
			if (event == Event::Cleared) {
				auto way = std::vector<Action>{ action };
				for (auto n = i; n != 0; n = nodes[n].parent) {
					way.push_back(nodes[n].action);
				}
				std::reverse(way.begin(), way.end());
				return way;
			}
			if (seen.emplace(Key(room, next), nodes.size()).second) {
				nodes.push_back({ std::move(next), i, action });
			}
		}
	}
	return std::nullopt;
}

std::string ghosts::Draw(const Room& room, const State* state) {
	auto out = std::string{};
	for (auto y = 0; y < room.height; y++) {
		for (auto x = 0; x < room.width; x++) {
			const auto b = Block{ x, y };
			auto c = room.wallAt(x, y) ? '#' : '.';
			if (b == room.door) c = 'D';
			for (auto o = 0u; o < room.outlines.size(); o++) {
				if (room.outlines[o] == b) c = state != nullptr && state->filled[o] ? 'O' : 'o';
			}
			const auto& at = state != nullptr ? state->ghosts : room.ghosts;
			for (auto g = 0u; g < at.size(); g++) {
				if (at[g] == b) c = state != nullptr && state->painted[g] ? 'G' : 'g';
			}
			if (state != nullptr && state->trainer == b) c = 'T';
			out += c;
		}
		out += '\n';
	}
	return out;
}
