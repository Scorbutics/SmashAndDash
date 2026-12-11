#pragma once
#include <array>
#include <functional>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>
#include "Biomes.h"
#include "Climate.h"

// The villages of a generated world, the distance to them, the biome weights of each block and the mixes of the corners
// (the C++ port of tools/worldgen : Rng, Village, World.village_site, plan_villages, distance_to, biome_field).
namespace worldgen {
	using Block = std::pair<int, int>;
	using Blocks = std::set<Block>;

	constexpr int VillageSpacing = 90;
	constexpr int MixSteps = 6;

	// A seeded random sequence (the same plan for the same seed)
	class Rng {
	public:
		explicit Rng(std::int64_t seed) : m_seed(seed) {}
		double random();
		int randint(int a, int b);
		// An index in a list of "count" items
		std::size_t choice(std::size_t count);
		std::int64_t seed() const { return m_seed; }
	private:
		std::int64_t m_seed;
		std::int64_t m_n = 0;
	};

	// The villages of a biome : their roofs, the words of their names, the line of their signs (UTF-8)
	struct VillageStyle {
		std::vector<std::string> roofs;
		std::vector<std::string> words;
		std::string line;
		// The structures of the packs in its villages (BiomeKind buildings, center)
		std::vector<std::pair<std::string, int>> buildings;
		std::string center;
	};
	// The style of the villages of a kind of biome (Data/World/biomes.ini)
	VillageStyle StyleOf(Kind kind);
	// The name of a village : a form of NAME_FORMS (0 .. 3) and a word
	std::string NameForm(std::size_t form, const std::string& word);

	struct Building {
		std::string kind;   // "center", "house"
		std::string roof;   // "" for none (the centre)
		int x0, y0, w, h, door, doorRow;
		// A structure of a pack (its stamp ; "" : the game's) and the templates of its room ("" : its kind's)
		std::string structure = "";
		std::string room = "";
	};

	// A village : its plaza and its roads, its buildings along them, its gardens, its yards, its pond. Its plan is a script's
	// (Data/World/villages/<name>.miniska, biomes.ini village= : SCRIPTING.md "The villages"), drawn with the verbs of "bind:world.village"
	struct Village {
		Village() = default;
		// A bare village (no script to plan it, or its plan failed) : its plaza only
		Village(int cx, int cy);
		// A city (City.h) : its blocks, its walks, its buildings ; its center the gate the roads come to
		explicit Village(std::shared_ptr<const CityPlan> plan);
		// The buildings as the Python generator prints them (repr of its list of tuples)
		std::string buildingsRepr() const;

		Block center;
		Blocks road, footprint, flowers, yard, pond, pondRing, cells;
		// Its decks (on the water too) : not levelled, not in its cells (the sea under them stays the sea)
		Blocks deck;
		// The paving of some of its roads (a paving of the cities : its tiles by corners, ancient, mosaic, slab, cobble, pebble) ; the others the
		// biome's
		std::map<Block, std::string> paving;
		std::vector<Building> buildings;
		// The pieces among them (a [Structure <name>] without a door : a rack, a stall), their top left
		struct Piece {
			std::string structure;
			int x0 = 0, y0 = 0;
		};
		std::vector<Piece> pieces;
		// Dressed by the game (the base's : a fountain, lamps, benches, mailboxes, a garden, a well, trees ; World::decorate) ; else its pieces only
		bool dressed = true;
		// Its kind of biome (Data/World/biomes.ini) ; the script that planned it (its biome's village=)
		Kind biome = 0;
		std::string script;
		std::string name; // UTF-8
		// A city : its plan (null : a village)
		std::shared_ptr<const CityPlan> city;
	};

