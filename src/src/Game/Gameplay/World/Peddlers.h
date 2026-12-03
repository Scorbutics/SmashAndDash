#pragma once
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "Core/ECS/ECSDefines.h"
#include "Core/Point.h"
#include "Generation/Infinite.h"

class CustomEntityManager;
class WorldState;

// The peddlers : one a village, it goes from the middle of its village along the road to the nearest one, and back. Where it is follows
// the time played (it travels while nobody looks), so it is not kept with its chunk : it comes back where it is by then. Who it is
// (kind), what it says and sells : Levels/peddler.miniska, Data/Market.
class Peddlers {
public:
	// The entities of the peddlers : colporteur_<i>_<j>, the cell of their village
	static constexpr auto Prefix = "colporteur_";
	// The travellers : one village in two, on the road of its peddler, half a day apart (voyageur_<i>_<j> ; who they are, what they say :
	// Levels/people.miniska)
	static constexpr auto TravellerPrefix = "voyageur_";
	static constexpr int Kinds = 4;
	// Sprites/Charsets/pnj1010 to 1013.png
	static constexpr int FirstSprite = 1010;

	Peddlers(CustomEntityManager& entityManager, WorldState& worldState);
	// "infinite" : the plan of the world, none indoors ; "time" : the time played (ms)
	void update(worldgen::Infinite* infinite, std::int64_t seed, long long time, unsigned int ellapsedTime);
	// Another map : who is near is there at once
	void entered() { m_settle = SettleTime; }

private:
	struct Route {
		// The village has one (some have no road) ; the blocks from its middle
		std::vector<worldgen::Block> blocks;
		int kind = 0;
		// The village its road goes to, the kind of its peddler
		std::pair<int, int> next;
		int nextKind = 0;
		bool first = false;
		// Where its entity is on the route, its last progress
		int at = 0;
		unsigned int late = 0;
	};
	static constexpr unsigned int SettleTime = 1500;

	// The route of a village ; false : not ready (a little more is computed at each call)
	bool prepare(worldgen::Infinite& infinite, std::int64_t seed, int i, int j);
	// The block of its route where it is at a time
	static int placeAt(const Route& route, long long time, int i, int j);
	std::optional<ska::EntityId> find(const std::string& name) const;
	// One walker of a road : where it is by now, there (walking) or put there out of sight ; "create" makes it on a block
	void keep(Route& route, const std::string& name, int wanted, int px, int py, unsigned int ellapsedTime, const std::function<ska::EntityId(worldgen::Block)>& create);
	void walk(ska::EntityId entity, Route& route, int wanted, unsigned int ellapsedTime);

	CustomEntityManager& m_entityManager;
	WorldState& m_worldState;
	std::map<std::pair<int, int>, Route> m_routes;
	std::map<std::pair<int, int>, Route> m_travellers;
	std::map<std::pair<int, int>, int> m_warming;
	std::int64_t m_seed = 0;
	unsigned int m_settle = SettleTime;
};
