#pragma once
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// The hooks of the regions (SCRIPTING.md "The hooks of the regions") : the scripts of the packs, Data/World/regions/<name>.miniska, asked once
// a region of the infinite world (InfiniteWriter) what they place in it. Coarse : a region (8 x 8 chunks) is told its place, its land and the
// biome of each of its chunks ; a hook answers where it wants each thing (a block of the region, roughly), the ground it needs, and the event
// of the map that places it (a script of Levels, as the generator's own : Levels/spirit.miniska, place, <x>, <y>) ; the writer moves each to
// the nearest block that fits. A pure function of the region and the seed : the same world each time, natively and in the web worker.
//
// The generator knows the hooks by this interface only (plain C++) : who runs the scripts registers itself (World/Hooks/ScriptHooks.cpp,
// skalang : the game, the web worker, tools/biome-lab) ; a program that does not link it has none (the golden tests : the base has none).
namespace worldgen {
	// What a hook is told of a region
	struct HookRegion {
		int rx = 0, ry = 0;
		std::int64_t seed = 0;
		// The land of its middle (borders::Land, its name : valley, the key of a land... ; paper)
		std::string land;
		// The biome of the middle of each of its chunks (their names, biomes.ini), by rows : RegionChunks x RegionChunks
		std::vector<std::string> kinds;
		// The pit of the ring of a peak whose middle is in it (Places::PitAt) : its middle (in the region) and how far out it reaches ; [] : none
		std::vector<int> pit;
		// The fords of the moats of the lands of the ring (borders::Borders::ringFords ; all of them, wherever they are) : "<land> <its number>
		// <x> <y> <outx> <outy>", the key of the land of the moat, the number of the ford among its fords (the one from the valley 0), its inner
		// end and its outer end, in the blocks of the region (out of 0 .. 319 : out of it)
		std::vector<std::string> fords;
	};

	// A ruin a hook places (its need "ruin") : drawn structures (their stamps, Resources/Worldgen/shapes.txt : remain_arch...) around its block,
	// on plain grass, and the plaza of a paving under them (the tiles of its corners, <paving>_<corners> : ancient), out to a worn radius. Built
	// with the region, before what grows (Layers : World::placeRemains), moved to the nearest block that fits within RuinReach
	struct HookRuin {
		std::string hook;
		// Its block : in the region (a hook's answer), then in the world (RegionOptions)
		int x = 0, y = 0;
		std::string paving;
		double radius = 0.;
		// The stamps, their top left from its block
		std::vector<std::pair<std::string, std::pair<int, int>>> stamps;
		// Its mark in the paving (the medallion : <paving>_m), from its block
		std::optional<std::pair<int, int>> mark;
		// A path (its need "path" : no stamps) : the points of its line (in the region, then in the world), from its block ; its width (blocks)
		std::vector<std::pair<int, int>> path;
		double width = 0.;
		// A haunted house (its need "haunt" : a ruin whose first stamp is a structure of the packs with a door) : its door leads into rooms of
		// ghosts climbed up and back (dungeon::HauntedHouse) ; the last one cleared : the Carnet mark "stroke", the tint of the season "tint"
		// taught (-1 : none ; Levels/cave_door.miniska home)
		bool haunted = false;
		std::string stroke;
		int tint = -1;
		// Its tiles (tiles=<kind> : Resources/Dungeon/<kind>.png, a pack's own, tools/assets/dungeon3d.sh ; the haunted cave's : hantee)
		std::string tiles = "hantee";
	};
	// A haunted house placed (World::haunts) : the block of its door, what it gives
	struct HookHaunt {
		std::pair<int, int> door;
		std::string stroke;
		int tint = -1;
		std::string tiles;
	};
	// How far a ruin moves to fit, its plaza at most (blocks from its block)
	constexpr int RuinReach = 8;
	// The pavings drawn (their tiles <paving>_<corners>, _1111b, _m : tools/worldgen/tiles.py ANCIENT)
	bool PavingDrawn(const std::string& paving);

	// A thing a hook places : the block it wants (in the region, 0 .. its size - 1), the ground it needs ("free" : a block walked on, nothing on
	// it ; "open" : the 5 x 5 blocks around it so ; "ruin" : a ruin, "haunt" : a haunted house, "path" : a path of flagstones, HookRuin), the event line ("<script>, <arguments>" ; $x $y the block chosen,
	// $zone the level of its zone, $land the number of its land ; none for a ruin)
	struct HookPlace {
		std::string hook;
		int x = 0, y = 0;
		std::string need;
		std::string line;
		std::optional<HookRuin> ruin;
	};

	// "<x> <y> <need> <event line>", "<x> <y> haunt stroke=<Carnet mark> [tint=<season>] [tiles=<kind>] paving=... (as a ruin, its first stamp a structure
	// with a door)", "<x> <y> ruin paving=<paving> radius=<r> [mark=<dx>,<dy>] <stamp>@<dx>,<dy>...", "<x> <y> path
	// paving=<paving> width=<w> <x>,<y>..." (a path of a paving, worn, on the plain ground along the line from its block through its points, all
	// of them in the region) : throws when it is not so
	HookPlace ParseHookPlace(const std::string& hook, const std::string& text, int regionSize);
	// The event line of a place, its marks replaced
	std::string HookEvent(const std::string& line, int x, int y, int zone, int land);

	class RegionHooks {
	public:
		virtual ~RegionHooks() = default;
		// The hooks, by name (the files of Data/World/regions)
		virtual const std::vector<std::string>& names() const = 0;
		// What they place in the region, hook after hook ; a hook that fails places nothing and is told in errors()
		virtual std::vector<HookPlace> place(const HookRegion& region) = 0;
		// The failures since the last call (a hook that does not compile : once)
		virtual std::vector<std::string> errors() = 0;
	};

	// Who runs the scripts : the hooks of the files of the game (none when no pack has any) ; each writer makes its own (a thread each)
	using RegionHooksFactory = std::function<std::unique_ptr<RegionHooks>()>;
	void SetRegionHooks(RegionHooksFactory factory);
	// Null : no hook
	std::unique_ptr<RegionHooks> MakeRegionHooks();
	// The folder of the hooks (./Data/World/regions ; a lab : another)
	std::string& RegionHooksFolder();
}
