// tools/route-lab : the route of a world (World/Dungeon/Route : what the trainer does, in which order), without the game.
//   sad_route_lab show <seed> [today]          the small dungeons of each land (where, their theme, their ability), the masterpieces, then the
//                                               route from the start of each faction, a round a line ("today" : the rules of today, the
//                                               masterpieces opened by the strokes, the Croquis outdoors)
//   sad_route_lab check <first> <last> [jobs]  each world : its small dungeons placed, every goal reached from the start of each faction ; a line each
//   sad_route_lab test <first> <last>          check, exit 1 on a world that cannot be finished
//   sad_route_lab guardians <seed>             the guardians of the small dungeons of a world : their species, their level as they are fought
//   sad_route_lab climbs <first> <last> [jobs]  the peaks of each world (each land's, the Beyond's of the square of the start) : the fewest terraces
//                                               climbed from the edge of its region to its summit (the dabs it takes : the palette does not refill
//                                               there ; walking, the stairs and the drops cost nothing), its region built as the game builds it
//   sad_route_lab volcano <seed> [half]          the volcano of a world (Places::volcanoes) : its ring of lava drawn (L), closed or where it
//                                               leaks, its inside reached once crossed, a block before the lava to warp to
//   sad_route_lab volcanoes <first> <last> [jobs]  the same for each world, a line each ; exit 1 on a leak
//   sad_route_lab sites <first> <last>          each world : every small dungeon placed has its site, its region planned as the game writes it
//                                               (InfiniteWriter, in build/tmp/sites) ; exit 1 on one missing (its land, which, its place)
#include "Game/Packs/Packs.h"
#include "Game/Gameplay/World/Hooks/ScriptHooks.h"
#include "Game/Gameplay/World/Generation/Biomes.h"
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
#include "Game/Gameplay/World/Generation/Layers.h"
#include "Game/Gameplay/World/Generation/Climb.h"
#include "Game/Gameplay/World/Dungeon/Moat.h"
#include "Game/Gameplay/World/Dungeon/Catalog.h"
#include "Game/Gameplay/World/Dungeon/DungeonFiles.h"
#include "Game/Gameplay/World/Generation/InfiniteFiles.h"
#include <filesystem>
#include <cctype>
#include <deque>
#include <set>
#include <fstream>

