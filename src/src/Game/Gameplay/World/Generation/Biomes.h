#pragma once
#include <algorithm>
#include <map>
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
#include "City.h"
#include "Climate.h"
#include "../Borders/Lands.h"

// The biomes of the infinite world as data (Data/World/biomes.ini, merged by the packs : a pack adds its own) : what each one is (its
// climate, its relief, its vegetation, its villages, its wild chromis by its name in Data/World/spawns.txt) and the look it is drawn with,
// one of the drawn biomes (Biome : the tiles of the atlas, the blend of the corners). A biome of the data is a kind ; the base's are the
// drawn ones themselves, in their order (meadow, autumn, snow, desert : their kinds 0 .. 3, as Biome), so its worlds stay as they were.
// Plain C++ (the web worker too : the file sent with the data of the generator).
namespace worldgen {
	using Kind = std::uint8_t;
	constexpr int MaxKinds = 32;
	// The looks the tiles are drawn in : the drawn biomes (Biome, 0 .. 3 : the atlas), then the looks of the packs (4 .. : their painted
	// tiles, Resources/Worldgen/looks/<name>.png, a tile they do not paint drawn as their biome)
	using Look = int;
	constexpr int MaxLooks = 12;
	// The looks at a corner of the blocks : MixSteps shares of each
	using Corner = std::array<std::uint8_t, MaxLooks>;
	// The lands of the borders a biome may have a variant in (land= : the keys of the lands, World/Borders/Lands.h, then valley, beyond ; their
	// numbers borders::Land's) : at most this many
	constexpr int LandCount = borders::MaxLands + 2;
	// The name of a land (land=), its number (-1 : none)
	std::string LandName(int land);
	int LandNumber(const std::string& name);

	// The vegetation of a biome : how much forest, grove, lone trees, tall grass, boulders (NATURE)
	struct Nature {
		double forest = 0.5, grove = 0.6, lone = 0.02, tall = 0.6, boulder = 0.01;
	};

	struct BiomeKind {
		std::string name;
		// The drawn biome it is (its tiles, its wild chromis when it has none of its own, its lairs)
		Biome look = Biome::Meadow;
		// Its own look : the painted tiles of Resources/Worldgen/looks/<tiles>.png (tools/worldgen/look.sh) ; empty : its biome's
		std::string tiles;
		// The look its tiles are drawn in (Biomes::Parse : its biome, or one of the looks of the packs)
		Look drawn = 0;
		// Its look tinted (tint=<hue> <hue> : the yellow-greens of its painted tiles moved toward each hue, degrees) : drawn in two looks,
		// "drawn" and "drawnTo", each block between them by a slow noise of the world (TintShare) : a gradient, the same tiles
		std::optional<std::pair<double, double>> tint;
		Look drawnTo = -1;
		// Its place in the table of the climate : tried by "order", the smallest first (the file's order between equal ones) ; "climate" :
		// its temperature and humidity (their ranks, 0 .. 1) above (">") and at most ("<=") : t>0.78, h>0.55 t<=0.5 ; empty : any ; never
		int order = 100;
		bool never = false;
		double tAbove = -1.0, tAtMost = 2.0, hAbove = -1.0, hAtMost = 2.0;
		// Raises the land (dry deserts : 0.05)
		double lift = 0.0;
		// The levels of its zones, more (the desert : 2)
		double zone = 0.0;
		Nature nature;
		// Its tree (a tree of the atlas : round, pine, snowpine, cactus)
		std::string tree = "round";
		// Its villages : their roofs, the words of their names, the line of their signs ; barrels beside their houses ; the first village may
		// grow there (the start)
		std::vector<std::string> roofs{ "roofr" };
		std::vector<std::string> words{ "Village" };
		std::string line;
		bool barrels = false;
		bool start = false;
		// A variant in a land of the borders : of= the biome it replaces there (its keys copied, of= first), land= the land ; -1 : none. Never
		// in the table of the climate : the blocks of that biome in that land are of it (Infinite::setLands, the game's borders)
		int of = -1;
		int land = -1;
		// (land= names a land not in play, the lands of the packs differ : the variant is never met)
		bool landAway = false;
		// The buildings of its villages from the packs ([Structure <name>]) : buildings=<structure>:<weight>, house:<weight> (house : a house of
		// the game, its roof from roofs=) ; empty : houses only. center= : the centre of its villages (its room : a healing centre ; empty : the
		// game's)
		std::vector<std::pair<std::string, int>> buildings;
		std::string center;
		// The capital of a land (city=<name> : the script Data/World/cities/<name>.miniska plans it, City.h) : the village of its land nearest the middle of the land whose biome has
		// city= is that city ; empty : none
		std::string city;
		// Its villages (but the first) stepped towns (town=<name> : the script Data/World/cities/<name>.miniska plans each as a small city, City.h ;
		// a plan that fails : a village of village=) ; empty : none
		std::string town;
		// The plan of its villages : the script Data/World/villages/<village>.miniska (SCRIPTING.md "The villages")
		std::string village = "grown";
	};

