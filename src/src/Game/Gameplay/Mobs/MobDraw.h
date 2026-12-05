#pragma once
#include <vector>

namespace ska {
	class IniReader;
}

class MobSpawner;

// The draws of the wild Pokemon : an index, as often as its weight (-1 : no weight) ; a species of a spawner, by how common
// it is in its place (null : none)
int GetRandom(std::vector<int>& weights);
ska::IniReader* GetRandomMobSettings(MobSpawner& w);