namespace {
	using borders::Land;
	std::string LandName(const int land) {
		if (land >= borders::ValleyNumber) {
			static const char* others[] = { "Valley", "Beyond", "Paper" };
			return others[land - borders::ValleyNumber];
		}
		auto name = borders::Lands().keys[static_cast<std::size_t>(land)];
		name[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(name[0])));
		return name;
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
		for (auto l = 0; l < borders::LandCount(); l++) {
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
						+ route::Name(route::SmallAbilityOf(l, static_cast<int>(i))) + "\n";
				}
				// (Its theme a neighbour's ; a land alone in the ring : its own)
				if ((s->theme == l && borders::Rays() > 0) || b.landAt(s->entrance.first, s->entrance.second) != static_cast<Land>(l)) {
					out.problems += std::string{ " small dungeon " } + std::to_string(i) + " of the " + LandName(l) + " misplaced;";
				}
			}
			const auto& pair = smalls[static_cast<std::size_t>(l)];
			if (pair[0] && pair[1] && pair[0]->theme == pair[1]->theme && borders::RingCount() > 2) {
				out.problems += std::string{ " both small dungeons of the " } + LandName(l) + " of the same theme;";
			}
		}
		// (The neutral structures : an old outpost and a painter's camp in each land)
		const auto& neutrals = places.neutrals(world);
		for (auto l = 0; l < borders::LandCount(); l++) {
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
		// (The valley's : an outpost, a camp, a lookout tower)
		const auto& valley = places.valleyNeutrals(world);
		for (std::size_t k = 0; k < dungeon::Places::Neutrals; k++) {
			const auto* what = k == 0 ? "outpost" : k == 1 ? "camp" : "lookout";
			if (!valley[k] && borders::HasValley()) {
				out.problems += std::string{ " no room for the " } + what + " of the valley;";
			} else if (detail) {
				out.smalls += std::string{ "  Valley " } + what + " : " + std::to_string(valley[k]->first) + " " + std::to_string(valley[k]->second) + "\n";
			}
		}
		// (The peaks : one in each land)
		const auto& peaks = places.peaks(world);
		for (auto l = 0; l < borders::LandCount(); l++) {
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
		// (The home land's in the region of the start when it stands in the valley, dungeon::HomeInValley)
		const auto masterpieces = static_cast<std::size_t>(borders::LandCount() - (dungeon::HomeInValley() ? 1 : 0));
		if (places.masterpieces().size() != masterpieces) {
			out.problems += " " + std::to_string(places.masterpieces().size()) + " masterpieces placed of " + std::to_string(masterpieces) + ";";
		}
		const auto r = route::Of(b.plan(), route::Rules{});
		for (auto f = 0; f < borders::LandCount(); f++) {
			const auto walk = route::Solve(r, f);
			for (const auto& [id, why] : walk.unreached) {
				out.problems += std::string{ " from the " } + LandName(f) + ", " + id + " never (" + why + ");";
			}
		}
		out.ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
		return out;
	}

	// Every small dungeon a world places has a site in its region (DungeonFiles SmallSiteOf : open ground near its place), the region
	// planned as the game writes it
	int Sites(const std::int64_t first, const std::int64_t last) {
		auto missing = 0;
		for (auto seed = first; seed <= last; seed++) {
			const auto t0 = std::chrono::steady_clock::now();
			const auto folder = std::filesystem::path{ "build/tmp/sites" } / std::to_string(seed);
			std::filesystem::remove_all(folder);
			std::filesystem::create_directories(folder);
			auto writer = worldgen::InfiniteWriter{ seed, folder.string() + "/", folder.string() + "/" };
			writer.prepare();
			auto line = std::string{};
			auto count = 0;
			for (const auto& [land, which, at] : writer.smallPlaces()) {
				const auto region = worldgen::RegionOf(at.first, at.second);
				const auto ids = writer.smallsIn(region.first, region.second);
				const auto found = std::any_of(ids.begin(), ids.end(), [land = land, which = which](const std::string& id) {
					return id.size() > 2 && id.compare(id.size() - 2, 2, std::to_string(land) + std::to_string(which)) == 0 && id.find("_petit_") != std::string::npos;
				});
				count++;
				if (!found) {
					missing++;
					line += " no site for the small dungeon " + std::to_string(which) + " of the " + LandName(land) + " (" + std::to_string(at.first) + " " + std::to_string(at.second) + ");";
				}
			}
			std::printf("world %lld : %d small dungeons%s (%lld ms)\n", static_cast<long long>(seed), count, line.empty() ? ", each its site" : line.c_str(),
				static_cast<long long>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count()));
			std::fflush(stdout);
			std::filesystem::remove_all(folder);
		}
		return missing == 0 ? 0 : 1;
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
			std::printf("  masterpiece of the %s : region %d %d\n", LandName(faction).c_str(), region.first, region.second);
		}
		auto rules = route::Rules{};
		rules.smallDungeons = rules.croquisInside = !today;
		const auto r = route::Of(b.plan(), rules);
		auto words = std::map<std::string, std::string>{};
		for (const auto& g : r.goals) {
			words[g.id] = g.words;
		}
		for (auto f = 0; f < borders::LandCount(); f++) {
			const auto walk = route::Solve(r, f);
			std::printf("from the %s (%zu rounds) :\n", LandName(f).c_str(), walk.rounds.size());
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

	// The fewest climbs from the edge of a region to its highest block walked on (a climb : from a block walked on, 1 to 3 blocks not walked on
	// ahead, then a block walked on higher : GridMovementSystem::climb, its reach ; a drop the other way costs nothing), -1 : not reached
	int Climbs(const worldgen::World& world, int rx, int ry, const worldgen::Block& top) {
		constexpr auto Side = worldgen::Region;
		const auto x0 = rx * Side, y0 = ry * Side;
		const auto in = [&](int x, int y) { return x >= x0 && x < x0 + Side && y >= y0 && y < y0 + Side; };
		// (The summit : the highest block walked on, the nearest to the top of the plan between two as high : InfiniteFiles)
		auto summit = std::optional<std::tuple<int, double, int, int>>{};
		for (auto y = y0 + 4; y < y0 + Side - 4; y++) {
			for (auto x = x0 + 4; x < x0 + Side - 4; x++) {
				if (world.walk(x, y) && world.walk(x, y + 1)) {
					const auto key = std::make_tuple(-world.terrain().level(x, y), std::hypot(x - top.first, y - top.second), y, x);
					if (!summit || key < *summit) {
						summit = key;
					}
				}
			}
		}
		if (!summit) {
			return -1;
		}
		auto cost = std::vector<int>(static_cast<std::size_t>(Side * Side), 1 << 20);
		const auto at = [&](int x, int y) -> int& { return cost[static_cast<std::size_t>((y - y0) * Side + (x - x0))]; };
		auto queue = std::deque<std::pair<int, int>>{};
		for (auto k = 0; k < Side; k++) {
			for (const auto& [x, y] : { std::pair{ x0 + k, y0 }, std::pair{ x0 + k, y0 + Side - 1 }, std::pair{ x0, y0 + k }, std::pair{ x0 + Side - 1, y0 + k } }) {
				if (world.walk(x, y) && at(x, y) > 0) {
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
				if (in(nx, ny) && world.walk(nx, ny) && at(nx, ny) > c) {
					at(nx, ny) = c;
					queue.emplace_front(nx, ny);
				}
				// (Over the cliff ahead : up, a climb ; down, a drop)
				auto k = 1;
				while (k <= 3 && in(x + d[0] * k, y + d[1] * k) && !world.walk(x + d[0] * k, y + d[1] * k)) {
					k++;
				}
				const auto tx = x + d[0] * k, ty = y + d[1] * k;
				if (k >= 2 && k <= 4 && in(tx, ty) && world.walk(tx, ty)) {
					const auto up = world.terrain().level(tx, ty) > world.terrain().level(x, y);
					const auto next = c + (up ? 1 : 0);
					if (at(tx, ty) > next) {
						at(tx, ty) = next;
						up ? queue.emplace_back(tx, ty) : queue.emplace_front(tx, ty);
					}
				}
			}
		}
		const auto found = at(std::get<3>(*summit), std::get<2>(*summit));
		return found >= (1 << 20) ? -1 : found;
	}

	// A peak drawn around the top of its plan : a block a character, its level (0 .. 9), "#" a cliff, "~" water, "T" something standing there,
	// "=" a stair (iced), "*" the summit
	// reached, "+" the top of the plan
	int PeakMap(const std::int64_t seed, const std::string& which, const int half) {
		const auto root = std::string{ SAD_RESOURCES } + "/Worldgen";
		auto shapesFile = std::ifstream{ root + "/shapes.txt" };
		const auto shapes = worldgen::Shapes::Parse(shapesFile);
		const auto templates = worldgen::LoadRoomTemplates(root + "/rooms");
		auto plain = worldgen::Infinite{ seed };
		const auto plan = borders::Fit(plain);
		if (!plan) {
			return 1;
		}
		plain.setStart(plan->village);
		auto b = borders::Borders{ *plan, seed };
		b.addIslands(plain);
		const auto places = dungeon::Places{ plain, &b };
		auto infinite = worldgen::Infinite{ seed };
		infinite.setStart(plan->village);
		infinite.setMoats([&plain, &places](int rx, int ry) { return dungeon::MoatOf(plain, places, rx, ry); });
		infinite.setPeaks([&plain, &places](int rx, int ry) { return places.peakOf(plain, rx, ry); });
		auto top = std::optional<worldgen::Block>{};
		for (auto l = 0; l < borders::LandCount(); l++) {
			if (which == LandName(l)) {
				top = places.peaks(plain)[static_cast<std::size_t>(l)];
			}
		}
		if (!top) {
			const auto home = worldgen::RegionOf(plan->start.first, plan->start.second);
			top = places.beyondPeak(plain, worldgen::FloorDiv(home.first, 6), worldgen::FloorDiv(home.second, 6));
		}
		const auto region = worldgen::RegionOf(top->first, top->second);
		auto builder = worldgen::RegionBuilder{ infinite, region.first, region.second };
		auto world = builder.build(shapes, templates);
		{
			const auto& iced = world->terrain().stairs();
			auto clear = std::vector<worldgen::Block>{};
			for (const auto& [x, y] : worldgen::WayUp(world->terrain(), region.first, region.second, *top, [&iced](int x, int y) { return iced.count({ x, y }) > 0; }, which == "Beyond" ? worldgen::BigClimbMargin : worldgen::ClimbMargin)) {
				for (const auto& [dx, dy] : { worldgen::Block{ 0, 0 }, worldgen::Block{ 1, 0 }, worldgen::Block{ -1, 0 }, worldgen::Block{ 0, 1 }, worldgen::Block{ 0, -1 } }) {
					clear.emplace_back(x + dx, y + dy);
				}
			}
			builder.setClear(clear);
			world = builder.build(shapes, templates);
		}
		const auto& stairs = world->terrain().stairs();
		const auto summit = worldgen::SummitOf(*world, region.first, region.second, *top, [&stairs](int x, int y) { return stairs.count({ x, y }) > 0; }, which == "Beyond" ? worldgen::BigClimbMargin : worldgen::ClimbMargin);
		std::printf("rise at the top %d, its level %d\n", infinite.peakRise(top->first, top->second), world->terrain().level(top->first, top->second));
		std::printf("top %d %d, summit %s\n", top->first, top->second, summit ? (std::to_string(summit->at.first) + " " + std::to_string(summit->at.second) + " climbs " + std::to_string(summit->climbs)).c_str() : "none");
		// (Under its eternal snow : the level as a letter, a for 0 ; Infinite::InSnow)
		const auto peak = places.peakOf(plain, region.first, region.second);
		auto snowy = 0;
		for (auto y = top->second - half; y <= top->second + half; y++) {
			auto line = std::string{};
			for (auto x = top->first - half; x <= top->first + half; x++) {
				const auto snow = peak && worldgen::Infinite::InSnow(*peak, x, y, seed);
				snowy += snow ? 1 : 0;
				char c = static_cast<char>((snow ? 'a' : '0') + world->terrain().level(x, y));
				const auto low = world->terrain().lowMask(x, y);
				if (stairs.count({ x, y }) > 0) {
					c = '=';
				} else if (world->terrain().ground(x, y) == worldgen::Ground::Water) {
					c = '~';
				} else if (low[0] || low[1] || low[2] || low[3]) {
					c = '#';
				} else if (!world->walk(x, y)) {
					c = 'T';
				}
				if (summit && summit->at == worldgen::Block{ x, y }) {
					c = '*';
				}
				if (worldgen::Block{ x, y } == *top) {
					c = '+';
				}
				line += c;
			}
			std::printf("%s\n", line.c_str());
		}
		std::printf("under its eternal snow : %d blocks of the map (radius %d)\n", snowy, peak ? peak->snow : 0);
		const auto costs = worldgen::GroundClimbs(world->terrain(), region.first, region.second, [&stairs](int x, int y) { return stairs.count({ x, y }) > 0; });
		{
			auto reached = 0, walkable = 0, edge = 0;
			const auto rx0 = region.first * worldgen::Region, ry0 = region.second * worldgen::Region;
			for (auto i = 0u; i < costs.size(); i++) {
				reached += costs[i] < (1 << 20) ? 1 : 0;
			}
			for (auto y = ry0; y < ry0 + worldgen::Region; y++) {
				for (auto x = rx0; x < rx0 + worldgen::Region; x++) {
					const auto low = world->terrain().lowMask(x, y);
					const auto w = world->terrain().ground(x, y) != worldgen::Ground::Water && !(low[0] || low[1] || low[2] || low[3]);
					walkable += w ? 1 : 0;
					edge += w && (x == rx0 || y == ry0 || x == rx0 + worldgen::Region - 1 || y == ry0 + worldgen::Region - 1) ? 1 : 0;
				}
			}
			std::printf("ground : %d walkable, %d on the edge, %d reached ; the window %s\n", walkable, edge, reached, world->terrain().inside(rx0, ry0) ? "holds the region" : "does not hold the region");
		}
		std::printf("climbs on the ground alone (. not reached) :\n");
		for (auto y = top->second - half; y <= top->second + half; y++) {
			auto line = std::string{};
			for (auto x = top->first - half; x <= top->first + half; x++) {
				const auto i = (x - region.first * worldgen::Region) + worldgen::Region * (y - region.second * worldgen::Region);
				const auto inside = x >= region.first * worldgen::Region && x < (region.first + 1) * worldgen::Region && y >= region.second * worldgen::Region && y < (region.second + 1) * worldgen::Region;
				const auto c = inside ? costs[static_cast<std::size_t>(i)] : -1;
				line += c < 0 ? ' ' : c >= (1 << 20) ? '.' : static_cast<char>('0' + std::min(c, 9));
			}
			std::printf("%s\n", line.c_str());
		}
		return 0;
	}

	// The volcano of a world (a land whose PEAK is "volcano" : Places::volcanoes, SCRIPTING.md "The volcano") : its region built as the game
	// builds it, its ring of lava and its stream (their ground flat in the game : walked on, but the lava) ; closed (no way from the edge of the
	// window to its inside but across the lava : walking, surfing, the climbs over 1 to 3 blocks), its stream on the land, and its inside
	// reached across the arc its stream floods in spring. "half" > 0 : its map drawn (L the lava, C the arc flooded, S the stream). A line
	// with what is wrong in capitals
	std::string VolcanoOf(const std::int64_t seed, const worldgen::Shapes& shapes, const std::vector<worldgen::RoomTemplate>& templates, const int half) {
		auto plain = worldgen::Infinite{ seed };
		const auto plan = borders::Fit(plain);
		if (!plan) {
			return "refused";
		}
		plain.setStart(plan->village);
		auto b = borders::Borders{ *plan, seed };
		b.addIslands(plain);
		const auto places = dungeon::Places{ plain, &b };
		const auto& volcanoes = places.volcanoes(plain);
		if (volcanoes.empty()) {
			return "no volcano";
		}
		auto infinite = worldgen::Infinite{ seed };
		infinite.setStart(plan->village);
		infinite.setMoats([&plain, &places](int rx, int ry) { return dungeon::MoatOf(plain, places, rx, ry); });
		infinite.setPeaks([&plain, &places](int rx, int ry) { return places.peakOf(plain, rx, ry); });
		auto out = std::string{};
		for (const auto& v : volcanoes) {
			const auto name = LandName(v.land);
			if (v.radius <= 0) {
				out += name + " : no room for its ring (open : " + v.limit + ") ; ";
				continue;
			}
			const auto region = worldgen::RegionOf(v.summit.first, v.summit.second);
			auto builder = worldgen::RegionBuilder{ infinite, region.first, region.second };
			const auto world = builder.build(shapes, templates);
			const auto& t = world->terrain();
			const auto reach = static_cast<int>(dungeon::Places::RingRoom(v.radius)) + dungeon::Places::StreamReach + 6;
			const auto x0 = v.summit.first - reach, y0 = v.summit.second - reach, side = 2 * reach + 1;
			if (!t.inside(x0, y0) || !t.inside(x0 + side - 1, y0 + side - 1)) {
				out += name + " : its ring out of the window of its region ; ";
				continue;
			}
			const auto lava = [&](int x, int y) { return dungeon::Places::LavaAt(v, x, y, seed); };
			const auto flood = [&](int x, int y) { return dungeon::Places::FloodAt(v, x, y, seed); };
			const auto stream = [&](int x, int y) { return dungeon::Places::StreamAt(v, x, y, seed); };
			const auto crater = [&](int x, int y) { return dungeon::Places::CraterAt(v, x, y, seed); };
			const auto water = [&](int x, int y) { return t.ground(x, y) == worldgen::Ground::Water; };
			const auto inBox = [&](int x, int y) { return x >= x0 && y >= y0 && x < x0 + side && y < y0 + side; };
			// The blocks reached from the edge of the box (the lava a wall, or its arc flooded crossed ; the ground of the ring and the stream flat)
			const auto reached = [&](const bool crossed) {
				const auto free = [&](int x, int y) {
					if (!inBox(x, y) || crater(x, y) == 1) {
						return false;
					}
					if (crater(x, y) == 2) {
						return true;
					}
					if (lava(x, y)) {
						return crossed && flood(x, y);
					}
					return stream(x, y) || world->walk(x, y) || water(x, y);
				};
				auto seen = std::vector<char>(static_cast<std::size_t>(side * side), 0);
				auto queue = std::deque<worldgen::Block>{};
				const auto push = [&](int x, int y) {
					auto& s = seen[static_cast<std::size_t>((y - y0) * side + x - x0)];
					if (s == 0) {
						s = 1;
						queue.emplace_back(x, y);
					}
				};
				for (auto k = 0; k < side; k++) {
					for (const auto& [x, y] : { worldgen::Block{ x0 + k, y0 }, worldgen::Block{ x0 + k, y0 + side - 1 }, worldgen::Block{ x0, y0 + k }, worldgen::Block{ x0 + side - 1, y0 + k } }) {
						if (free(x, y)) {
							push(x, y);
						}
					}
				}
				while (!queue.empty()) {
					const auto [x, y] = queue.front();
					queue.pop_front();
					for (auto dy = -1; dy <= 1; dy++) {
						for (auto dx = -1; dx <= 1; dx++) {
							// (A diagonal step : both sides free, the body is wide)
							if ((dx != 0 || dy != 0) && free(x + dx, y + dy) && (dx == 0 || dy == 0 || (free(x + dx, y) && free(x, y + dy)))) {
								push(x + dx, y + dy);
							}
						}
					}
					// (A climb or a drop : 1 to 3 blocks not walked on, then one walked on ; never out of the water)
					if (!water(x, y)) {
						for (const auto& [dx, dy] : { worldgen::Block{ 1, 0 }, worldgen::Block{ -1, 0 }, worldgen::Block{ 0, 1 }, worldgen::Block{ 0, -1 } }) {
							for (auto k = 1; k <= 3 && !free(x + k * dx, y + k * dy) && inBox(x + k * dx, y + k * dy); k++) {
								const auto nx = x + (k + 1) * dx, ny = y + (k + 1) * dy;
								if (free(nx, ny) && !water(nx, ny)) {
									push(nx, ny);
									break;
								}
							}
						}
					}
				}
				return seen;
			};
			const auto closed = reached(false);
			const auto open = reached(true);
			// (Inside : well within the inner edge of its ring)
			auto leak = std::optional<worldgen::Block>{};
			auto inside = 0;
			for (auto y = y0; y < y0 + side; y++) {
				for (auto x = x0; x < x0 + side; x++) {
					if (std::hypot(x - v.summit.first, y - v.summit.second) < v.radius * 0.9 - 1.) {
						inside += open[static_cast<std::size_t>((y - y0) * side + x - x0)] != 0 ? 1 : 0;
						if (!leak && closed[static_cast<std::size_t>((y - y0) * side + x - x0)] != 0) {
							leak = worldgen::Block{ x, y };
						}
					}
				}
			}
			auto band = 0, flooded = 0, bed = 0, wet = 0;
			for (auto y = y0; y < y0 + side; y++) {
				for (auto x = x0; x < x0 + side; x++) {
					band += lava(x, y) ? 1 : 0;
					flooded += flood(x, y) ? 1 : 0;
					bed += stream(x, y) ? 1 : 0;
					wet += stream(x, y) && water(x, y) ? 1 : 0;
				}
			}
			out += name + " : summit " + std::to_string(v.summit.first) + " " + std::to_string(v.summit.second) + ", ring " + std::to_string(v.radius) + (v.limit.empty() ? std::string{} : " (short of " + v.limit + ")") + " (" + std::to_string(band) + " blocks) ; ";
			out += leak ? "LEAK at " + std::to_string(leak->first) + " " + std::to_string(leak->second) + " ; " : "closed ; ";
			out += "spring " + std::to_string(v.source.first) + " " + std::to_string(v.source.second)
				+ (stream(v.source.first, v.source.second) ? std::string{} : std::string{ " NOT ON ITS STREAM" }) + ", its stream " + std::to_string(bed) + " blocks"
				+ (wet > 0 ? ", " + std::to_string(wet) + " in the water (not drawn there)" : std::string{}) + ", " + std::to_string(flooded) + " flooded ; ";
			out += inside > 0 ? std::to_string(inside) + " blocks inside reached across the flood" : "INSIDE NOT REACHED across the flood";
			// (Its crater : its summit reached past it ; on how many levels of the ground it lies, flattened by the game)
			auto levels = std::set<int>{};
			for (auto y = y0; y < y0 + side; y++) {
				for (auto x = x0; x < x0 + side; x++) {
					if (crater(x, y) != 0) {
						levels.insert(t.level(x, y));
					}
				}
			}
			// (Its summit or a block beside it : the lab does not cut the trees of the way up, the generator does)
			auto top = false;
			for (auto dy = -1; dy <= 1; dy++) {
				for (auto dx = -1; dx <= 1; dx++) {
					top = top || open[static_cast<std::size_t>((v.summit.second + dy - y0) * side + v.summit.first + dx - x0)] != 0;
				}
			}
			out += top ? " ; its crater" : " ; its crater, SUMMIT NOT REACHED";
			out += levels.size() > 1 ? " over " + std::to_string(levels.size()) + " levels" : std::string{};
			if (half > 0) {
				out += "\n";
				for (auto y = v.summit.second - half; y <= v.summit.second + half; y++) {
					for (auto x = v.summit.first - half; x <= v.summit.first + half; x++) {
						auto c = static_cast<char>('0' + std::min(t.level(x, y), 9));
						const auto low = t.lowMask(x, y);
						if (crater(x, y) != 0) {
							c = crater(x, y) == 1 ? 'O' : 'o';
						} else if (flood(x, y)) {
							c = 'C';
						} else if (lava(x, y)) {
							c = 'L';
						} else if (stream(x, y)) {
							c = 'S';
						} else if (water(x, y)) {
							c = '~';
						} else if (low[0] || low[1] || low[2] || low[3]) {
							c = '#';
						} else if (!world->walk(x, y)) {
							c = 'T';
						}
						if (worldgen::Block{ x, y } == v.summit) {
							c = '+';
						}
						if (leak && worldgen::Block{ x, y } == *leak) {
							c = '!';
						}
						out += c;
					}
					out += "\n";
				}
				// (A block before the arc flooded, outside, the nearest to its stream ; then one inside the ring (well within its inner edge),
				// reached across it only, the nearest to that one : the case of the game walks from one to the other)
				auto before = std::optional<worldgen::Block>{};
				auto within = std::optional<worldgen::Block>{};
				const auto at = [&](const std::vector<char>& seen, int x, int y) { return inBox(x, y) && seen[static_cast<std::size_t>((y - y0) * side + x - x0)] != 0; };
				const auto ground = [&](int x, int y) { return !lava(x, y) && !stream(x, y) && !water(x, y) && world->walk(x, y); };
				auto best = 1e9;
				for (auto y = y0; y < y0 + side; y++) {
					for (auto x = x0; x < x0 + side; x++) {
						if (ground(x, y) && at(closed, x, y) && (flood(x + 1, y) || flood(x - 1, y) || flood(x, y + 1) || flood(x, y - 1))) {
							const auto d = std::hypot(x - v.source.first, y - v.source.second);
							if (d < best) {
								best = d;
								before = worldgen::Block{ x, y };
							}
						}
					}
				}
				best = 1e9;
				for (auto y = y0; before && y < y0 + side; y++) {
					for (auto x = x0; x < x0 + side; x++) {
						if (ground(x, y) && at(open, x, y) && !at(closed, x, y) && std::hypot(x - v.summit.first, y - v.summit.second) < v.radius * 0.9 - 2.) {
							const auto d = std::hypot(x - before->first, y - before->second);
							if (d < best) {
								best = d;
								within = worldgen::Block{ x, y };
							}
						}
					}
				}
				out += before ? "by the flood : " + std::to_string(before->first) + " " + std::to_string(before->second) + "\n" : std::string{ "NO BLOCK BY THE FLOOD\n" };
				out += within ? "inside : " + std::to_string(within->first) + " " + std::to_string(within->second) + "\n" : std::string{ "NO BLOCK INSIDE\n" };
			}
		}
		return out;
	}

	int Volcanoes(const std::int64_t first, const std::int64_t last, const int jobs, const int half) {
		const auto root = std::string{ SAD_RESOURCES } + "/Worldgen";
		auto shapesFile = std::ifstream{ root + "/shapes.txt" };
		const auto shapes = worldgen::Shapes::Parse(shapesFile);
		const auto templates = worldgen::LoadRoomTemplates(root + "/rooms");
		auto lines = std::vector<std::string>(static_cast<std::size_t>(last - first + 1));
		auto next = std::atomic<std::int64_t>{ first };
		auto threads = std::vector<std::thread>{};
		for (auto j = 0; j < std::max(1, jobs); j++) {
			threads.emplace_back([&] {
				for (auto seed = next++; seed <= last; seed = next++) {
					lines[static_cast<std::size_t>(seed - first)] = "world " + std::to_string(seed) + " : " + VolcanoOf(seed, shapes, templates, half);
				}
			});
		}
		for (auto& t : threads) {
			t.join();
		}
		auto bad = 0;
		for (const auto& line : lines) {
			std::printf("%s\n", line.c_str());
			bad += line.find("LEAK") != std::string::npos || line.find("NOT REACHED") != std::string::npos || line.find("NOT ON ITS STREAM") != std::string::npos || line.find("SUMMIT NOT REACHED") != std::string::npos ? 1 : 0;
		}
		std::printf("%d worlds, %d wrong\n", static_cast<int>(lines.size()), bad);
		return bad > 0 ? 1 : 0;
	}

	int ClimbsOf(const std::int64_t first, const std::int64_t last, const int jobs) {
		const auto root = std::string{ SAD_RESOURCES } + "/Worldgen";
		auto shapesFile = std::ifstream{ root + "/shapes.txt" };
		const auto shapes = worldgen::Shapes::Parse(shapesFile);
		const auto templates = worldgen::LoadRoomTemplates(root + "/rooms");
		auto lines = std::vector<std::string>(static_cast<std::size_t>(last - first + 1));
		auto next = std::atomic<std::int64_t>{ first };
		auto threads = std::vector<std::thread>{};
		for (auto j = 0; j < jobs; j++) {
			threads.emplace_back([&] {
				for (auto seed = next++; seed <= last; seed = next++) {
					auto plain = worldgen::Infinite{ seed };
					const auto plan = borders::Fit(plain);
					auto& line = lines[static_cast<std::size_t>(seed - first)];
					line = "world " + std::to_string(seed) + " :";
					if (!plan) {
						line += " refused";
						continue;
					}
					plain.setStart(plan->village);
					auto b = borders::Borders{ *plan, seed };
					b.addIslands(plain);
					const auto places = dungeon::Places{ plain, &b };
					auto infinite = worldgen::Infinite{ seed };
					infinite.setStart(plan->village);
					infinite.setMoats([&plain, &places](int rx, int ry) { return dungeon::MoatOf(plain, places, rx, ry); });
					infinite.setPeaks([&plain, &places](int rx, int ry) { return places.peakOf(plain, rx, ry); });
					auto tops = std::vector<std::pair<std::string, worldgen::Block>>{};
					for (auto l = 0; l < borders::LandCount(); l++) {
						if (const auto& p = places.peaks(plain)[static_cast<std::size_t>(l)]) {
							tops.emplace_back(LandName(l), *p);
						}
					}
					const auto home = worldgen::RegionOf(plan->start.first, plan->start.second);
					if (const auto p = places.beyondPeak(plain, worldgen::FloorDiv(home.first, 6), worldgen::FloorDiv(home.second, 6))) {
						tops.emplace_back("Beyond", *p);
					}
					for (const auto& [name, top] : tops) {
						const auto region = worldgen::RegionOf(top.first, top.second);
						// (The builder kept : its terrain is the world's ; the way up cleared, as InfiniteFiles)
						auto builder = worldgen::RegionBuilder{ infinite, region.first, region.second };
						auto world = builder.build(shapes, templates);
						{
							const auto& iced = world->terrain().stairs();
							auto clear = std::vector<worldgen::Block>{};
							for (const auto& [x, y] : worldgen::WayUp(world->terrain(), region.first, region.second, top, [&iced](int x, int y) { return iced.count({ x, y }) > 0; }, name == "Beyond" ? worldgen::BigClimbMargin : worldgen::ClimbMargin)) {
								for (const auto& [dx, dy] : { worldgen::Block{ 0, 0 }, worldgen::Block{ 1, 0 }, worldgen::Block{ -1, 0 }, worldgen::Block{ 0, 1 }, worldgen::Block{ 0, -1 } }) {
									clear.emplace_back(x + dx, y + dy);
								}
							}
							builder.setClear(clear);
							world = builder.build(shapes, templates);
						}
						// (As the game : its stairs iced, Generation/Climb, WorldStreamer::icedStair)
						const auto& stairs = world->terrain().stairs();
						const auto summit = worldgen::SummitOf(*world, region.first, region.second, top, [&stairs](int x, int y) { return stairs.count({ x, y }) > 0; }, name == "Beyond" ? worldgen::BigClimbMargin : worldgen::ClimbMargin);
						line += " " + name + " " + (summit ? std::to_string(summit->climbs) + "@" + std::to_string(world->terrain().level(summit->at.first, summit->at.second)) : std::string{ "none" });
					}
				}
			});
		}
		for (auto& t : threads) {
			t.join();
		}
		for (const auto& line : lines) {
			std::printf("%s\n", line.c_str());
		}
		return 0;
	}

	// The guardians of the small dungeons of a world : their species, their level as they are fought (DungeonFiles SmallSiteOf, Floors Build :
	// the level of their land, Places::smallLevel, its last part + 5, 6 below ; the grade of a champion adds 8 : Mobs/Grade.h)
	int Guardians(const std::int64_t seed) {
		auto plain = worldgen::Infinite{ seed };
		const auto plan = borders::Fit(plain);
		if (!plan) {
			std::printf("refused\n");
			return 1;
		}
		plain.setStart(plan->village);
		const auto b = borders::Borders{ *plan, seed };
		const auto places = dungeon::Places{ plain, &b };
		const auto catalog = dungeon::LoadCatalog(SAD_DUNGEONS);
		const auto start = plan->start;
		for (auto l = 0; l < borders::LandCount(); l++) {
			for (auto w = 0; w < 2; w++) {
				const auto& s = places.smalls(plain)[static_cast<std::size_t>(l)][static_cast<std::size_t>(w)];
				if (!s) {
					continue;
				}
				const auto& theme = catalog.of(s->theme);
				const auto cx = worldgen::FloorDiv(s->entrance.first, worldgen::Chunk), cy = worldgen::FloorDiv(s->entrance.second, worldgen::Chunk);
				const auto level = places.smallLevel(plain, l);
				(void)cx;
				(void)cy;
				const auto layout = dungeon::GenerateSmall(theme, static_cast<std::uint64_t>(seed) * 1000003ULL + static_cast<std::uint64_t>(l) * 7919ULL + static_cast<std::uint64_t>(w) * 104729ULL + 17ULL);
				const auto boss = dungeon::BossOf(theme, layout.seed);
				const auto fought = std::max(1, level + 5 - 6);
				std::printf("%s %d (%s) : %d blocks from the start, zone %d, its guardian %d level %d, fought at %d (a champion)\n", LandName(l).c_str(), w, theme.kind.c_str(),
					static_cast<int>(std::hypot(s->entrance.first - start.first, s->entrance.second - start.second)), level, boss.species, fought, fought + 8);
			}
		}
		return 0;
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

// The packs laid (SAD_PACKS) : in "test" only when it names some (the base's tests not played with the packs.txt of a copy of the game ; those of
// a pack name it : ctest sad_route_novalley...)
static bool Packed(const std::string& mode) {
	const auto* packs = std::getenv("SAD_PACKS");
	return packs != nullptr && (mode != "test" || *packs != '\0');
}

int main(int argc, char** argv) {
	const auto mode = std::string{ argc > 1 ? argv[1] : "" };
	// (SAD_PACKS : their world, laid over the data as the game lays them : their biomes move the lands, the places ; from the folder of the game)
	if ((Packed(mode)) || mode == "sites") {
		auto errors = std::vector<std::string>{};
		packs::Use(errors);
		for (const auto& error : errors) {
			std::fprintf(stderr, "%s\n", error.c_str());
		}
	}
	// (The rules of the Etudes, their pairs, the lands : their scripts, Data/World, from the folder of the game ; the packs laid first)
	worldgen::UseScriptHooks();
	if ((Packed(mode)) || mode == "sites") {
		worldgen::UseBiomes("./Data/World/biomes.ini");
	}
	if ((mode == "check" || mode == "test") && argc >= 4) {
		const auto jobs = argc > 4 ? std::atoi(argv[4]) : static_cast<int>(std::max(1U, std::thread::hardware_concurrency()));
		return Checks(std::atoll(argv[2]), std::atoll(argv[3]), jobs, mode == "test");
	}
	if (mode == "guardians" && argc >= 3) {
		return Guardians(std::atoll(argv[2]));
	}
	if (mode == "peakmap" && argc >= 4) {
		return PeakMap(std::atoll(argv[2]), argv[3], argc > 4 ? std::atoi(argv[4]) : 40);
	}
	if (mode == "volcano" && argc >= 3) {
		return Volcanoes(std::atoll(argv[2]), std::atoll(argv[2]), 1, argc > 3 ? std::atoi(argv[3]) : 50);
	}
	if (mode == "volcanoes" && argc >= 4) {
		const auto jobs = argc > 4 ? std::atoi(argv[4]) : static_cast<int>(std::max(1U, std::thread::hardware_concurrency()));
		return Volcanoes(std::atoll(argv[2]), std::atoll(argv[3]), jobs, 0);
	}
	if (mode == "climbs" && argc >= 4) {
		const auto jobs = argc > 4 ? std::atoi(argv[4]) : static_cast<int>(std::max(1U, std::thread::hardware_concurrency()));
		return ClimbsOf(std::atoll(argv[2]), std::atoll(argv[3]), jobs);
	}
	if (mode == "sites" && argc >= 4) {
		return Sites(std::atoll(argv[2]), std::atoll(argv[3]));
	}
	if (mode == "show" && argc >= 3) {
		return Show(std::atoll(argv[2]), argc > 3 && std::string{ argv[3] } == "today");
	}
	std::fprintf(stderr, "sad_route_lab show <seed> [today] | check <first> <last> [jobs] | test <first> <last>\n");
	return 2;
}
