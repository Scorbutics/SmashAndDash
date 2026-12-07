#pragma once
#include "Runtime/Value/Integer.h"
#include <cstdlib>
#include <map>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>
#include "Chunks/StormDrain.h"
#include "Chunks/StormPath.h"
#include "Core/ECS/ECSDefines.h"
#include "Core/Point.h"
#include "Generation/Infinite.h"
#include "Base/Values/Numbers/NumberUtils.h"

class CustomEntityManager;
class WorldState;

// The storms of the world (SCRIPTING.md "The storms") : one an hour or so, it crosses the land where the player is. Under it the brush paints
// little, the colours are sucked out of the world (held : its heart will give them back), the lightning falls. What it says and costs :
// Levels/storm.miniska. Where it is follows the time played (chunks::StormPath), kept in the variables of the save.
class Storm {
public:
	static constexpr auto File = "./Levels/storm.miniska";
	// A strike : announced on the ground, then it falls, its light goes out (ms)
	static constexpr int Announced = 1000, Light = 450, Gone = 900;
	struct Strike {
		float x = 0.F, y = 0.F; // blocks
		int age = 0;
		bool fallen = false;
	};

	Storm(CustomEntityManager& entityManager, WorldState& worldState);
	void update(long long time, unsigned int ellapsedTime);
	// The save is there : its storm
	void load();
	void save() const;

	// One comes now, announced that long before (seconds) ; false : not here (the winter, the region of the start, indoors, one already)
	bool call(int seconds);
	// Where the player is : 0 out of it .. 3 its heart ; its middle (blocks) ; how far it is
	int ring() const { return m_ring; }
	std::optional<std::pair<float, float>> center() const;
	float distance() const { return m_distance; }
	// The player is outdoors, there is one, what is drawn : its fog, how far is seen (blocks), its light (0 .. 1)
	bool shown() const { return m_shown; }
	float fog() const { return m_fog; }
	float sight() const;
	float light() const;
	const std::vector<Strike>& strikes() const { return m_strikes; }
	// The cells of the painted world it holds
	const std::vector<std::pair<int, int>>& held() const { return m_drain.held(); }
	// Safe from it : near a lit brazier
	bool sheltered(float x, float y) const;
	bool brushWeak() const { return m_ring > 0 && !m_burst; }
	// The trainer under it walks, it does not run, slower and slower towards its heart (chunks::StormPath : GridMovementSystem)
	bool letsRun() const { return m_ring == 0 || m_burst; }
	float walkPace() const { return letsRun() ? 1.F : chunks::StormPath::WalkPace(m_distance); }
	// Its heart : an alpha, its guards (the pack HeartPack), those it calls (the next packs). None of them is kept with its chunk
	static constexpr int HeartPack = 900000;
	static constexpr bool Mine(int pack) { return pack >= HeartPack && pack <= HeartPack + 10000; }
	// They see the player from as far (blocks)
	static constexpr int WaveSight = 16;
	std::optional<std::pair<float, float>> heartAt() const;
	int wavesAlive() const;
	// The ring of light of its pulse (ms since ; -1 : none), then the wave comes
	static constexpr int PulseTime = 1400;
	int pulse() const { return m_pulse; }
	bool bursting() const { return m_burst; }

	// The lightning rod planted there : the strikes near it fall on it, the storm stays where it is ; once a storm ; false : not now
	static constexpr int RodTime = 60000;
	static constexpr float RodReach = 10.F;
	bool plant(float x, float y);
	bool rod() const { return m_rodLeft > 0; }

	// The tools of the agents : one is there at once, its middle so far from the player ; none, nothing wild around, its dice as given
	void place(float distance);
	// (false : a fight, a message, a map coming)
	bool scene(int seed);

private:
	void end();
	void begin(float x, float y, long long warning);
	bool seasonal(int x, int y, bool asked);
	void drain(float px, float py, unsigned int ellapsedTime);
	void strike(float px, float py, unsigned int ellapsedTime);
	void fall(Strike& strike, float px, float py);
	// A fight under it : the lightning falls on its arena, on the fighters of both sides more than half of the times ; what it costs them
	void battle();
	void fallOnFighters(const Strike& strike);
	bool spared(int x, int y);
	// The roads of a cell of villages, prepared a little at each call (their first lookup is long : a freeze) ; true : there
	bool prepare(worldgen::Infinite& plan, int i, int j);
	void start(const std::vector<std::string>& args);
	std::vector<ska::EntityId> wild(int from, int to) const;
	std::optional<ska::EntityId> heartEntity() const;
	int ask(const char* what, const std::vector<ska::Integer>& args, int otherwise) const;
	std::optional<ska::Point<int>> freeNear(float x, float y, int reach, const std::set<std::pair<int, int>>* among = nullptr) const;
	std::set<std::pair<int, int>> walkable(float px, float py, int reach) const;
	void heart(float px, float py, bool outdoors, unsigned int ellapsedTime);
	void fight();
	void burst();
	void scatter(bool gone);
	void waves(float px, float py, unsigned int ellapsedTime);
	void wave(float px, float py);
	float random();

	CustomEntityManager& m_entityManager;
	WorldState& m_worldState;
	std::optional<chunks::StormPath> m_path;
	long long m_time = 0;
	int m_ring = 0;
	float m_distance = 1e6F;
	bool m_shown = false;
	float m_fog = 0.F;
	std::vector<Strike> m_strikes;
	chunks::StormDrain m_drain;
	// The regions it takes nothing from (all painted)
	std::map<std::pair<int, int>, bool> m_whole;
	std::vector<std::pair<float, float>> m_fires;
	unsigned int m_firesAge = 1000;
	unsigned int m_check = 0;
	unsigned int m_drained = 0;
	int m_next = 2000;
	unsigned int m_hurt = 0;
	struct Roads {
		int step = 0;
		std::vector<std::pair<worldgen::Cell2, worldgen::Cell2>> todo;
		std::unordered_set<std::uint64_t> blocks;
		bool done = false;
	};
	std::map<std::pair<int, int>, Roads> m_roads;
	std::minstd_rand m_random{ ska::NumberUtils::newSeed() };
	bool m_burst = false;
	bool m_heartBorn = false, m_heartThere = false;
	unsigned int m_heartWait = 0;
	// The fight going on : 0 none, 1 against the heart, 2 it came with one of its guards, 3 another one
	int m_fought = 0;
	float m_rodX = 0.F, m_rodY = 0.F;
	int m_rodLeft = 0;
	bool m_rodUsed = false;
	int m_wave = 0, m_waves = 0, m_pulse = -1;
	// The region of the start
	std::pair<int, int> m_home;
};
