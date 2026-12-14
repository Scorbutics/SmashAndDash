#pragma once
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include "Biomes.h"
#include <vector>
#include "Chipset.h"

// The files of a generated world : a folder per
// map (the chunks w_<x>_<y> and the rooms w_room_<n> : its three layers, its light, its .ini, its events, its wild
// Chromis), a chipset per map (Chipsets), as the game reads them (SCRIPTING.md, "The world").
namespace worldgen {
	// Where the generator finds its data : Resources/Worldgen (shapes.txt, tiles.png, tiles.txt, rooms),
	// Resources/Chipsets (corr.png, tile_scripts) ; Data/Dungeons (what lives in them : Dungeon/Catalog.h) ; Data/World/spawns.txt (the
	// wild chromis of the chunks)
	struct Resources {
		std::string root = "./Resources";
		std::string dungeons = "./Data/Dungeons";
		std::string spawns = "./Data/World/spawns.txt";
	};

	// The format of the generated worlds : a save whose world is older is generated again (the same seed, SaveSlots).
	// 2 : the depth of the tiles in the properties of the chipsets (.prop) ; 3 : the hideouts of the wild chromis there ;
	// 4 : the front leaves of the tall grass (over the characters in it) ; 5 : the texts of the events in UTF-8 ; 6 : no
	// front leaves, the tall grass flagged in the chipsets (the legs of the characters in it are not drawn) ; 7 : no tree
	// canopy over the top of another tree ; 8 : the canopies and the boulders flagged (hideouts) ; 9 : the collision masks of
	// the tiles (.png.mask : the walls are the solid parts of the tiles, not their whole blocks) ; 10 : the maps of the
	// outdoors played as one (no teleport on their edges, the items placed on their blocks of the world) ; 11 : the infinite
	// world (InfiniteFiles.h : its chunks written as the player comes near them) ; 12 : the zones (the level of a chunk in
	// its .ini, its wild chromis at that level) ; 13 : the lairs (a champion in each region, a boss in some : their events) ;
	// 14 : the dungeons (World/Dungeon : their floors, the event of their tree) ;
	// 15 : their tree a landmark, their puzzles, the levels of their guardians
	// 35 : the borders of the painted world (World/Borders : the start may be another village, borders.txt)
	// 36 : the stones of the crossings beside their way
	// 37 : the first Croquis (its canvas in the region of the start, its room w_croquis : World/Dungeon/Croquis)
	// 38 : the dam (its stone on its crest, its handwheels, the ends of its way : Levels/dam.miniska)
	// 58 : no biome of snow in the infinite world, its biomes twice as wide
	// 61 : the item of a ruin is marked in its event (Levels/item.miniska : a ruin always has something)
	// 62 : the first small dungeon of a land (DungeonFiles SmallSiteOf), the thickets of brambles (Levels/bramble.miniska)
	// 63 : the first small dungeon of another land, the cracked boulders (Levels/boulder.miniska)
	// 64 : the eight small dungeons of the lands, the Croquis of a land in the first one
	// 65 : the neutral structures of the lands : an old outpost, a painter's camp (Levels/outpost.miniska, Levels/camp.miniska)
	// 84 : the lairs name no species : the kind of their place and a pick (Levels/lair.miniska : Data/Roster/roles.miniska)
	// 83 : the crevasses of the massifs of the Beyond : the entry of their ice cave (<cave>.entry), where a fall lands
	// 81 : the ice cave of each massif of the Beyond : its crevasse below the summit (DungeonFiles IceSiteOf, glace.ini)
	// 80 : the valley : its small dungeon, the first Croquis in its rest room (DungeonFiles ValleySiteOf) ; its outpost, camp, lookout (Places valleyNeutrals)
	// 78 : the eternal snow of the peaks : the snow biome within their snow line (Infinite::InSnow), the ice species there
	// 77 : the masterpieces, the peak of their land : above its small dungeons, 4 or 5 floors, the two abilities of the land on their way
	// 76 : the peaks of the Beyond, an end-game zone : 8 levels high in rings 24 wide over the regions around, their zone up to 10 levels more, climbed from the shores too
	// 75 : the peaks on joined ground, their rings kept without stairs, the way up cleared
	// 74 : the peaks rise, 5 levels more in rings around their summit (Infinite::setPeaks : the game only)
	// 73 : the rare species weighed alone (rare=1), the small dungeons of a land at one level
	// 72 : the peaks of the Beyond, one in each square of 6 x 6 regions
	// 71 : the neutral structures : a castle in each land, a mineshaft, a tower, a cave of mushrooms, a shipwreck or a greenhouse in one region in two
	// 70 : the updrafts and the dark burrows at the feet of the cliffs, seen from below
	// 69 : the updrafts, the dark burrows, the standing stones (Levels/glide, burrow, spirit)
	// 68 : the peaks : always in winter, their slopes climbed with the crampons, their summit (Levels/peak.miniska)
	// 67 : the fossils in the faces of the cliffs (Levels/fossil.miniska face : the ability Dig)
	// 66 : the rare chromis : a few in 100 in the spawns of their biomes, their homes behind the locks (the zone level in the events of the brambles, the boulders)
	// 92 : a land on an island off the coast of another (Data/World/layout.miniska ISLANDS : its moat, its ford ; World/Borders ; no sand across it, World/Dungeon/Ford ; no village near it ; its ford shallow up its shores, flat ground at its ends, its banks dry far in, a road from each of its ends to a village)
	// 93 : the valley, the Beyond and the paper numbered after the most lands there may be (borders::ValleyNumber 8, BeyondNumber 9, PaperNumber 10 : a land a pack adds never moves them ; the events, the landmarks, borders.txt)
	constexpr int WorldVersion = 93;
	// The version of what the generator makes (the design "lands as packs" : as in Minecraft, a new one applies to the chunks written after it,
	// never to those written before ; a region half written when it changed is finished by the new one) : written in each chunk
	// (<chunk>.ini [Generator] version), a world never generated again for it. WorldVersion is the format of the files of a world : a change
	// the game cannot read in a world written before (it is generated again, from its seed). Bump GeneratorVersion for a change of what is
	// placed, WorldVersion only when the files change
	// (103 : a land a pack that comes with the game : its biomes after the base's, their look blended in another order)
	// (104 : a second land a pack that comes with the game : the looks blended in their order of before again)
	// (105 : the lights of the lands, their structures (City.lamp))
	// (106 : the lights of the lands, other structures)
	// (107 : a third land a pack that comes with the game : its look, its city, the buildings of its villages ; the looks keep the cells their tiles leave empty)
	// (108 : the kinds of peaks, Data/World/peaks : a ring around the summit where it has room, nothing placed on its band nor on its
	// stream, no eternal snow when its kind says so, Places::rings)
	// (109 : the towns of the biomes (biomes.ini town=) ; the hooks told the pit of a ring (Region.pit))
	// (110 : the puzzles of the keys of the dungeons scripts, as the puzzles of the rooms : Levels/puzzles/play/<name>.miniska)
	// (111 : what an Etude places aside on its crest, on a crossing on a slant too : the kiln was off the crest, in the ravine)
	// (112 : the white tower on its Blank island, farther from its middle when nothing stands near it, before anywhere in its region)
	// (113 : the biomes of the Pinceaux, their structures, their villages and their city of the spiral : packs/pinceaux)
	// (114 : the haunted houses of the hooks, their need "haunt" : the one of the Pinceaux, packs/pinceaux/Data/World/regions/haunted.miniska)
	// (115 : the ruins of the Pinceaux, packs/pinceaux/Data/World/regions/ruins_pinceaux.miniska)
	// (116 : the ice caves of the peaks of the lands whose kind has one, the snow built in : their crevasses near the summit)
	// (117 : the wild chromis of the biomes of the lands, their own lines : the Forges' crucibles, packs/forges/Data/World/spawns.txt)
	constexpr int GeneratorVersion = 117;
	constexpr int InfiniteWorldVersion = 11;

