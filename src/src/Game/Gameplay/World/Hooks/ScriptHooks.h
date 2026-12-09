#pragma once
#include <string>
#include <vector>
#include "../Generation/Hooks.h"

namespace worldgen {
	// The hooks of the regions and the rules of the Etudes run by skalang from now on (World/Hooks/ScriptHooks.cpp) : called once by who
	// generates the world with them, who draws the Etudes
	void UseScriptHooks();
	// The lands of the world as data (Data/World/lands.miniska : KEYS, SEASONS, AROUND, LIKE, SEA, HOME ; World/Borders/Lands.h), set : read by
	// UseScriptHooks, before anything is generated ; its errors (the base's four kept)
	std::vector<std::string> ReadLandSetup();
}
