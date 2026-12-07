#pragma once
#include <string>
#include "Core/ECS/Component.h"
#include "../Data/RawStatistics.h"

class BattleComponent : public RawStatistics<int> {
public:
	BattleComponent() {
		hp = 10;
	}

	RawStatistics<int> variations;
	int maxHp = 10;
	int level = 1;
	// Data/Monsters/<monster>.ini
	int monster = 0;
	// Its types ([Description] type1, type2 : "Aucun" when it has one type)
	std::string type1 = "Normal";
	std::string type2 = "Aucun";
	// The grade of a wild Pokemon (Mobs/Grade.h, as an int : 0 ordinary)
	int grade = 0;
	// Its weight, tenths of kilograms (the mean of [Random] weight_min, weight_max : Balayage)
	int weight = 0;
};

SKA_DECLARE_COMPONENT(BattleComponent);