	// Where the player starts : the block below the centre of the first village
	struct Start {
		std::string map;
		int x = 0;
		int y = 0;
		// Where a new game begins ("" : there)
		std::string spawnMap;
		int spawnX = 0;
		int spawnY = 0;
	};

	// The light of a room, one value per block corner : the shade of the back wall and of the furniture
	RgbImage RoomLight(const Room& room);

	// A wild chromis of a kind of chunk (a line of spawns.txt) ; rare : weighed by its chance alone, not by its commonness
	struct Spawn { int id, levelMin, levelMax, path, chance; bool rare = false; };
	// The wild chromis of each kind of chunk, by its name ("meadow", "autumn", "snow", "desert" : its biome ; "ocean" : the chunks mostly sea)
	using SpawnTable = std::map<std::string, std::vector<Spawn>>;
	// The table of a spawns.txt ; an error : no file, a line that does not read, a kind of chunk without any
	SpawnTable LoadSpawns(const std::string& path);
	// The tiles of the generator (folder : Resources/Worldgen) : the atlas, its painted tiles and the masks of the grounds when there are,
	// and the looks of the packs the biomes name (looks/<name>.png, .txt : BiomeKinds().looks())
	std::unique_ptr<Atlas> LoadAtlas(const std::string& folder);

	// Writes the world in folder (replaced) ; worldPath : the folder as the maps name it (the "file" of their chipset)
	void WriteWorld(const World& world, TileImages& images, const RgbImage& corr, const SpawnTable& spawns, const std::string& tileScripts,
		const std::string& folder, const std::string& worldPath);

