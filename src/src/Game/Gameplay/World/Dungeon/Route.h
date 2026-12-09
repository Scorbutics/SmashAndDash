#pragma once
#include <array>
#include <string>
#include <vector>
#include "../Borders/Borders.h"

// The route of a world (plain C++, no engine : tools/route-lab, ctest -R sad_route) : what the trainer must do, in which order, from the start of
// a new game to the masterpieces. Each goal is reached from a place (the valley, a land, the Beyond), needs keys (the tints of the seasons, the
// abilities, other goals done before) and gives some (a tint, an ability, the way into a land). Solved for each faction of the start (its canvas
// gives its tint) : a goal never reached is a world that cannot be finished. The keys are never used up : what is reached in one order is
// reached in any (the design : docs, "Exploration and rewards").
namespace route {
	// The abilities (an exploration tool and a type of the team : the design, "Exploration abilities") : a bit each
	enum class Ability { Cut, Break, Dig, Deep, Light, Glide, Spirits, Climb, Rod };
	constexpr int Abilities = 9;
	const char* Name(Ability ability);
	// The ability given by each small dungeon of a base faction (0 .. 3), the first one the one with the Croquis of the land. The Marees'
	// second is a proposal (the rod) : their harness (Deep) is the guardian of their masterpiece, as today
	constexpr std::array<std::array<Ability, 2>, borders::BaseLands> SmallAbility = { {
		{ Ability::Glide, Ability::Spirits },
		{ Ability::Cut, Ability::Climb },
		{ Ability::Break, Ability::Dig },
		{ Ability::Light, Ability::Rod } } };
	// ... of a land (those of the base faction it is like)
	inline Ability SmallAbilityOf(const int land, const int which) {
		return SmallAbility[static_cast<std::size_t>(borders::Like(land))][static_cast<std::size_t>(which)];
	}

	struct Goal {
		// "croquis_<id>", "crossing_<k>", "small_<land>_<i>", "masterpiece_<land>"
		std::string id;
		std::string words;
		// Reached from any of these places
		std::vector<borders::Land> from;
		// The keys it needs : all these tints, all these abilities (bits), "atLeast" of the goals "after" (0 : all of them)
		int tints = 0;
		int abilities = 0;
		std::vector<std::string> after;
		int atLeast = 0;
		// What it gives
		int giveTints = 0;
		int giveAbilities = 0;
		std::vector<borders::Land> opens;
	};

	struct Rules {
		// The masterpieces opened by the two small dungeons of their land (the design), else by 2 strokes of their faction (the Etudes : today)
		bool smallDungeons = true;
		// The Croquis of a land in its first small dungeon (the design), else outdoors (today)
		bool croquisInside = true;
	};

	struct Route {
		std::vector<Goal> goals;
	};
	// The route of the borders of a world
	Route Of(const borders::Plan& plan, const Rules& rules);

	struct Walk {
		// The goals in the order they are reached, a round each (all those a round opens at once)
		std::vector<std::vector<std::string>> rounds;
		// Never reached : the goal, what it lacked
		std::vector<std::pair<std::string, std::string>> unreached;
		int tints = 0;
		int abilities = 0;
	};
	// From the start of a faction (a land : its canvas gives its tint)
	Walk Solve(const Route& route, int faction);
}
