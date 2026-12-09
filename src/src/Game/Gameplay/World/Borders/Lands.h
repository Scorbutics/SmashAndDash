#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>

// The lands of the painted world, as data (Data/World/lands.miniska : KEYS, SEASONS, AROUND, SEA, HOME, LIKE ; read once at the start by who runs
// the scripts, World/Hooks/ScriptHooks : SetLandSetup ; without it, the base's four). Plain C++.
//
// The numbers : the lands 0 .. N - 1 (each a faction : the factions are the lands), then N the valley (and, of the dungeons, the tower), N + 1 the
// Beyond, N + 2 the paper. The base's four : 0 the Pinceaux, 1 the Racines, 2 the Forges, 3 the Marees, 4 the valley, 5 the Beyond, 6 the paper.
namespace borders {
	enum class Land : std::uint8_t {};
	// The most lands a world may have (the arrays kept by land)
	constexpr int MaxLands = 8;
	constexpr int MinLands = 3;
	// The base factions (the content a land borrows : its dungeons, their themes, its abilities, its Croquis... : Like) and the tower
	constexpr int BaseLands = 4;
	constexpr int BaseTower = 4;

	struct LandSetup {
		// Their names in the data (the biomes of a land : Data/World/biomes.ini land=)
		std::vector<std::string> keys = { "pinceaux", "racines", "forges", "marees" };
		// The season that opens the way into each (chunks::Season : 0 spring, 1 summer, 2 autumn, 3 winter ; two may share one)
		std::vector<int> seasons = { 2, 0, 3, 1 };
		// The lands around the valley, turning (a land between ray k and k + 1 : around[k] ; the neighbours meet at a crossing of both seasons, their Etude)
		std::vector<int> around = { 1, 2, 0, 3 };
		// The land that may be mostly water (its share of land wanted lower, its bank wet where the summer dries it), -1 : none
		int sea = 3;
		// The land whose masterpiece stands in the valley (the Tree of the Racines : the dungeon of the start)
		int home = 1;
		// The base faction each land borrows what a pack does not give it (0 .. 3)
		std::vector<int> like = { 0, 1, 2, 3 };
	};

	// The setup of the lands (the base's when none was set) ; set once, before the world is made (not while it is read)
	const LandSetup& Lands();
	// Checked (an error each ; none : set) ; a setup with errors is not set
	std::vector<std::string> SetLandSetup(LandSetup setup);

	inline int LandCount() { return static_cast<int>(Lands().keys.size()); }
	inline Land LandOf(const int k) { return static_cast<Land>(k); }
	inline Land Valley() { return LandOf(LandCount()); }
	inline Land Beyond() { return LandOf(LandCount() + 1); }
	inline Land PaperLand() { return LandOf(LandCount() + 2); }
	inline bool IsLand(const Land land) { return static_cast<int>(land) < LandCount(); }
	// The season that opens a land, its tint (1 << season)
	inline int SeasonOf(const Land land) { return Lands().seasons[static_cast<std::size_t>(land)]; }
	inline int TintOf(const Land land) { return 1 << SeasonOf(land); }
	// The tints of all the lands (the way out to the Beyond needs them all : the base's 15)
	int AllTints();
	inline Land Around(const int k) { return LandOf(Lands().around[static_cast<std::size_t>(k)]); }
	// The sea land (-1 : none), the land of the valley's masterpiece
	inline int SeaLand() { return Lands().sea; }
	inline int HomeLand() { return Lands().home; }
	// The base faction a faction borrows from (the tower : the base's tower)
	inline int Like(const int faction) { return faction < 0 || faction >= LandCount() ? BaseTower : Lands().like[static_cast<std::size_t>(faction)]; }
	// The faction of the tower (the dungeons : 0 .. N - 1 the lands', N the tower)
	inline int Tower() { return LandCount(); }
	// The line of the crossings of the second ring (Crossing::line : 0 the valley, 1 the outer edge, 2 + k the ray k, then this)
	inline int IslandLine() { return 2 + LandCount(); }
}
