// tools/route-lab : the route of a world (World/Dungeon/Route : what the trainer does, in which order), without the game.
//   sad_route_lab show <seed> [today]          the small dungeons of each land (where, their theme, their ability), the masterpieces, then the
//                                               route from the start of each faction, a round a line ("today" : the rules of today, the
//                                               masterpieces opened by the strokes, the Croquis outdoors)
//   sad_route_lab check <first> <last> [jobs]  each world : its small dungeons placed, every goal reached from the start of each faction ; a line each
//   sad_route_lab test <first> <last>          check, exit 1 on a world that cannot be finished
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>
#include "Game/Gameplay/World/Borders/Borders.h"
#include "Game/Gameplay/World/Dungeon/Places.h"
#include "Game/Gameplay/World/Dungeon/Route.h"
#include "Game/Gameplay/World/Generation/Region.h"

namespace {
	using borders::Land;
	const char* LandName(const int land) {
		static const char* names[] = { "Pinceaux", "Racines", "Forges", "Marees", "Valley", "Beyond", "Paper" };
		return names[land];
	}

	struct World {
		std::int64_t seed = 0;
		std::string refused;
		// The problems of its route (empty : it can be finished from the start of each faction)
		std::string problems;
		std::string smalls;
		long long ms = 0;
		// Its plan (the islands added), for show
		std::optional<borders::Plan> plan;
	};

	World Judge(const std::int64_t seed, const bool detail) {
		const auto t0 = std::chrono::steady_clock::now();
		auto out = World{ seed };
		auto world = worldgen::Infinite{ seed };
		const auto plan = borders::Fit(world);
		if (!plan) {
			out.refused = "no borders fit";
			return out;
		}
		world.setStart(plan->village);
		auto b = borders::Borders{ *plan, seed };
		b.addIslands(world);
		out.plan = b.plan();
		const auto places = dungeon::Places{ world, &b };
		const auto& smalls = places.smalls(world);
		for (auto l = 0; l < borders::Lands; l++) {
			for (std::size_t i = 0; i < 2; i++) {
				const auto& s = smalls[static_cast<std::size_t>(l)][i];
				if (!s) {
					out.problems += std::string{ " no room for small dungeon " } + std::to_string(i) + " of the " + LandName(l) + ";";
					continue;
				}
				const auto region = worldgen::RegionOf(s->entrance.first, s->entrance.second);
				if (detail) {
					out.smalls += std::string{ "  " } + LandName(l) + " " + std::to_string(i) + " : " + std::to_string(s->entrance.first) + " " + std::to_string(s->entrance.second)
						+ " (region " + std::to_string(region.first) + " " + std::to_string(region.second) + "), theme " + LandName(s->theme) + ", gives "
						+ route::Name(route::SmallAbility[static_cast<std::size_t>(l)][i]) + "\n";
				}
				if (s->theme == l || b.landAt(s->entrance.first, s->entrance.second) != static_cast<Land>(l)) {
					out.problems += std::string{ " small dungeon " } + std::to_string(i) + " of the " + LandName(l) + " misplaced;";
				}
			}
			const auto& pair = smalls[static_cast<std::size_t>(l)];
			if (pair[0] && pair[1] && pair[0]->theme == pair[1]->theme) {
				out.problems += std::string{ " both small dungeons of the " } + LandName(l) + " of the same theme;";
			}
		}
		// (The neutral structures : an old outpost and a painter's camp in each land)
		const auto& neutrals = places.neutrals(world);
		for (auto l = 0; l < borders::Lands; l++) {
			for (std::size_t k = 0; k < dungeon::Places::Neutrals; k++) {
				const auto& n = neutrals[static_cast<std::size_t>(l)][k];
				const auto* what = k == 0 ? "outpost" : k == 1 ? "camp" : "castle";
				if (!n) {
					out.problems += std::string{ " no room for the " } + what + " of the " + LandName(l) + ";";
				} else if (detail) {
					out.smalls += std::string{ "  " } + LandName(l) + " " + what + " : " + std::to_string(n->first) + " " + std::to_string(n->second) + "\n";
				}
			}
		}
		// (The peaks : one in each land)
		const auto& peaks = places.peaks(world);
		for (auto l = 0; l < borders::Lands; l++) {
			const auto& p = peaks[static_cast<std::size_t>(l)];
			if (!p) {
				out.problems += std::string{ " no peak in the " } + LandName(l) + ";";
			} else if (detail) {
				out.smalls += std::string{ "  " } + LandName(l) + " peak : " + std::to_string(p->first) + " " + std::to_string(p->second) + ", height " + std::to_string(world.height(p->first, p->second)) + "\n";
			}
		}
		// (The peaks of the Beyond around the start : a square of 6 x 6 regions each)
		if (detail) {
			const auto home = worldgen::RegionOf(plan->start.first, plan->start.second);
			auto beyond = 0;
			for (auto sy = worldgen::FloorDiv(home.second, 6) - 2; sy <= worldgen::FloorDiv(home.second, 6) + 2; sy++) {
				for (auto sx = worldgen::FloorDiv(home.first, 6) - 2; sx <= worldgen::FloorDiv(home.first, 6) + 2; sx++) {
					beyond += places.beyondPeak(world, sx, sy) ? 1 : 0;
				}
			}
			out.smalls += "  peaks of the Beyond in the 5 x 5 squares around the start : " + std::to_string(beyond) + "\n";
			if (const auto near = places.beyondPeak(world, worldgen::FloorDiv(home.first, 6), worldgen::FloorDiv(home.second, 6))) {
				out.smalls += "  the peak of the Beyond of the square of the start : " + std::to_string(near->first) + " " + std::to_string(near->second) + "\n";
			}
		}
		if (places.masterpieces().size() != 3) {
			out.problems += " " + std::to_string(places.masterpieces().size()) + " masterpieces placed of 3;";
		}
		const auto r = route::Of(b.plan(), route::Rules{});
		for (auto f = 0; f < borders::Lands; f++) {
			const auto walk = route::Solve(r, f);
			for (const auto& [id, why] : walk.unreached) {
				out.problems += std::string{ " from the " } + LandName(f) + ", " + id + " never (" + why + ");";
			}
		}
		out.ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
		return out;
	}

