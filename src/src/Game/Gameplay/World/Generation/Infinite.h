#pragma once
#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
#include "Terrain.h"

// The infinite world (its golden file : tests/worldgen/infinite.txt) : a
// continuous world generated region by region as the player walks. Every value is a pure function of the block (the
// blocks of the game : the chunks 0 .. WorldChunks - 1, the start at the centre) and of the seed : a region generated
// alone is the same as with its neighbours, in any order. The stages : the climate (fixed rank tables, a local majority
// filter of the biomes), the continents and the ocean, the villages (one at most per cell of a lattice), the roads
// (each village to its nearest ones, an A* in a box around the two), the terrain, its terraces cleaned and their stairs
// (passes of a bounded reach, in a window around the blocks asked).
namespace worldgen {
	constexpr int RegionChunks = 8;
	constexpr int Region = RegionChunks * Chunk;
	constexpr int WorldChunks = 512;
	constexpr int Center = WorldChunks / 2 * Chunk;
	constexpr int VillageCell = 144;
	constexpr int RoadCells = 2;

	// The kinds of sea of a block (none : the land, or a lake)
	enum class Sea : std::uint8_t { None = 0, Shallows = 1, Deep = 2, Reef = 3, Bar = 4 };

	// The share of the world under a value of fbm (3 or 4 octaves : RANK3, RANK4)
	double Rank3(double v);
	double Rank4(double v);
	// The seed of a cell of the lattice of the villages (a 31 bits hash)
	std::int64_t CellSeed(std::int64_t seed, std::int64_t i, std::int64_t j);
	// Floor division and modulo (the blocks are positive in the game : the same as Python for any integer)
	inline int FloorDiv(int a, int b) { return a / b - ((a % b != 0) && ((a < 0) != (b < 0)) ? 1 : 0); }
	inline int FloorMod(int a, int b) { return a - FloorDiv(a, b) * b; }

	using Cell2 = std::pair<int, int>;

	// A village of the infinite world : in a cell of the lattice
	struct CellVillage {
		CellVillage(Village village) : v(std::move(village)) {}
		Village v;
		bool first = false;
		Cell2 cell;
		// The distance to the village up to 8 blocks (its ground levelled), up to 12 (its biome)
		std::unordered_map<std::uint64_t, int> near;
		std::map<Block, int> nearBiome;
		std::unordered_map<std::uint64_t, int> nearBiomeFast;
	};

