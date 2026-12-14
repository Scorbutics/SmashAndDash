#pragma once
#include <string>
#include <optional>
#include <vector>
#include "../Generation/Hooks.h"

namespace worldgen {
	// The hooks of the regions and the rules of the Etudes run by skalang from now on (World/Hooks/ScriptHooks.cpp) : called once by who
	// generates the world with them, who draws the Etudes
	void UseScriptHooks();
	// Only the plans of the villages and the cities by their scripts (Data/World/villages, Data/World/cities : the verbs of world.village and
	// world.city ; UseScriptHooks does it too) : the golden tests of the generator
	void UseScriptPlans();
	// The lands of the world as data (Data/World/lands.miniska : KEYS, SEASONS, AROUND, LIKE, SEA, HOME ; World/Borders/Lands.h), set : read by
	// UseScriptHooks, before anything is generated ; its errors (the base's four kept)
	std::vector<std::string> ReadLandSetup();
	// The module Data/World/lands.miniska gathered from the files of the lands (Data/World/lands/<key>.miniska, their place
	// Data/World/layout.miniska, the Beyond Data/World/beyond.miniska) ; nothing : read as it is (a pack that has its own whole, a world
	// whose lands have no files, a mistake : said in errors). UseScriptHooks serves it (Game/Packs/Served.h)
	std::string GatheredLands(std::vector<std::string>& errors);
	// The order of the lands of a save (trainer.ini [World] lands : the keys of its lands of a faction, as they were numbered when it was
	// played last) : gathered first in that order, the others after them, so a land a pack adds never moves the numbers of a save. Gathered
	// again and read when it changes (before the world of that save is generated or played : SaveSlots::UseLands) ; empty : the layout's
	// What a save placed (its plan, borders.txt : the lands of its ring, turning, its islands as "<land> <coast>") : the others are the lands of its outer rings, or
	// to place there (borders::LandSetup::outer) ; none : a world fitted now, the layout's
	// ; the lands of its ring it gave a moat (its fords) : the others' edge the paper, whatever their files say now
	struct Placed {
		std::vector<std::string> around, isles, moats;
		bool operator==(const Placed& o) const { return around == o.around && isles == o.isles && moats == o.moats; }
	};
	void UseLandOrder(const std::vector<std::string>& keys, const std::optional<Placed>& placed = std::nullopt);
	// The lands of a save : its order, what its world placed (<world folder>/borders.txt : its ring, its islands ; none yet : the layout's)
	void UseWorldLands(const std::vector<std::string>& keys, const std::string& worldFolder);
	// How many land packs a new world picks (Data/World/layout.miniska PER_WORLD, the Tomes ; left out, or a mistake : 0, all of them)
	int LandsPerWorld();
	// The keys of the lands of a faction in play, by their numbers
	std::vector<std::string> LandOrder();
}
