#pragma once
#include "World/Streaming/ChunkGrid.h"

// The chunks of the world (the grid of the engine) : the outdoors is a grid of chunks "w_<x>_<y>" played as one map ; a room
// ("w_room_0", any other map) is a world of one chunk.
namespace chunks {
	using ska::streaming::Coordinates;
	using ska::streaming::Grid;
	using ska::streaming::Parse;

	// A chunk is loaded within LoadRadius blocks of the player and leaves past UnloadRadius (no coming and going on a
	// border). The screen shows about 9 blocks around the player : under VisibleRadius, the game waits for the chunk
	constexpr int LoadRadius = 20;
	constexpr int UnloadRadius = 28;
	constexpr int VisibleRadius = 12;
}