	inline std::uint64_t Key(int x, int y) { return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(x)) << 32) | static_cast<std::uint32_t>(y); }

	// The terrain of blocks (cleaned), their stairs (sorted by rows : y then x), the terraces out of reach
	struct Area {
		int x0 = 0, y0 = 0, width = 0, height = 0;
		std::vector<Cell> terrain;     // by rows
		std::vector<Block> stairs;     // (x, y) blocks of the world, by rows
		int unreached = 0;
		const Cell& at(int x, int y) const { return terrain[static_cast<std::size_t>(y - y0) * static_cast<std::size_t>(width) + static_cast<std::size_t>(x - x0)]; }
	};

	// The frozen lake (World/Dungeon/Places, the game only : the Python reference does not know it) : its middle, the radius of its islet,
	// of its water, of the flat ground around
	struct Pond {
		Block middle;
		int island = 0, water = 0, ground = 0;
	};

	class Infinite {
	public:
		explicit Infinite(std::int64_t seed);
		~Infinite();
		Infinite(const Infinite&) = delete;
		Infinite& operator=(const Infinite&) = delete;

		std::int64_t seed() const { return m_seed; }

		// The climate : 0 the open sea .. 1 the land ; 0 flat .. 1 mountains ; the biome of the climate, before the
		// smoothing ; the biome before the villages ; the biome of a block
		double continent(int x, int y) const;
		double relief(int x, int y) const;
		// (Kinds of biomes : Data/World/biomes.ini, Biomes.h ; the look of one : BiomeKinds()[kind].look)
		Kind climateAt(int x, int y);
		Kind baseBiome(int x, int y);
		Kind biome(int x, int y);

		// The height of a block (levelled around a village), before the villages ; its kind of sea
		double height(int x, int y);
		double landHeight(int x, int y);
		// The ground of a block before the villages and the moats of the borders (what a village's plan is told : Village.ground) : "deep",
		// "water" (the shallows, the reefs), "sand" (a shore, a bar), "land"
		std::string groundAt(int x, int y);
		Sea ocean(int x, int y);
		// The moats of the regions : the middle of the one of a region (World/Dungeon/Moat : the game only)
		using Moats = std::function<std::optional<Block>(int rx, int ry)>;
		void setMoats(Moats moats) { m_moats = std::move(moats); m_moat.clear(); }
		// The peaks of the regions : the one a region is part of (World/Dungeon/Places peaks : the game only, as the moats ; the Python reference
		// and its golden regions know none) : around its summit the land rises "rise" levels more, in rings "ring" blocks wide (a land's : 5, 14 ;
		// the Beyond's, an end-game zone : 8, 24, over the regions around) ; its zone "zone" levels higher at the summit, less down its slopes
		// (zoneLevel : the land's 0, the Beyond's 10)
		struct Peak {
			Block at;
			int rise = 5;
			int ring = 14;
			int zone = 0;
			// Its eternal snow : the blocks within about "snow" blocks of its summit, its edge wavy (InSnow) : the snow biome whatever the
			// season (biome), its ice and its cold in the game (WorldStreamer::peakAt) ; 0 : none
			int snow = 0;
		};
		// A block under the eternal snow of a peak (its line wavy : 18 % of its radius, from the seed)
		static bool InSnow(const Peak& peak, int x, int y, std::int64_t seed);
		using Peaks = std::function<std::optional<Peak>(int rx, int ry)>;
		void setPeaks(Peaks peaks) { m_peaks = std::move(peaks); m_peak.clear(); }
		bool hasPeaks() const { return static_cast<bool>(m_peaks); }
		static constexpr int PeakRise = 8;
		int peakRise(int x, int y);
		// The peak a block's region is part of (none : nullptr)
		const Peak* peakOfBlock(int x, int y);
		// The frozen lake, as a moat : its islet, its water, its ground
		void setLake(std::optional<Pond> lake) { m_lake = std::move(lake); }
		const std::optional<Pond>& lake() const { return m_lake; }
		// 0 none there, 1 its island, 2 its water, 3 the flat ground around (a moat or the lake)
		int moat(int x, int y);
		const std::optional<Block>& moatOf(int rx, int ry);
		// The land of the borders of a block (LandNames, -1 none : World/Borders, the game only) : the variants of the biomes there
		// (Biomes::variant ; none in the data : not asked). Before anything is asked of the world
		using LandOf = std::function<int(int x, int y)>;
		void setLands(LandOf lands) { m_lands = std::move(lands); m_base.clear(); m_sites.clear(); m_villages.clear(); m_roads.clear(); m_cellRoads.clear(); m_nearest.clear(); if (m_roadCosts) { m_roadCosts->clear(); } }
		// The middle of a land of the borders (LandNames : World/Borders, the game only ; none : the land is not there) : its capital, the
		// village of that land nearest it whose biome has city= (biomes.ini [City <name>], City.h). Before anything is asked of the world
		using LandMiddle = std::function<std::optional<Block>(int land)>;
		void setLandMiddles(LandMiddle middle) { m_landMiddle = std::move(middle); m_capitals.clear(); m_villages.clear(); m_roads.clear(); m_cellRoads.clear(); m_nearest.clear(); }
		// The cell of the capital of a land (none : no village there with city=)
		std::optional<Cell2> capital(int land);
		// The moats of the islands of the borders (World/Borders moatAt, the game only) : how much of a block is their water (0 .. 1, its shore
		// between), "ford" its shallow ford ; the land lowered there, under the water. Before anything is asked of the world
		using LandMoat = std::function<double(int x, int y, bool& ford)>;
		void setLandMoat(LandMoat moat) { m_villageMoat = moat; m_landMoat = std::move(moat); m_base.clear(); m_sites.clear(); m_villages.clear(); m_roads.clear(); m_cellRoads.clear(); m_nearest.clear(); if (m_roadCosts) { m_roadCosts->clear(); } }
		// (The ground at the ends of the ford of an island : flat, as beside a road ; a road from each of its ends to the nearest village
		// on its side (none across water) : the ford walked to whatever the terraces)
		void setFordWay(std::function<bool(int, int)> way, std::vector<Block> ends) { m_fordWay = std::move(way); m_fordEnds = std::move(ends); m_fordRoads.reset(); m_cellRoads.clear(); }
		// (Only no village near a moat, the land as it is : the world the places and the game read, the same villages as the world written)
		void setVillageMoat(LandMoat moat) { m_villageMoat = std::move(moat); m_sites.clear(); m_villages.clear(); m_roads.clear(); m_cellRoads.clear(); m_nearest.clear(); }
		// The blocks of water that are sand (World/Dungeon/Ford : the game only)
		void setFord(std::unordered_set<std::uint64_t> blocks) { m_ford = std::move(blocks); }

		// The villages : the site of a cell and its biome, the cell of the first village, the village of a cell, of the
		// cell of a block (nullptr : none)
		// The site of the village of a cell (none : no village there) : its block, its biome ; chosen by the script of its biome's villages when it
		// has a site (Villages.h SiteVillage), else the game's choice ; scripted false : the game's choice (the capitals : a city stands where it is)
		std::optional<std::pair<Block, Kind>> site(int i, int j, bool scripted = true);
		Cell2 start();
		// Another village is the first one (World/Borders : the game only) : what was kept of the villages and the roads is forgotten
		void setStart(Cell2 cell);
		const CellVillage* village(int i, int j);
		const CellVillage* villageOf(int x, int y) { return village(FloorDiv(x, VillageCell), FloorDiv(y, VillageCell)); }

		// The roads : the nearest villages of a cell, its links (both ways), the box of a road, its blocks (nullptr : no
		// way), its middle (from the smaller cell), the roads of the villages of cells, of a cell
		const std::vector<Cell2>& nearest(int i, int j);
		std::vector<Cell2> links(int i, int j);
		std::array<int, 4> roadBox(const Village& a, const Village& b) const;
		const Blocks* road(Cell2 a, Cell2 b);
		const std::vector<Block>* roadPath(Cell2 a, Cell2 b);
		std::vector<std::pair<Cell2, Cell2>> roads(int ci0, int cj0, int ci1, int cj1);
		const std::unordered_set<std::uint64_t>& roadsOfCell(int i, int j);
		bool onRoad(int x, int y);
		bool nearRoad(int x, int y, int limit = 2);
		// A road from a block to the nearest village reached over the land (the ends of a ford : World/Borders) ; none : no village reached
		// The cost of each block for the roads kept from one search to the next (borders::Fit : the shapes of a start search the same land), until
		// the start changes or it is turned off
		void keepRoadCosts(bool on) { if (on) { m_roadCosts.emplace(); } else { m_roadCosts.reset(); } }
		std::optional<std::vector<Block>> roadToVillage(Block end, const std::function<bool(int, int)>& blocked, const std::function<bool(const Block&)>& villageOk);

		// The level of the zone of a chunk (its wild chromis) : 2 .. 100
		int zoneLevel(int cx, int cy);
		// The level its zones start from (the Tomes : the team that enters a new world, <world>/tome.txt ; 0 the first world) : added to
		// every zone, 100 at most
		void setBaseline(int baseline) { m_baseline = baseline; }
		int baseline() const { return m_baseline; }
		static constexpr int ZoneSpread = 2;

		// The ground of a block and its level (before the cleaning)
		Cell classify(int x, int y);
		// The blocks x0 .. x1 - 1, y0 .. y1 - 1 : cleaned, their stairs (a window Apron blocks wider)
		Area area(int x0, int y0, int x1, int y1);

		// The values kept (the caches), forgotten (computed again when asked : pure functions) ; no village or road
		// given before may be kept by the caller
		std::size_t cached() const;
		void forget();
		// The same, their memory freed later, a bit at each call of release (hundreds of thousands of values freed at once hold
		// a frame of the game)
		void forgetLater();
		// Frees "count" values of what was forgotten later, a village among them
		void release(std::size_t count);

	private:
		std::optional<std::pair<Block, Kind>> chooseSite(int i, int j, bool scripted);
		// The height of a block before the moats of the borders
		double bareHeight(int x, int y);
		double roadCost(int x, int y);
		struct RoadEntry {
			bool done = false;
			std::optional<Blocks> blocks;
			std::optional<std::vector<Block>> path;
		};

		std::int64_t m_seed;
		int m_baseline = 0;
		// The kinds of biomes (read once : BiomeKinds) ; the kind of the snow of the peaks (-1 : none)
		const Biomes* m_kinds;
		int m_snow;
		double m_ox, m_oy;
		std::unordered_map<std::uint64_t, Kind> m_climate;
		std::unordered_map<std::uint64_t, Kind> m_base;
		std::map<Cell2, std::unique_ptr<CellVillage>> m_villages;
		std::map<std::pair<Cell2, bool>, std::optional<std::pair<Block, Kind>>> m_sites;
		std::map<std::pair<Cell2, Cell2>, RoadEntry> m_roads;
		std::map<Cell2, std::unordered_set<std::uint64_t>> m_cellRoads;
		std::map<Cell2, std::vector<Cell2>> m_nearest;
		// What was forgotten, not freed yet (forgetLater)
		struct Forgotten {
			std::unordered_map<std::uint64_t, Kind> climate, base;
			std::map<Cell2, std::unique_ptr<CellVillage>> villages;
			std::map<std::pair<Cell2, Cell2>, RoadEntry> roads;
			std::map<Cell2, std::unordered_set<std::uint64_t>> cellRoads;
			std::map<Cell2, std::vector<Cell2>> nearest;
		};
		Forgotten m_forgotten;
		std::unordered_set<std::uint64_t> m_ford;
		Moats m_moats;
		std::map<Cell2, std::optional<Block>> m_moat;
		Peaks m_peaks;
		LandOf m_lands;
		LandMiddle m_landMiddle;
		std::map<int, std::optional<Cell2>> m_capitals;
		bool nearMoat(int x, int y) const;
		LandMoat m_landMoat;
		LandMoat m_villageMoat;
		std::function<bool(int, int)> m_fordWay;
		std::vector<Block> m_fordEnds;
		std::optional<std::unordered_set<std::uint64_t>> m_fordRoads;
		std::optional<std::unordered_map<std::uint64_t, double>> m_roadCosts;
		const std::unordered_set<std::uint64_t>& fordRoads();
		std::map<Cell2, std::optional<Peak>> m_peak;
		std::optional<Pond> m_lake;
		std::optional<Cell2> m_start;
	};
}
