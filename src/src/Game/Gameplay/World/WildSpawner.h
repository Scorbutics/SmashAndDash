#pragma once
#include <map>
#include <optional>
#include <string>
#include <tuple>
#include <utility>
#include <vector>
#include "Core/ECS/ECSDefines.h"
#include "Core/Point.h"
#include "Core/Rectangle.h"
#include "../Mobs/MobSpawner.h"
#include "Chunks/Season.h"

class WorldState;
struct ArrivalComponent;

// The wild chromis of the map (WorldState::wildlife) : who comes where (the species of a place and its season), how they
// arrive (walking in, flying in, out of a hideout, from the leaves), their packs and their grades, the guardians of the
// lairs. The rules are scripts (Data/Battle/encounters.miniska, arrivals.miniska) : none can be called while a script
// runs, what a script asks is done at the next step (update), what it creates was asked ahead
class WildSpawner : public MobSpawner {
public:
	explicit WildSpawner(WorldState& state);
	WildSpawner(const WildSpawner&) = delete;
	WildSpawner& operator=(const WildSpawner&) = delete;

	// A step of the game : what the scripts asked (spawnWild, guard, ambush)
	void update();

	std::vector<ska::IniReader>& getMobSettings() override;
	int commonness(int monster) override;
	int spawnMob(ska::Rectangle pos, unsigned int rmin, unsigned int rmax, unsigned int nbrSpawns, ska::IniReader* dataSpawn, std::optional<float> heading = std::nullopt) override;
	// The tools (Map.quiet) : no wild chromis come of themselves (a scene of a case)
	bool spawnsHeld() const override { return m_spawnsHeld; }
	void holdSpawns(bool held) { m_spawnsHeld = held; }

	// A wild chromis on a block of the map, with its attitude ("aggressive", "fearful", "passive"), its walk (pathType 1 :
	// it wanders), how long it stays before it flies away (a bird)
	ska::EntityId createWild(int monster, int level, int pathType, const std::string& attitude, ska::Point<int> block, std::optional<int> stay);
	// Has this species its data (Data/Monsters/<id>.ini, the packs played) ; none : said, and nothing comes (a world, a save, a script
	// of a pack no longer played : never the game stopped)
	static bool Known(int monster);
	// A wild chromis arrives near the player at the next step, as the rules want it (flying in, out of a hideout, walking
	// in : Battle.spawnWild). grade : its grade ("alpha"...), "" : rolled as for any wild chromis. False : no player
	bool spawnWild(int monster, int level, const std::string& grade = "");
	bool spawnWildNow(int monster, int level, const std::string& grade);
	// A guardian of a lair (Battle.guard : Levels/lair.miniska) : a wild chromis of a grade on its block, passive, it stays
	// there (it never leaves the map : DespawnSystem, ChunkEntities) ; its level the level given plus the levels of its grade
	void guard(int monster, int level, const std::string& grade, ska::Point<int> block, const std::string& lair = {});
	// The guardian of a lair is there (on the map, or asked to be placed)
	bool guarded(const std::string& lair);
	// The same, of an attitude (Battle.ambush)
	void ambush(int monster, int level, const std::string& grade, const std::string& attitude, ska::Point<int> block);