	int Show(const std::int64_t seed, const bool today) {
		const auto judged = Judge(seed, true);
		if (!judged.refused.empty()) {
			std::printf("world %lld refused : %s\n", static_cast<long long>(seed), judged.refused.c_str());
			return 1;
		}
		auto world = worldgen::Infinite{ seed };
		const auto& plan = judged.plan;
		world.setStart(plan->village);
		const auto b = borders::Borders{ *plan, seed };
		const auto places = dungeon::Places{ world, &b };
		std::printf("world %lld, start %d %d\nsmall dungeons, neutral structures :\n%s", static_cast<long long>(seed), plan->start.first, plan->start.second, judged.smalls.c_str());
		for (const auto& [region, faction] : places.masterpieces()) {
			std::printf("  masterpiece of the %s : region %d %d\n", LandName(faction), region.first, region.second);
		}
		auto rules = route::Rules{};
		rules.smallDungeons = rules.croquisInside = !today;
		const auto r = route::Of(b.plan(), rules);
		auto words = std::map<std::string, std::string>{};
		for (const auto& g : r.goals) {
			words[g.id] = g.words;
		}
		for (auto f = 0; f < borders::Lands; f++) {
			const auto walk = route::Solve(r, f);
			std::printf("from the %s (%zu rounds) :\n", LandName(f), walk.rounds.size());
			for (std::size_t n = 0; n < walk.rounds.size(); n++) {
				auto line = std::string{};
				for (const auto& id : walk.rounds[n]) {
					line += (line.empty() ? "" : ", ") + id;
				}
				std::printf("  %zu. %s\n", n + 1, line.c_str());
			}
			for (const auto& [id, why] : walk.unreached) {
				std::printf("  never : %s (%s) : %s\n", id.c_str(), words[id].c_str(), why.c_str());
			}
		}
		std::printf("%s\n", judged.problems.empty() ? "ok" : ("problems :" + judged.problems).c_str());
		return judged.problems.empty() ? 0 : 1;
	}

	int Checks(const std::int64_t first, const std::int64_t last, const int jobs, const bool test) {
		auto results = std::vector<World>(static_cast<std::size_t>(last - first + 1));
		auto next = std::atomic<std::int64_t>{ first };
		auto threads = std::vector<std::thread>{};
		for (auto j = 0; j < jobs; j++) {
			threads.emplace_back([&] {
				for (auto s = next++; s <= last; s = next++) {
					results[static_cast<std::size_t>(s - first)] = Judge(s, false);
				}
			});
		}
		for (auto& t : threads) {
			t.join();
		}
		auto refused = 0, bad = 0;
		auto slowest = 0LL;
		for (const auto& w : results) {
			slowest = std::max(slowest, w.ms);
			if (!w.refused.empty()) {
				refused++;
				std::printf("world %lld : refused (%s)\n", static_cast<long long>(w.seed), w.refused.c_str());
			} else if (!w.problems.empty()) {
				bad++;
				std::printf("world %lld :%s\n", static_cast<long long>(w.seed), w.problems.c_str());
			} else if (!test) {
				std::printf("world %lld : ok (%lld ms)\n", static_cast<long long>(w.seed), w.ms);
			}
		}
		std::printf("%zu worlds : %d refused, %d that cannot be finished ; the slowest %lld ms\n", results.size(), refused, bad, slowest);
		return test && bad > 0 ? 1 : 0;
	}
}

int main(int argc, char** argv) {
	const auto mode = std::string{ argc > 1 ? argv[1] : "" };
	if ((mode == "check" || mode == "test") && argc >= 4) {
		const auto jobs = argc > 4 ? std::atoi(argv[4]) : static_cast<int>(std::max(1U, std::thread::hardware_concurrency()));
		return Checks(std::atoll(argv[2]), std::atoll(argv[3]), jobs, mode == "test");
	}
	if (mode == "show" && argc >= 3) {
		return Show(std::atoll(argv[2]), argc > 3 && std::string{ argv[3] } == "today");
	}
	std::fprintf(stderr, "sad_route_lab show <seed> [today] | check <first> <last> [jobs] | test <first> <last>\n");
	return 2;
}
