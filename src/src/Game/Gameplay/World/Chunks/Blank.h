#pragma once
#include <functional>
#include "ChunkImages.h"

// The bare paper of the painted world (World/Borders : the edges of the painting) : its blocks are walls, nothing stands on them. Done to a
// chunk as it comes (WorldStreamer::stage), its files unchanged (plain C++, no engine : ctest -R sad_chunks). Their ground stays drawn
// (the shader draws the paper where the smooth edge says : PaperLook), its cells copied into new rows of the chipset, solid all over
namespace chunks {
	// The blocks "paper" (by the blocks of the chunk) : their ground a solid copy of its cell, nothing over it. How many blocks
	int Blank(Images& images, const worldgen::RgbImage& corr, const std::function<bool(int, int)>& paper);
	// What stands on the layers over the ground (a tree, a rock : several cells, their depth in the properties of the chipset) taken away
	// whole, never cut : when it stands on a block "there" ; with "touching", when any of its cells is on one (the paper drawn over it).
	// Called before what hides the ground (Blank, Level, the water of a crossing). How many cells
	int ClearObjects(Images& images, const worldgen::RgbImage& corr, const std::function<bool(int, int)>& there, bool touching);
	// The blocks "there" made a way on foot (the way through a crossing and its approaches, whatever the terrain the generator laid
	// there) : all of their ground (a cliff, a rim, a stair, another ground) becomes the plain ground most of the way has (else most of the
	// chunk : the green of the properties of a flat tile is 1) ; the water stays ; nothing beside the way (the paper, the decks). How many
	// blocks of ground changed
	int Level(Images& images, const worldgen::RgbImage& corr, const std::function<bool(int, int)>& there);
	// An obstacle on the blocks "there" (a crossing closed : World/Borders) : its drawing (Tile x Tile, the colour key around it) a cell
	// added below the chipset, on the middle layer of those blocks, a wall all over. How many blocks
	int Obstacle(Images& images, const worldgen::RgbImage& corr, const worldgen::RgbImage& drawing, const std::function<bool(int, int)>& there);
	// A floor on the blocks "there" : walked on, nothing over it, the ground a new cell : "drawing" (Tile x Tile, the colour key around it) over
	// the cell (column, row) of the chipset (a lily over the water, the deck of a dam). Solid : a wall all over (a ravine ; a ground cell
	// replaced, its object with it : an object standing on the ground cell is drawn over the middle layer). How many blocks
	int Floor(Images& images, const worldgen::RgbImage& corr, const worldgen::RgbImage& drawing, int column, int row, const std::function<bool(int, int)>& there,
		bool solid = false);
	// The first frame of a sheet of the characters (Sprites/Charsets : frames of Frame pixels) as a cell
	constexpr int Frame = 72;
	worldgen::RgbImage CellOfSheet(const worldgen::RgbImage& sheet);
}