	// The script of the arrivals that do not walk in : the spawner starts it
	static constexpr auto ArrivalsFile = "./Data/Battle/arrivals.miniska";
	// The verbs of the arrivals (Battle.land, Battle.emerge, Battle.walkIn). False : no player.
	// A bird flies in from out of the screen (beyond the block, seen from the player) and lands on the block ; it flies away
	// after "stay" ms (0 : it stays)
	bool land(int monster, int level, const std::string& attitude, ska::Point<int> block, int stay);
	// The hideout rustles "rustle" ms, then the chromis hops out of it onto the block. "effect" : what the hideout throws
	// while it rustles ("leaves", "dust" : a rock, "splash" : the water)
	bool emerge(int monster, int level, const std::string& attitude, ska::Point<int> hideout, ska::Point<int> block, int rustle, const std::string& effect);
	// The leaves of a tree rustle "rustle" ms, then the chromis comes down from them on a silk thread onto the block
	// (under the tree)
	bool drop(int monster, int level, const std::string& attitude, ska::Point<int> leaves, ska::Point<int> block, int rustle);
	// It walks in from out of the screen (no room for it : false)
	bool walkIn(int monster, int level, const std::string& attitude);
	// The drawing of a wild chromis arriving or leaving (no physics body)
	ska::EntityId arrivalDrawing(int monster, ArrivalComponent arrival);
	// An arrival is over (ArrivalSystem) : the wild chromis on its block
	void wildArrived(const ArrivalComponent& arrival);
	// A wild bird flies away (its stay is over, a fearful one sees the player) : a drawing flies off, the wild chromis goes
	void takeOff(ska::EntityId wild);
	// The birds fly in from this far (blocks) and this high (pixels : over the highest buildings, the air of the drawing)
	static constexpr float FlightDistance = 13.F;
	static constexpr int FlightHeight = 280;

	// The members of the pack of a wild chromis on a leash to its leader
	void linkPack(ska::EntityId wild);
	// The wild chromis in a rectangle of blocks
	int wildIn(const ska::Rectangle& blocks);
	// The species met the least often where the player is (0 : none) : asks the rules, not in a step of a script
	int rarest();

private:
	// The species that have data (Data/Monsters/<id>.ini), where they live (its data read once)
	struct Species {
		int id = 0;
		std::string type1, type2;
		// Its official rate (Data/Battle/spawns.ini, hundredths of a percent ; 0 : never met), the level it is found from
		int rate = 0;
		int from = 0;
	};
	struct Guard {
		int monster;
		int level;
		std::string grade;
		ska::Point<int> block;
		std::string attitude = "passive";
		std::string lair;
	};

	const std::vector<Species>& species();
	// Water or the burrows of a dry bed around a block ; the species that comes there in the place of the one drawn
	bool shore(ska::Point<int> block);
	int drawSpecies(int drawn, int level, ska::Point<int> block);
	// The species that live in a place beside the ones of its chunk, their weights : asked once (biome, level, shore)
	const std::vector<std::pair<int, int>>& habitat(int biome, int level, bool near);
	// The few of them that are there in this season (encounters.miniska castSize) : the same ones in all a square of 2 x 2 regions
	std::vector<std::pair<int, int>> cast(ska::Point<int> block, int biome, int level, bool near, std::optional<chunks::Season> as = {});
	// One wild chromis near a point (the player) : as its arrival wants it (the script of the arrivals) ; walking in, between
	// rmin and rmax pixels away
	bool spawnOne(int idMob, int level, int pathType, ska::Point<int> near, float angle, unsigned int rmin, unsigned int rmax, const std::vector<unsigned int>& idBlocks, const std::string& forcedGrade = "");
	bool walkInAt(int idMob, int level, int pathType, const std::string& attitude, ska::Point<int> near, float angle, unsigned int rmin, unsigned int rmax, const std::vector<unsigned int>& idBlocks, ska::EntityId* created = nullptr);
	// A pack of "size" walks in : its leader (Grade::Leader) and its members around it, on a leash, the same attitude
	bool spawnPack(int idMob, int zoneLevel, int size, ska::Point<int> near, float angle, unsigned int rmin, unsigned int rmax, const std::vector<unsigned int>& idBlocks);

	WorldState& m_state;
	bool m_spawnsHeld = false;
	std::vector<std::tuple<int, int, std::string>> m_wildToSpawn;
	std::vector<Guard> m_guardsToPlace;
	std::vector<Species> m_species;
	std::map<std::tuple<int, int, bool>, std::vector<std::pair<int, int>>> m_habitats;
	// How often each species is met (its data read once)
	std::map<int, int> m_commonness;
	// The size of each grade met (percent) ; how far an aggressive wild chromis of a level sees, by its place : asked as they
	// are spawned (createWild is also called by the scripts)
	std::map<std::string, int> m_gradeScales;
	std::map<std::pair<int, int>, int> m_sights;
};
