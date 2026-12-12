#include "Route.h"
#include <algorithm>
#include <cctype>
#include <map>
#include <set>
#include "Croquis.h"
#include "Places.h"

namespace {
	using borders::Land;
	// (Its key capitalised)
	std::string LandName(const Land land) {
		const auto l = static_cast<int>(land);
		if (l >= borders::ValleyNumber) {
			static const std::array<const char*, 3> others = { "Valley", "Beyond", "Paper" };
			return others[static_cast<std::size_t>(l - borders::ValleyNumber)];
		}
		auto name = borders::Lands().keys[static_cast<std::size_t>(l)];
		name[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(name[0])));
		return name;
	}
	std::string Bits(const int bits, const int count, const char* (*name)(int)) {
		auto out = std::string{};
		for (auto i = 0; i < count; i++) {
			if ((bits & (1 << i)) != 0) {
				out += (out.empty() ? "" : "+") + std::string{ name(i) };
			}
		}
		return out;
	}
	const char* SeasonName(const int season) {
		static const std::array<const char*, 4> names = { "spring", "summer", "autumn", "winter" };
		return names[static_cast<std::size_t>(season)];
	}
	const char* AbilityName(const int ability) { return route::Name(static_cast<route::Ability>(ability)); }
}

const char* route::Name(const Ability ability) {
	static const std::array<const char*, Abilities> names = { "cut", "break", "dig", "deep", "light", "glide", "spirits", "climb", "rod" };
	return names[static_cast<std::size_t>(ability)];
}

route::Ability route::AbilityNamed(const std::string& name) {
	for (auto k = 0; k < Abilities; k++) {
		if (name == Name(static_cast<Ability>(k))) {
			return static_cast<Ability>(k);
		}
	}
	return Ability::Cut;
}

route::Route route::Of(const borders::Plan& plan, const Rules& rules) {
	auto route = Route{};
	// The crossings : the valley into a land, out of a land into the Beyond, the Etudes (between two lands : their stroke)
	auto strokes = std::array<std::vector<std::string>, borders::MaxLands>{};
	for (std::size_t k = 0; k < plan.crossings.size(); k++) {
		const auto& c = plan.crossings[k];
		auto goal = Goal{};
		goal.id = "crossing_" + std::to_string(k);
		goal.tints = c.tints;
		const auto& etude = borders::EtudeOf(c);
		if (c.line == borders::IslandLine()) {
			// (In the Beyond : walked around, its stroke only)
			goal.from = { borders::Beyond() };
		} else {
			goal.from = { c.a, c.b };
			goal.opens = { c.a, c.b };
		}
		goal.words = std::string{ !etude.empty() ? "the Etude between " : "the crossing between " } + LandName(c.a) + " and " + LandName(c.b);
		if (!etude.empty()) {
			for (const auto land : { c.a, c.b }) {
				if (borders::IsLand(land)) {
					strokes[static_cast<std::size_t>(land)].push_back(goal.id);
				}
			}
		}
		route.goals.push_back(goal);
	}
	// The islands : across their moat from their coast, its water frozen or its ford dried by a seed of season (the heart of a dungeon in
	// peace gives one : any masterpiece done before)
	for (std::size_t i = 0; i < plan.isles.size() && i < borders::Layout().isles.size(); i++) {
		const auto land = plan.isles[i].land;
		auto goal = Goal{};
		goal.id = "moat_" + std::to_string(static_cast<int>(land));
		goal.words = std::string{ "the moat of the " } + LandName(land);
		goal.from = { borders::LandOf(borders::Layout().isles[i].coast) };
		for (auto l = 0; l < borders::LandCount(); l++) {
			if (borders::LandOf(l) != land && !borders::IsBlank(borders::LandOf(l))) {
				goal.after.push_back("masterpiece_" + std::to_string(l));
			}
		}
		goal.atLeast = 1;
		goal.opens = { land };
		route.goals.push_back(goal);
	}
	// The lands of the ring with a moat (its water in place of the paper of their lines : the valley's edge, their rays) : across it from any land
	// on its banks, frozen or at a ford dried, as an island's ; its water a way between all of them (the valley, the land, its two neighbours)
	for (auto k = 0; k < borders::RingCount() && borders::CenterLand() >= 0; k++) {
		const auto land = borders::Around(k);
		if (!borders::IsMoatLand(land) || borders::IsIsle(land)) {
			continue;
		}
		auto goal = Goal{};
		goal.id = "moat_" + std::to_string(static_cast<int>(land));
		goal.words = std::string{ "the moat of the " } + LandName(land);
		for (const auto l : { borders::Valley(), land, borders::Around((k + borders::RingCount() - 1) % borders::RingCount()), borders::Around((k + 1) % borders::RingCount()) }) {
			if (std::find(goal.from.begin(), goal.from.end(), l) == goal.from.end()) {
				goal.from.push_back(l);
			}
		}
		for (auto l = 0; l < borders::LandCount(); l++) {
			if (borders::LandOf(l) != land && !borders::IsBlank(borders::LandOf(l))) {
				goal.after.push_back("masterpiece_" + std::to_string(l));
			}
		}
		goal.atLeast = 1;
		goal.opens = goal.from;
		route.goals.push_back(goal);
	}
	// The first Croquis, in the valley (it teaches the run ; no valley : the start land)
	route.goals.push_back(Goal{ "croquis_0", "the first Croquis", { borders::LandOf(borders::StartLand()) } });
	for (auto l = 0; l < borders::LandCount(); l++) {
		const auto land = borders::LandOf(l);
		const auto lands = std::to_string(l);
		// (A land whose pack is gone : nothing of it to reach)
		if (borders::IsBlank(land)) {
			continue;
		}
		// Its two small dungeons, an ability each
		for (auto i = 0; i < 2; i++) {
			auto small = Goal{ "small_" + lands + "_" + std::to_string(i), std::string{ "a small dungeon of the " } + LandName(land), { land } };
			small.giveAbilities = 1 << static_cast<int>(SmallAbilityOf(l, i));
			route.goals.push_back(small);
		}
		// Its Croquis : the tint of the next land around the valley
		auto croquis = Goal{ "croquis_" + std::to_string(1 + l), std::string{ "the Croquis of the " } + LandName(land), { land } };
		croquis.giveTints = 1 << dungeon::CroquisTeaches(l);
		if (rules.croquisInside) {
			croquis.after = { "small_" + lands + "_0" };
		}
		route.goals.push_back(croquis);
		// Its masterpiece (that of the home land stands in the valley, a faction's deep= gives the harness :
		// Data/World/factions)
		auto masterpiece = Goal{ "masterpiece_" + lands, std::string{ "the masterpiece of the " } + LandName(land), { l == borders::HomeLand() && dungeon::HomeInValley() ? borders::Valley() : land } };
		if (rules.smallDungeons) {
			masterpiece.after = { "small_" + lands + "_0", "small_" + lands + "_1" };
		} else {
			masterpiece.after = strokes[static_cast<std::size_t>(l)];
			masterpiece.atLeast = 2;
		}
		// (Its base faction's masterpiece gives the harness of the deep water : Data/World/factions deep)
		if (const auto* kind = borders::FactionKindOf(borders::Like(l)); kind != nullptr && kind->deep) {
			masterpiece.giveAbilities = 1 << static_cast<int>(Ability::Deep);
		}
		route.goals.push_back(masterpiece);
	}
	// The rings of the peaks (a land whose kind of peak has a ring and its stream : SCRIPTING.md "The peaks") : across their band from their
	// land, where the stream of their spring opens it in its season (never that season of its region of itself : the Pinceau des saisons, a
	// seed of season, any masterpiece done)
	for (auto l = 0; l < borders::LandCount(); l++) {
		const auto land = borders::LandOf(l);
		const auto& kind = borders::PeakKindOf(land);
		if (borders::IsBlank(land) || !kind.ring() || kind.stream <= 0) {
			continue;
		}
		auto ring = Goal{ "ring_" + std::to_string(l), std::string{ "the ring of the peak of the " } + LandName(land), { land } };
		for (auto m = 0; m < borders::LandCount(); m++) {
			if (!borders::IsBlank(borders::LandOf(m))) {
				ring.after.push_back("masterpiece_" + std::to_string(m));
			}
		}
		ring.atLeast = 1;
		route.goals.push_back(ring);
	}
	return route;
}

