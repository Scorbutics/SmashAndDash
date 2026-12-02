#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// The ghosts of the haunted cave (the Etude of the Forges and the Pinceaux : SCRIPTING.md "The Etudes") : restless colours (colour without
// line), each to lure into a pencilled outline of a ghost (line without colour) : there it becomes a painting. They come when the trainer's
// back is turned and stop when it faces them. Plain C++ : the rule the game plays (GhostSystem), the rooms the generator writes, the lab that
// solves them (tools/ghost-lab, ctest sad_ghosts) : one rule for all three.
namespace ghosts {
	struct Block {
		int x = 0, y = 0;
		bool operator==(const Block& o) const { return x == o.x && y == o.y; }
		bool operator!=(const Block& o) const { return !(*this == o); }
	};

	struct Room {
		int width = 0, height = 0;
		// 1 : a wall (the edge of the room, its rocks)
		std::vector<std::uint8_t> wall;
		// The pencilled outlines, the ghosts where they start, the door (where the trainer comes in, and is put back) ; its two doors, in the
		// middle of its bottom and of its top edge (Entered : the one it comes in by)
		std::vector<Block> outlines;
		std::vector<Block> ghosts;
		Block door;
		Block bottom, top;
		bool wallAt(int x, int y) const { return x < 0 || y < 0 || x >= width || y >= height || wall[static_cast<std::size_t>(y * width + x)] != 0; }
	};

	struct State {
		Block trainer;
		// Where it faces : a step of the 8 directions (dx, dy in -1 .. 1, not both 0)
		Block facing{ 0, -1 };
		std::vector<Block> ghosts;
		// A ghost painted (in its outline, still for good) ; an outline filled
		std::vector<bool> painted;
		std::vector<bool> filled;
		// The steps of the trainer since the ghosts last moved
		int clock = 0;
	};

	// How many steps of the trainer for one of the ghosts (the trainer walks a block in about 230 ms : a ghost, in about 460)
	constexpr int Tick = 2;

	// The trainer comes in : at the door, facing into the room, the ghosts where they start
	State Start(const Room& room);
	// The trainer sees that block : within 60 degrees of where it faces (through the rocks : the ghosts feel the gaze)
	bool Seen(const Block& trainer, const Block& facing, const Block& ghost);

	enum class Event { None, Touched, Painted, Cleared };
	// The ghosts move (a Tick) : each one not seen nor painted goes a block toward the trainer (the one of the 4 neighbours nearest to it,
	// free : no wall, no other ghost) ; onto an outline not filled : painted there. One on the trainer : Touched (the trainer back at the
	// door, the restless ones where they started : Reset)
	Event Move(const Room& room, State& state);
	void Reset(const Room& room, State& state);
	bool Cleared(const State& state);

	// What the trainer does : a step (it faces where it goes ; into a ghost : touched), a turn on the spot, a wait
	struct Action {
		enum Kind : std::uint8_t { Step, Turn, Wait } kind = Wait;
		Block d;
	};
	// An action, then the ghosts when it is their time. Touched : the state is put back (Reset)
	Event Act(const Room& room, State& state, const Action& action);

	// A room drawn from its seed : width x height with its edge, a few rocks, "count" ghosts and as many outlines, its two doors (the ghosts
	// far from both), come in by the bottom one
	Room Make(std::uint32_t seed, int count, int width = 11, int height = 9);
	// The same room come in by its top door (true) or its bottom one
	Room Entered(Room room, bool top);
	// The fewest actions that clear it from its door (never touched), none within "most" states searched
	std::optional<std::vector<Action>> Solve(const Room& room, std::size_t most = 4000000);
	// The room as text : # wall, . floor, o an outline, g a ghost, D the door (T the trainer, G a ghost painted, O an outline filled)
	std::string Draw(const Room& room, const State* state = nullptr);
}
