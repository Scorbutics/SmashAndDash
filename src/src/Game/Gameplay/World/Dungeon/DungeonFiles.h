#pragma once
#include "Places.h"
#include <functional>
#include <cstdint>
#include <optional>
#include <string>
#include "../Generation/Infinite.h"
#include "../Generation/Layers.h"
#include "../Generation/Png.h"
#include "Catalog.h"
#include "Floors.h"

// The dungeons of the infinite world : the region of the start has one, and one region in each square of Square x Square.
// Written by InfiniteWriter beside the files of the generator (which does not know them : its golden tests stay)
namespace dungeon {
	constexpr int Square = 3;
	struct Site {
		Place place;
		// The block of the world of the tree
		int x = 0;
		int y = 0;
		Layout layout;
	};
	// "near" : its entrance is near this block (the end of the ford : Ford.h). The dungeon of a region built (none : no dungeon there, or no room for its tree). "start" : the block where the game starts
	// The blocks around its entrance where nothing grows nor stands (its plaza, what would hide it)
	std::vector<std::pair<int, int>> Surroundings(const Site& site);
	// "open" : the blocks where it may stand (World/Borders : away from the paper ; none : everywhere)
	// "places" : which regions have a dungeon, of what kind (World/Dungeon/Places)
	std::optional<Site> SiteOf(const Catalog& catalog, worldgen::Infinite& infinite, const worldgen::World& world, const Places& places, int rx, int ry, std::pair<int, int> start,
		std::optional<std::pair<int, int>> near = {}, const std::function<bool(int, int)>& open = {});
	// A small dungeon of a land (Places::smalls : its land, which one), its door on open ground near its place there ; none : no room for it
	std::optional<Site> SmallSiteOf(const Catalog& catalog, worldgen::Infinite& infinite, const worldgen::World& world, const Places& places, int land, int which,
		const std::function<bool(int, int)>& open = {});
	// Its names (its maps <id>_<floor>, its game variables <id>_...) : w_<kind of its theme>_petit_<land><which>
	std::string SmallId(const std::string& kind, int land, int which);
	// The small dungeon of the valley (the first Croquis in its rest room, its door near "near" : CroquisSite, a short walk from the village) :
	// a painter's hut, its own zone, no tool ; Place::small ValleySmall (2 x the valley + 0 : the base's 8)
	inline int ValleySmall() { return 2 * borders::LandCount(); }
	// The ice cave of a massif of the Beyond (Catalog ice : a small dungeon, its floors the winter's, its rooms of ice), its crevasse on open
	// ground near "near" (below its summit) : Place::small IceSmall (the base's 9), its maps w_glace_<rx>_<ry>_<floor>
	inline int IceSmall() { return 2 * borders::LandCount() + 1; }
	std::optional<Site> IceSiteOf(const Catalog& catalog, worldgen::Infinite& infinite, const worldgen::World& world, int rx, int ry, std::pair<int, int> near,
		const std::function<bool(int, int)>& open);
	std::optional<Site> ValleySiteOf(const Catalog& catalog, worldgen::Infinite& infinite, const worldgen::World& world, std::pair<int, int> near, const std::function<bool(int, int)>& open);
	// Its floors (maps of the world)
	void Write(const Site& site, const worldgen::RgbImage& corr, const std::string& folder);
	// One floor as a map of the world (<folder>/<its name>) : its layers, its light, its chipset (Resources/Dungeon/<kind>.png), its events ;
	// false : written already. "cold" : the light of a tower ; "roof" : the light of the day
	bool WriteFloor(const Floor& floor, const std::string& kind, bool cold, bool roof, const worldgen::RgbImage& corr, const std::string& folder);
	// The events of a chunk written : the tree, when it stands there
	// The old stone on the bank of a moat (Levels/seed.miniska)
	void AddStone(const worldgen::Block& moat, const std::string& folder, int cx, int cy);
	void AddEntrance(const Site& site, const std::string& folder, int cx, int cy);
}