route::Walk route::Solve(const Route& route, const int faction) {
	auto walk = Walk{};
	walk.tints = borders::StartTint(faction);
	// (Woken in the valley ; without one, in the start land, its tint held : Levels/start.miniska)
	auto places = std::set<Land>{ borders::LandOf(borders::StartLand()) };
	if (!borders::HasValley()) {
		walk.tints |= borders::TintOf(borders::LandOf(borders::StartLand()));
	}
	auto done = std::set<std::string>{};
	const auto ready = [&](const Goal& goal) {
		const auto here = std::any_of(goal.from.begin(), goal.from.end(), [&](Land l) { return places.count(l) > 0; });
		const auto count = static_cast<int>(std::count_if(goal.after.begin(), goal.after.end(), [&](const std::string& id) { return done.count(id) > 0; }));
		const auto needed = goal.atLeast > 0 ? goal.atLeast : static_cast<int>(goal.after.size());
		return here && (walk.tints & goal.tints) == goal.tints && (walk.abilities & goal.abilities) == goal.abilities && count >= needed;
	};
	for (;;) {
		auto round = std::vector<const Goal*>{};
		for (const auto& goal : route.goals) {
			if (done.count(goal.id) == 0 && ready(goal)) {
				round.push_back(&goal);
			}
		}
		if (round.empty()) {
			break;
		}
		walk.rounds.emplace_back();
		for (const auto* goal : round) {
			done.insert(goal->id);
			walk.rounds.back().push_back(goal->id);
			walk.tints |= goal->giveTints;
			walk.abilities |= goal->giveAbilities;
			places.insert(goal->opens.begin(), goal->opens.end());
		}
	}
	for (const auto& goal : route.goals) {
		if (done.count(goal.id) > 0) {
			continue;
		}
		auto lacks = std::string{};
		const auto add = [&](const std::string& what) { lacks += (lacks.empty() ? "" : ", ") + what; };
		if (!std::any_of(goal.from.begin(), goal.from.end(), [&](Land l) { return places.count(l) > 0; })) {
			auto where = std::string{};
			for (const auto l : goal.from) {
				where += (where.empty() ? "" : " or ") + std::string{ LandName(l) };
			}
			add("not in " + where);
		}
		if ((walk.tints & goal.tints) != goal.tints) {
			add("tints " + Bits(goal.tints & ~walk.tints, 4, SeasonName));
		}
		if ((walk.abilities & goal.abilities) != goal.abilities) {
			add("abilities " + Bits(goal.abilities & ~walk.abilities, Abilities, AbilityName));
		}
		auto missing = std::string{};
		for (const auto& id : goal.after) {
			missing += done.count(id) > 0 ? "" : (missing.empty() ? "" : " ") + id;
		}
		if (!missing.empty()) {
			add("after " + missing);
		}
		walk.unreached.emplace_back(goal.id, lacks);
	}
	return walk;
}