	// A chunk of a region of the infinite world (Region.h), its rooms (their chipset : chipset_rooms_<rx>_<ry>), written in
	// folder (kept : the other regions are there)
	void WriteRegionChunk(const World& world, TileImages& images, const RgbImage& corr, const SpawnTable& spawns, const std::string& tileScripts,
		const std::string& folder, const std::string& worldPath, int cx, int cy);
	void WriteRegionRooms(const World& world, TileImages& images, const RgbImage& corr, const std::string& tileScripts,
		const std::string& folder, const std::string& worldPath, const std::string& chipset);

	// The whole of a world as one map "name" in folder, its chipset (chipset_<name>) in the meadow ; chipPath : the folder of
	// the chipsets as the map names it (the tile room)
	void WriteSingleMap(const World& world, TileImages& images, const RgbImage& corr, const std::string& tileScripts,
		const std::string& folder, const std::string& chipPath, const std::string& name);

	Start StartOf(const WorldPlan& plan);

	// A world of 8 x 8 chunks from a seed, written in folder (worldPath : as the maps name it, ends with '/'), step by
	// step (a step : a few hundred milliseconds at most ; the screen can be drawn between two of them)
	class WorldWriter {
	public:
		WorldWriter(std::int64_t seed, std::string folder, std::string worldPath, Resources resources = {});
		~WorldWriter();
		// Does the next step : false once the world is written
		bool step();
		bool done() const { return m_step >= steps(); }
		// 0 .. 1
		double progress() const { return static_cast<double>(m_step) / steps(); }
		// What the next step does (French, UTF-8 as the texts of the game : the loading screen)
		std::string stage() const;
		// Where the player starts (once done)
		const Start& start() const { return m_start; }
	private:
		struct State;
		int steps() const;

		std::int64_t m_seed;
		std::string m_folder, m_worldPath;
		Resources m_resources;
		std::unique_ptr<State> m_state;
		int m_step = 0;
		Start m_start;
	};

	// A world written at once (WorldWriter)
	// The wild chromis of a chunk (its Monsters/<i>.ini, read by MobSpawningSystem) : those of its kind, at the levels of its zone (ZoneSpread
	// around ; 0 : those of the table) : the text of each file, in order
	// The kind of spawns of a kind of biome : its name when spawns.txt has lines for it, else its look's
	std::string SpawnKind(const SpawnTable& table, Kind kind);
	std::vector<std::string> SpawnFiles(const SpawnTable& table, const std::string& kind, int zone);
	Start GenerateWorld(std::int64_t seed, const std::string& folder, const std::string& worldPath, const Resources& resources = {});
}
