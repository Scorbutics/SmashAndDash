#pragma once
#include "Core/ECS/Component.h"
#include "Core/ECS/ECSDefines.h"
#include "Core/Point.h"
#include "../Mobs/Grade.h"
#include <utility>
#include <vector>

class FightComponent {
public:
	FightComponent() {
		level = 0;
		creatureScriptId = 0;
		opponentScriptId = 0;
		fighterOpponent = 0;
		trainer = 0;
		fighterCreature = 0;
		creatureExperience = 0;
	}

	// Chromis of the player (creatureScriptId) : its experience gives its level

	unsigned int level;
	int opponentScriptId;
	int creatureScriptId;
	int creatureExperience;
	// Its index in the team, its hit points
	int creatureTeamIndex = -1;
	int creatureHp = 0;
	// Where the chromis of the player appears (pixels) : the capture item is thrown there
	ska::Point<int> creaturePosition;
	ska::EntityId trainer;
	ska::EntityId fighterOpponent;
	ska::EntityId fighterCreature;
	// Other wild chromis fighting with this one (monster, level) : they appear next to it for the battle only
	std::vector<std::pair<int, unsigned int>> companions;
	// Their grades (the leader of a pack ; missing : ordinary)
	std::vector<Grade> companionGrades;
	// The members of its pack on the map that joined it (the companions, in their order), set aside during the battle, and where they stood :
	// back there when it is not won (StateFight)
	std::vector<std::pair<ska::EntityId, ska::Point<float>>> joined;
	// The player can flee (leave the arena) : not in a story battle. Asked of the rules too (BattleRules::canFlee : not in a dungeon, not
	// against a trainer)
	bool canFlee = true;
	// A battle against a trainer (not a wild chromis)
	bool trainerBattle = false;
	// The grade of the wild chromis (its stats, its rewards)
	Grade grade = Grade::Ordinary;
};

SKA_DECLARE_COMPONENT(FightComponent);
