#pragma once

// The sizes of the world (standard C++ : the game, the generator, the labs)
namespace units {
	// A block, in pixels (also as a float, for the positions of the entities)
	constexpr int BlockPixels = 48;
	constexpr float BlockLength = 48.F;
	// A chunk of the world, in blocks
	constexpr int ChunkBlocks = 40;
}
