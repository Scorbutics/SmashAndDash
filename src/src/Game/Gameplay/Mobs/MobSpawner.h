#pragma once
#include <optional>
#include <vector>
#include "Core/Rectangle.h"

namespace ska {
	class IniReader;
}

class MobSpawner {
public:
	MobSpawner() = default;
	virtual ~MobSpawner() = default;

	virtual std::vector<ska::IniReader>& getMobSettings() = 0;
	// How often a species is met : it multiplies its chance in its place
	virtual int commonness(int monster) = 0;
	// "heading" : the way the player goes (radians) : the wild Pokemon come ahead of it, else anywhere around
	virtual int spawnMob(ska::Rectangle pos, unsigned int rmin, unsigned int rmax, unsigned int nbrSpawns, ska::IniReader* dataSpawn, std::optional<float> heading = std::nullopt) = 0;
	// None come (the tools : Map.quiet, a scene of a case : nothing wild around)
	virtual bool spawnsHeld() const { return false; }
};