	// What a village is told : its script (biomes.ini village=), its site (its middle), the seed of its cell, the first village of the world
	// (the start : more houses), its kind of biome (its roofs, its structures), its land
	struct VillageSite {
		std::string script;
		int x = 0, y = 0;
		std::int64_t seed = 0;
		bool first = false;
		Kind biome = 0;
		std::string land;
		// The seed of the world, and its ground there (Village.ground : "deep", "water", "sand", "land" ; before the villages, without the
		// moats of the borders : a pure function of the world's seed and the block ; none : land)
		std::int64_t world = 0;
		std::function<std::string(int, int)> ground;
	};
	// Who plans the villages : the plan of the script, nullopt when it fails (its fault in "error") ; a pure function of the site
	using VillagePlanner = std::function<std::optional<Village>(const VillageSite& site, std::string& error)>;
	void SetVillagePlanner(VillagePlanner planner);
	// The plan of a village (a bare village : no planner, or its plan failed : told once in VillageErrors)
	Village PlanVillage(const VillageSite& site);
	// Where a village stands, by its script : site(x, y, land) of Data/World/villages/<name>.miniska scores a block of its cell (0 .. 1000 ; -1 :
	// never there ; Village.ground around it) ; nullopt : the script has no site (the game's choice : the widest biome, the flattest ground)
	using VillageSiter = std::function<std::optional<int>(const VillageSite& site, std::string& error)>;
	void SetVillageSiter(VillageSiter siter);
	std::optional<int> SiteVillage(const VillageSite& site);
	std::vector<std::string> VillageErrors();
	// The script of the villages of a name
	std::string VillageScript(const std::string& name);

	// The house of the village that is the workshop of the start (the game : the first village), the nearest to its healing centre :
	// the block of its door ; the centre of the village without a house
	Block AtelierDoor(const Village& village);

	// The distance (blocks, 4 neighbours) to the nearest of the cells, up to limit
	std::map<Block, int> DistanceTo(const Blocks& cells, int limit);

	class RegionBuilder;
	class TileRoom;

	// The plan of a world before its terrain : its climate, its villages, the biomes of its blocks blended (a region of
	// the infinite world : the plan of a window of its blocks, RegionBuilder, no climate)
	class WorldPlan {
	public:
		WorldPlan(std::int64_t seed, int chunksX, int chunksY);

		std::int64_t seed() const { return m_seed; }
		const Climate& climate() const { return *m_climate; }
		// The kind of biome of a chunk (the one most of its blocks have), its look
		Kind chunkKind(int cx, int cy) const;
		Biome chunkBiome(int cx, int cy) const { return BiomeKinds()[chunkKind(cx, cy)].look; }
		// A chunk mostly sea (the infinite world) : the wild chromis of the ocean
		bool seaChunk(int cx, int cy) const { return m_seaChunks.count({ cx, cy }) > 0; }
		// The level of the zone of a chunk (the infinite world), 0 : none (the levels of the spawns of its biome)
		int zoneLevel(int cx, int cy) const {
			const auto found = m_zones.find({ cx, cy });
			return found == m_zones.end() ? 0 : found->second;
		}
		Block town() const { return m_town; }
		// The highest level of its terrain (a region of the infinite world with peaks : more, Infinite::PeakRise)
		int maxLevel() const { return m_maxLevel; }
		const std::vector<Village>& villages() const { return m_villages; }
		const std::map<Block, int>& nearVillage() const { return m_nearVillage; }
		// The weight of a kind of biome on a block (0 .. 1)
		double weight(int x, int y, Kind kind) const { return m_weights[index(x, y) * m_kinds + static_cast<std::size_t>(kind)]; }
		std::size_t kinds() const { return m_kinds; }
		// The mix of the biomes at a corner of the blocks (i, j : 0 .. width, 0 .. height) : MixSteps shares
		const Corner& corner(int i, int j) const { return m_corners[static_cast<std::size_t>(j - m_y0) * static_cast<std::size_t>(m_width + 1) + static_cast<std::size_t>(i - m_x0)]; }

	private:
		int m_maxLevel = 4;
		friend class RegionBuilder;
		friend class TileRoom;
		explicit WorldPlan(std::int64_t seed) : m_seed(seed) {}
		std::size_t index(int x, int y) const { return static_cast<std::size_t>(y - m_y0) * static_cast<std::size_t>(m_width) + static_cast<std::size_t>(x - m_x0); }
		Block villageSite() const;
		void planVillages();
		void biomeField();

		std::int64_t m_seed;
		std::optional<Climate> m_climate;
		// The blocks of the weights and the corners
		int m_x0 = 0, m_y0 = 0, m_width = 0, m_height = 0;
		std::map<std::pair<int, int>, Kind> m_chunkBiomes;
		std::set<std::pair<int, int>> m_seaChunks;
		std::map<std::pair<int, int>, int> m_zones;
		Block m_town;
		std::vector<Village> m_villages;
		std::map<Block, int> m_nearVillage;
		std::map<Block, Kind> m_villageBiome;
		// The weights of the kinds of biomes, m_kinds a block
		std::size_t m_kinds = BiomeCount;
		std::vector<double> m_weights;
		std::vector<Corner> m_corners;
	};
}