	// A structure of a pack ([Structure <name>] in biomes.ini) : its drawing Resources/Worldgen/structures/<name>.png, 48 pixels a block,
	// size= w h blocks ; its first row over the player (a roof), the others walls ; door= the column of its door, on its last row (door=- : none,
	// a piece of a plaza of a city) ; room= the
	// templates of its room (Resources/Worldgen/rooms/<room>_<n>.txt), a house's by default, the centre's for a centre ; layer=ground : a ground
	// (1 high or more), drawn under the player, walked on everywhere
	struct Structure {
		std::string name;
		int w = 0, h = 0, door = -1;
		bool doorless = false;
		std::string room;
		// Its walls (solid= : the cells c r ; none : all of its rows but the first, the roof over the player)
		std::vector<std::pair<int, int>> solid;
		bool solidGiven = false;
		// A ground (layer=ground : a deck of planks, over the water too) : every row under the player, walked on, never water
		bool ground = false;
		bool wall(int c, int r) const {
			return !ground && r > 0 && (!solidGiven || std::find(solid.begin(), solid.end(), std::make_pair(c, r)) != solid.end());
		}
	};

	class Biomes {
	public:
		// From the text of a biomes.ini ; a mistake : std::runtime_error with its line
		static Biomes Parse(const std::string& text);

		int size() const { return static_cast<int>(m_kinds.size()); }
		const BiomeKind& operator[](Kind kind) const { return m_kinds[kind]; }
		// The kind of that name, -1 : none
		int find(const std::string& name) const;
		// The kind of a climate (the first of the table whose box holds it ; none : the first kind)
		Kind climate(double t, double h) const;
		// The kinds sorted by their names (the ties : the first by name)
		const std::vector<Kind>& byName() const { return m_byName; }
		// The looks of the packs (BiomeCount + i), each with the drawn biome of a tile it does not paint
		struct PackLook {
			std::string name;
			Biome like = Biome::Meadow;
			// The hue its yellow-greens are moved toward (tint= ; -1 : as painted)
			double hue = -1.0;
		};
		const std::vector<PackLook>& looks() const { return m_looks; }
		// The kind of a block of the kind "kind" in a land (LandNames ; -1 : out of the lands) : its variant there, else itself
		Kind variant(Kind kind, int land) const {
			return land < 0 || land >= LandCount || m_variants.empty() ? kind : static_cast<Kind>(m_variants[static_cast<std::size_t>(kind) * LandCount + static_cast<std::size_t>(land)]);
		}
		bool hasVariants() const { return !m_variants.empty(); }
		// The structures of the packs, by name
		const std::map<std::string, Structure>& structures() const { return m_structures; }

	private:
		std::map<std::string, Structure> m_structures;
		std::vector<PackLook> m_looks;
		std::vector<Kind> m_variants; // kind * LandCount + land -> kind (empty : no variant)
		std::vector<BiomeKind> m_kinds;
		std::vector<Kind> m_table;
		std::vector<Kind> m_byName;
	};

	// The biomes the generator uses : read once from the file (UseBiomes : its path ; ./Data/World/biomes.ini by default, through ska::Assets)
	void UseBiomes(const std::string& path);
	const Biomes& BiomeKinds();
	// A number that changes each time the biomes are read again (another pack) : what was made of the ones before is not of these
	int BiomeKindsGeneration();

	// The share of the second look of a tint (tint=) at a corner of the blocks : a slow noise of the world, 0 .. 1 (about 3 screens
	// from one end to the other ; the same in any window)
	double TintShare(int x, int y);
	// The painted tiles of a look moved toward a hue : its yellow-greens (the grass, its tufts, the fronds), faded at the ends of their
	// band ; the pale and grey colours (stone, sand, wood, water) as painted ; the colour key of the structures kept
	void TintImage(std::vector<std::uint8_t>& rgb, double hue);
}
