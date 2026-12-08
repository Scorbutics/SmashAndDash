#pragma once
#include <optional>
#include <string>
#include "Core/ECS/Component.h"
#include "../Control/GridMovementComponent.h"
#include "Grade.h"

// A wild chromis on the map (MobSpawner) : its attitude towards the player, decided when it appears
// (Data/Battle/encounters.miniska). The battle starts when the trainer and the wild chromis touch (FightStartSystem).
struct WildCreatureComponent {
	// Aggressive : it charges the player in sight. Fearful : it runs away from the player. Passive : it wanders.
	enum class Attitude { Passive, Aggressive, Fearful };
	Attitude attitude = Attitude::Passive;
	// Milliseconds left during which it ignores the player and no battle starts with it (ex : after the player fled)
	unsigned int calm = 0;
	// A bird (Data/Battle/encounters.miniska "arrival" : "fly") : milliseconds left before it flies away ; a fearful one
	// flies away as soon as it sees the player (FightStartSystem, WorldState::takeOff)
	std::optional<int> stay;
	// Its grade (Grade.h) : stronger, bigger, richer rewards
	Grade grade = Grade::Ordinary;
	// Its pack (a number, 0 : none ; its leader : Grade::Leader) : touched, it fights with others of its pack
	int pack = 0;
	// The lair it guards (Levels/lair.miniska ; Grade.h Bearing) : beaten, its game variable is set
	std::string lair;
	// How far it sees the player (blocks), an aggressive one : farther in the zones above the team (encounters.miniska sight)
	int sight = 5;

	static Attitude FromName(const std::string& name) {
		if (name == "aggressive") {
			return Attitude::Aggressive;
		}
		if (name == "fearful") {
			return Attitude::Fearful;
		}
		return Attitude::Passive;
	}
};

// Its walk towards the player (GridMovementComponent::reaction) for an attitude : it charges or runs away, a block in "step"
// milliseconds, when it sees the trainer within "sight" blocks (Data/Battle/encounters.miniska : WorldState::react)
inline void ReactToPlayer(GridMovementComponent& grid, WildCreatureComponent::Attitude attitude, ska::EntityId trainer, unsigned int step, int sight) {
	grid.reaction = GridMovementComponent::Reaction::None;
	grid.reactTo = trainer;
	if (attitude == WildCreatureComponent::Attitude::Passive) {
		return;
	}
	grid.reaction = attitude == WildCreatureComponent::Attitude::Aggressive ? GridMovementComponent::Reaction::Approach : GridMovementComponent::Reaction::Avoid;
	grid.sight = sight;
	grid.reactStep = step;
}

inline const char* AttitudeName(WildCreatureComponent::Attitude attitude) {
	switch (attitude) {
	case WildCreatureComponent::Attitude::Aggressive: return "aggressive";
	case WildCreatureComponent::Attitude::Fearful: return "fearful";
	default: return "passive";
	}
}

SKA_DECLARE_COMPONENT(WildCreatureComponent);
