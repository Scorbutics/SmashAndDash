#pragma once
#include <array>
#include <cstdint>
#include <map>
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

	// A village grown like the villages of Minecraft : roads from a plaza, buildings along them
	struct Village {
		Village(int cx, int cy, Rng& rng, const std::vector<std::string>& roofs, int housesMin, int housesMax,
			const std::vector<std::pair<std::string, int>>& structures = {}, const std::string& center = "");
		// The buildings as the Python generator prints them (repr of its list of tuples)
		std::string buildingsRepr() const;

		Block center;
		Blocks road, footprint, flowers, yard, pond, pondRing, cells;
		std::vector<Building> buildings;
		// Its kind of biome (Data/World/biomes.ini)
		Kind biome = 0;
		std::string name; // UTF-8
	};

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
