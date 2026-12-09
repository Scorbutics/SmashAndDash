#pragma once
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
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
		// The land of its middle (borders::Land, its name : valley, racines... ; paper)
		std::string land;
		// The biome of the middle of each of its chunks (their names, biomes.ini), by rows : RegionChunks x RegionChunks
		std::vector<std::string> kinds;
	};

	// A thing a hook places : the block it wants (in the region, 0 .. its size - 1), the ground it needs ("free" : a block walked on, nothing on
	// it ; "open" : the 5 x 5 blocks around it so), the event line ("<script>, <arguments>" ; $x $y the block chosen, $zone the level of its
	// zone, $land the number of its land)
	struct HookPlace {
		std::string hook;
		int x = 0, y = 0;
		std::string need;
		std::string line;
	};

	// "<x> <y> <need> <event line>" : throws when it is not so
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
