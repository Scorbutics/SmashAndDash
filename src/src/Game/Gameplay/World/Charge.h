#pragma once
#include <set>
#include <string>
#include <utility>

class WorldState;

// The charge carried in a room of the tower (Levels/puzzles/charge) : it empties as the player walks, a slab takes 1, the bare floor 3. Lost when it
// is empty, in a fight, on another map : the script is told (Levels/puzzles/play/charge.miniska, use, lost). Its light around the player : Graphic/TowerLight
class Charge {
public:
	static constexpr int Slab = 1, Bare = 3;

	explicit Charge(WorldState& worldState) : m_worldState(worldState) {}
	// Taken, where the player stands (that block costs nothing) ; the slabs, what is closed (the feet of who leans on
	// it are there : not a step) : blocks of the map
	void take(int budget, std::set<std::pair<int, int>> slabs, std::set<std::pair<int, int>> closed);
	void drop() { m_left = 0; }
	int left() const { return m_left; }
	int budget() const { return m_budget; }
	void update();

private:
	std::pair<int, int> block() const;
	void lost();

	WorldState& m_worldState;
	std::set<std::pair<int, int>> m_slabs, m_closed;
	std::pair<int, int> m_at;
	std::string m_map;
	int m_left = 0, m_budget = 1;
};
