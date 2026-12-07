#pragma once
#include <optional>
#include <string>
#include <vector>
#include "Core/ECS/ECSDefines.h"
#include "Core/Point.h"

class WorldState;
class CustomEntityManager;

// The player walked by the tools (bind:game.walker, tools/agent ; only when the development console is open) : to a block, to a thing it
// then talks to. The way is found on the walls of the physics, the body walks with the physics as with the keys
// (GridMovementComponent::autopilot) : nothing is passed through. A fight met on the way is played to its end (the AI : SAD_BATTLE_AUTOPLAY), the
// messages are closed, then it goes on. One order at a time : the script that gives it waits for its answer
class Walker {
public:
	Walker(CustomEntityManager& entityManager, WorldState& worldState) : m_entityManager(entityManager), m_worldState(worldState) {}

	// To a block ("arrived"), to what stands on a block then the action key ("done" : its messages and its fight over). "side" : where
	// it comes from (0 below it, 1 on its right, 2 above, 3 on its left ; -1 any). "map <name>" : the map changed ; "no way ..." : why
	void to(ska::Point<int> block);
	void use(ska::Point<int> block, int side);
	// Until nothing happens (a fight, messages, a fade)
	void settle();
	// The way to a block as it is now, found at once : "way <blocks>", "no way" (nothing walked, nothing waited for : a way closed is told at
	// once, where "to" looks again a minute for one that opens)
	std::string way(ska::Point<int> block);
	// The team is healed whenever no fight is going on
	void care(bool active) { m_care = active; }
	bool busy() const { return m_order != Order::None; }
	const std::string& answer() const { return m_answer; }

	// Each logic step, before the systems
	void update(unsigned int elapsed);

private:
	enum class Order { None, To, Use, Settle };
	enum class Step { Walk, Face, Press, Quiet };
	bool calm(unsigned int elapsed);
	bool plan();
	void walk(unsigned int elapsed);
	void steer(int dx, int dy);
	void end(std::string answer);
	void begin(Order order, ska::Point<int> block, int side);
	std::optional<ska::EntityId> trainer() const;
	ska::Point<int> here() const;
	std::string inTheWay(ska::Point<int> block) const;

	CustomEntityManager& m_entityManager;
	WorldState& m_worldState;
	Order m_order = Order::None;
	Step m_step = Step::Walk;
	ska::Point<int> m_block{};
	int m_side = -1;
	std::string m_map;
	bool m_outdoors = false;
	std::string m_answer;
	// What it waits for (the log : once each time it changes)
	std::string m_waits;
	std::vector<ska::Point<int>> m_path;
	std::size_t m_next = 0;
	// The block it set off to, past the traps
	std::optional<ska::Point<int>> m_setOff;
	// Since nothing happens ; since the next block of the way is no nearer ; since there is no way ; since the order
	unsigned int m_quiet = 0, m_stuck = 0, m_noWay = 0, m_time = 0, m_key = 0, m_stepTime = 0;
	int m_replans = 0;
	float m_best = 0.F;
	int m_facing = 0;
	bool m_care = false;
};
