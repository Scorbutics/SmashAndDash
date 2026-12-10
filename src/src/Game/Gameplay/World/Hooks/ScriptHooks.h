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
	// The module Data/World/lands.miniska gathered from the files of the lands (Data/World/lands/<key>.miniska, their place
	// Data/World/layout.miniska, the Beyond Data/World/beyond.miniska) ; nothing : read as it is (a pack that has its own whole, a world
	// whose lands have no files, a mistake : said in errors). UseScriptHooks serves it (Game/Packs/Served.h)
	std::string GatheredLands(std::vector<std::string>& errors);
}
