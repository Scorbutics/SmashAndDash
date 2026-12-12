#pragma once
#include "Dungeon/Places.h"
#include <map>
#include <set>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "Core/Point.h"
#include "World/Tileset.h"
#include "World/TilesetCorrespondanceMapper.h"
#include "World/LightMap.h"
#include "World/Streaming/ChunkStreamer.h"
#include <functional>
#include "Chunks/ChunkGrid.h"
#include "Chunks/Season.h"
#include "Chunks/Ring.h"
#include "Chunks/Journey.h"
#include "Generation/Infinite.h"
#include "Borders/Borders.h"
#include "Chunks/ChunkPrepareQueue.h"
#include "Sizes.h"

namespace ska {
	class DrawableContainer;
	namespace cp {
		class Space;
	}
}
class WorldImpl;
class ChunkEntities;
namespace chunks {
	class Generator;
}

// The chunks of the world loaded around the player : their images are prepared away from the game (a thread, a web
// worker), their map made from them (a step for its tileset, a step for the rest : one chunk at a time), with their
// walls, water edges, light and entities. The chunks far from the player leave.
class WorldStreamer : private ska::streaming::ChunkHost<chunks::Images> {
public:
	static constexpr unsigned int BlockSize = units::BlockPixels;

	WorldStreamer(WorldImpl& world, const ska::TilesetCorrespondanceMapper& mapper, ChunkEntities& entities);
	~WorldStreamer();

	// The world of a map (its outdoors, or this room alone), its chunks around a block of this map loaded at once ; the
	// block in the world is given. The chunks of the world before are left first (leave)
	ska::Point<int> enter(const std::string& map, ska::Point<int> localBlock, ska::cp::Space& space);
	// Before entering a map at a block of it : its chunks of the infinite world there, written (true). Else they are asked to
	// the world worker (the web), ahead of the others : asked again at each step until they are, the game going on ; entering
	// at once would write them in the page, frozen for seconds
	bool prepare(const std::string& map, ska::Point<int> localBlock);
	// All the chunks leave (their entities kept)
	void leave();
	// A step : the chunks to come around the player (its block in the world), the ones to leave
	void update(ska::Point<int> block);
	// A world was entered
	bool outdoors() const { return m_grid.single.empty(); }
	bool entered() const { return m_space != nullptr; }

	const chunks::Grid& grid() const { return m_grid; }
	// The map (the chunk) of a block of the world
	std::string mapAt(ska::Point<int> block) const { return m_grid.name(m_grid.at(block.x, block.y)); }
	// The block of the world of the first block of a map ; (0, 0) for a map of another world
	ska::Point<int> originOf(const std::string& map) const;
	// The tileset of the chunk of a block, the one of the player when it is not there
	const ska::Tileset& tilesetAt(ska::Point<int> block) const;
	// The season of the region of a block (the infinite world : Chunks/Season.h) ; none elsewhere. The one chosen for a region
	// ("chosen" : its x, y ; none : its own) is asked once, until the world is entered again
	std::optional<chunks::Season> seasonAt(ska::Point<int> block) const;
	void setChosenSeasons(std::function<std::optional<chunks::Season>(int, int)> chosen) { m_chosenSeason = std::move(chosen); }
	// The season painted on the stones of a crossing of the borders (by its index : 0 none, 1 + the season ; the variable passage_<k>)
	void setCrossingSeasons(std::function<int(int)> painted) { m_crossingSeason = std::move(painted); }
	// A crossing lets the player through : the season painted on its stones is one it needs, and it needs only one (the others : later)
	bool crossingOpen(int k) const;
	// The variables of the game (the Etudes : etude_<k>, its lever ; etude_<k>_fini, done : Levels/etude.miniska)
	void setVariables(std::function<int(const std::string&)> variable) { m_variable = std::move(variable); }
	// The level of the zone of a block (its chunk, the infinite world), 0 : none
	int zoneAt(ska::Point<int> block) const;
	// The infinite world : from a block to the middle of the nearest region where a boss guards its lair (worldgen
	// BossRegionOf), in blocks ; none in another world
	std::optional<ska::Point<int>> nearestBoss(ska::Point<int> block) const;
	// The world is infinite
	bool infinite() const { return m_seed.has_value(); }
	// The middle of the nearest chunk to a block that has an envoy of a faction (Levels/faction.miniska outpost), within 40 chunks, a block of
	// the world (the door of the first healing centre in the chunk of the start) : not out at sea, not one done (finished : its chunk's name) ;
	// none in another world
	struct Envoy {
		ska::Point<int> middle;
		chunks::Coordinates chunk;
	};
	std::optional<Envoy> nearestEnvoy(ska::Point<int> block, const std::function<bool(const std::string&)>& finished);
	// The chunks with an envoy whose blocks meet a box of blocks (left, top, right, bottom included) : their names
	std::vector<std::string> envoysIn(int left, int top, int right, int bottom);
	// The biome of a block (worldgen::Biome ; 2 : the snows of a peak ; 4 : the open sea) ; -1 : not an infinite world, or indoors
	int biomeAt(ska::Point<int> block);
	// The drawn biome of a block (its kind in its land, worldgen::Biomes::variant ; the look : 0 meadow .. 3 desert)
	int lookAt(int x, int y);
	// What a block is on the carnet de route (Chunks/Journey : its biome, the sea, the shallow water), whatever chunk the player is in
	chunks::MapGround groundAt(int x, int y);
	// The plan of the infinite world ; none indoors, in another world
	// The bare paper (World/Borders), as PaperLook draws it in the alpha of the world : a block is not paper (0), its edge goes through
	// it (1 : a value each of its PaperParts x PaperParts parts), all paper (2), a crossing with no season, faded (3 : PaperFaded) ; the alpha of a part : 255 not paper, from 0 at the edge
	// to PaperAlpha PaperFar blocks in ; its chunk not there yet (4 : still being written, drawn as bare paper)
	static constexpr int PaperParts = 4;
	static constexpr double PaperAlpha = 76.;
	static constexpr double PaperFar = 6.;
	static constexpr int PaperFaded = 110;
	struct ChunkPaper {
		std::vector<std::uint8_t> kind;
		std::vector<std::uint8_t> alpha;
	};
	int paperKind(int x, int y) const;
	// May the trainer stand on this block of the world : the paper of the borders (and of a crossing still closed) is a wall
	// (chunks::Blank), none once the borders are drawn on (bords_dessines). The one question every way of moving answers (WorldState
	// keepStanding : put back where it stood)
	bool standable(int x, int y) const;
	// The blank hole a block of the world is in (World/Dungeon/Places hole : HoleRadius around its middle), not cleared yet (the variable
	// tache_<x>_<y>) : its middle ; none
	std::optional<worldgen::Block> holeAt(int x, int y) const;
	// The chunk of this block of the world is there (the web : one still being written is not waited for in the page ; the
	// trainer stays out of it : WorldState keepStanding)
	bool present(int x, int y) const;
	int paperAlpha(int x, int y, int i, int j) const;
	// The block in front of the door of the workshop of the start village (the way home : Levels/home.miniska) ; none : no infinite world
	std::optional<ska::Point<int>> home() const;
	const borders::Borders* borders() const { return m_seed && m_grid.single.empty() ? m_borders.get() : nullptr; }
	// The land whose peak the block is on (its region : Places::peaks), -1 : none
	int peakAt(int x, int y) const;
	// What the feet are on under the eternal snow of a peak (the massif) : 0 the ground as anywhere, 1 its ice (its water, frozen all year ;
	// not an open pool) : the trainer slides, 2 a snowdrift (patches of its open snowy ground) : the walk is slow
	enum Footing { Ground = 0, Ice = 1, Drift = 2, Crevasse = 3 };
	// A crevasse of a massif of the Beyond (footingAt 3 : the snow gives way, the trainer falls into its ice cave) : a block alone in some
	// cells of 9 x 9 of its open snowy ground, in the region of its summit (its cave is written with it) ; its cave's id, empty : none
	bool crevasseAt(int x, int y);
	std::string caveOf(int x, int y) const;
	static constexpr int CrevasseSheet = 1073;
	static constexpr int DriftSheet = 1072;
	int footingAt(int x, int y);
	// (Its open pools, patches of 6 blocks one in six ; its drifts, heaps of a smooth noise, about a tenth of its open snowy ground)
	bool openPool(int x, int y) const;
	bool driftPatch(int x, int y) const;
	// The ring of a peak and its stream (Places::rings, SCRIPTING.md "The peaks") : none, its band (a wall), the arc opened (walked on : the
	// arc its stream opens while its spring's region is in the season of the stream), the stream running (then), its bed dry ; its pit at the
	// summit (Places::PitAt) : its middle, its rim ; the ring there (none : nullptr)
	chunks::RingKind ringAt(int x, int y, const dungeon::Places::Ring** ring = nullptr) const;
	// A stair of a peak : iced, a wall (only climbs lead up : the dabs count ; <world>/peak_<rx>_<ry>.txt, written by the generator)
	bool icedStair(int x, int y) const;
	worldgen::Infinite* plan() const { return m_seed && m_grid.single.empty() ? m_heights.get() : nullptr; }
	std::int64_t seed() const { return m_seed.value_or(0); }
	// The chunks come since the last call (outdoors, in an infinite world) : their maps, their blocks in the world, their season,
	// a number of their own (0 .. 9999)
	struct Arrived {
		std::string name;
		ska::Rectangle blocks;
		chunks::Season season;
		int roll;
		// The door of the first healing centre, in its chunk
		std::optional<ska::Point<int>> door;
		// The door of the workshop of the start (Levels/start.miniska), in the chunk of the block in front of it
		std::optional<ska::Point<int>> atelier;
	};
	std::vector<Arrived> takeArrived();
	// The rooms loaded since the last call (w_room_<door x>_<door y>) and their kind, by their events : "atelier" (the workshop of the
	// start), "center" (its healing, nurse), "rest" (its beds), "house" (its door only) ; their people : Levels/people.miniska
	std::vector<std::pair<std::string, std::string>> takeRooms();
	// The chunks loaded : their maps and their blocks in the world
	std::vector<std::pair<std::string, ska::Rectangle>> loaded() const;
	// The chunks loaded whose events of the loading have not run yet (ChunkEntities::save : not known in the save)
	std::vector<std::string> unmade() const;

	void updateAnimations();
	void graphicUpdate(const ska::Rectangle& camera, ska::DrawableContainer& drawables);

private:
	struct Chunk {
		std::string name;
		ska::TilesetPtr tileset;
		ska::LightMap light;
		std::vector<std::size_t> walls;
		std::vector<std::size_t> water;
		ChunkPaper paper;
	};

	const ChunkPaper* paperOf(int x, int y) const;
	// Kept once found (a chunk's map is read to know its chipset)
	const chunks::Paths& pathsOf(chunks::Coordinates c);
	ska::Rectangle blocksOf(chunks::Coordinates c) const;
	// A chunk with its tileset, its map not on the world yet
	struct Staged {
		chunks::Coordinates at;
		std::unique_ptr<Chunk> chunk;
		chunks::Images images;
	};

	// A chunk being staged, a part a step : its borders (0), its seasons (1), then its textures
	struct Staging {
		chunks::Coordinates at;
		chunks::Images images;
		// (The chipset as read, when it was repainted ahead)
		worldgen::RgbImage asRead;
		ChunkPaper paper;
		std::pair<int, int> drawn{ -1, -1 };
		// (Copies : the seasons of the chunk are asked for again at each staging, seasonsOf)
		std::vector<std::pair<chunks::ChunkSeasons::Over, worldgen::RgbImage>> over;
		int part = 0;
	};
	Staging stageBegin(chunks::Coordinates c, chunks::Images images);
	void stageBorders(Staging& staging);
	// The steps of stageBorders
	struct Crossed {
		int flooded = 0;
		int bed = 0;
		int obstacles = 0;
	};
	int blankPaper(chunks::Images& images, chunks::Coordinates c, const borders::Borders& edges);
	Crossed dressCrossings(chunks::Images& images, chunks::Coordinates c, const borders::Borders& edges);
	ChunkPaper paperMask(chunks::Coordinates c, const borders::Borders& edges, bool& any);
	void stageSeasons(Staging& staging);
	Staged stageTextures(Staging& staging);
	// A chunk put on the map, in two parts : its tileset (all its parts at once, a part a step), then the rest
	class Parts;
	void commit(Staged staged);
	// The streaming of the engine (ska::streaming::ChunkStreamer) asks
	void request(std::uint64_t id, chunks::Coordinates c) override;
	std::optional<std::pair<std::uint64_t, chunks::Images>> prepared() override;
	chunks::Images read(chunks::Coordinates c) override;
	std::unique_ptr<ska::streaming::ChunkStaging> stage(chunks::Coordinates c, chunks::Images images) override;
	void unload(chunks::Coordinates c) override;
	ska::streaming::ChunkGeneration* generation() override;
	void order(std::vector<chunks::Coordinates>::iterator first, std::vector<chunks::Coordinates>::iterator last) override;
	void writtenAtOnce(chunks::Coordinates c, std::chrono::milliseconds time) override;
	// An infinite world : its chunks written as the player comes near them
	void openGenerator();
	bool generating() const { return m_generator != nullptr && m_grid.single.empty(); }
	void buildWalls(chunks::Coordinates c, Chunk& chunk);
	// The outline of the water of a chunk (the player surfs in it : touching it starts or stops surfing), on the edges
	// between water and ground, the ones with the chunks around too : made again when they come or leave
	void buildWater(chunks::Coordinates c);
	void buildWaterAround(chunks::Coordinates c);
	bool water(int x, int y) const;
	void settings(ska::Point<int> block);

	WorldImpl& m_world;
	const ska::TilesetCorrespondanceMapper& m_mapper;
	ChunkEntities& m_entities;
	ska::cp::Space* m_space = nullptr;

	chunks::Grid m_grid{ 1, 1, 1, 1, {} };
	std::map<chunks::Coordinates, std::unique_ptr<Chunk>> m_chunks;
	std::unique_ptr<chunks::PrepareQueue> m_queue;
	// Which chunks come and leave, when (after m_grid)
	ska::streaming::ChunkStreamer<chunks::Images> m_streaming;
	// The files of the chunks of this world
	std::map<chunks::Coordinates, chunks::Paths> m_paths;
	std::map<chunks::Coordinates, int> m_zones;
	std::optional<chunks::Coordinates> m_current;
	std::unique_ptr<chunks::Generator> m_generator;
	std::optional<std::int64_t> m_seed;
	// The seasons of the regions, known
	chunks::Season regionSeason(int rx, int ry) const;
	// The way of the ford "ford" of the moat of a land open at a block (a kind of moat : its region in the season of that ford)
	bool moatOpen(int x, int y, borders::Land land, int ford) const;
	std::optional<chunks::ChunkSeasons> seasonsOf(chunks::Coordinates c) const;
	std::array<chunks::Season, 9> seasonsAround(int rx, int ry) const;
	// The seasons of a point of the valley of the start (chunks::ValleyMix) ; none : out of it, or in a region whose season was chosen
	std::optional<chunks::SeasonMix> valleyMix(double x, double y) const;
	std::function<std::optional<chunks::Season>(int, int)> m_chosenSeason;
	std::function<int(int)> m_crossingSeason;
	std::function<int(const std::string&)> m_variable;
	// An Etude (a crossing between two lands : borders::EtudeOf) : its blocks as the chunk comes, by its stones, its lever, done
	void stageEtude(chunks::Images& images, chunks::Coordinates c, int k);
	// The frozen lake (World/Dungeon/Places lake) : the mouth of its cave on its islet ; its water too thin an ice to walk on in winter
	void stageLake(chunks::Images& images, chunks::Coordinates c);
	// The rings of the peaks on the chunk : what stood there taken away, their bands, streams and pits drawn
	void stageRing(chunks::Images& images, chunks::Coordinates c);
	// The drawings of the obstacles of the crossings (a sheet of Sprites/Charsets : its first frame as a cell of the chipsets)
	std::map<int, worldgen::RgbImage> m_obstacles;
	const worldgen::RgbImage& obstacleDrawing(int sheet);
	// The cells of the Etudes (Resources/Etude, of the base or of a pack : the cells its Etudes name)
	std::map<std::string, worldgen::RgbImage> m_etudeDrawings;
	const worldgen::RgbImage& etudeDrawing(const std::string& name);
	// (A drawing by its path, from the root of the game : "Resources/...png")
	const worldgen::RgbImage& drawing(const std::string& path);
	// The water cells of a chipset (its first 6 columns, 8 rows) : a chunk with no water of its own has none drawn ; a crossing, a dam
	// flooding it copies them there (Resources/Chipsets/water.png)
	worldgen::RgbImage m_water;
	void ensureWater(chunks::Images& images);
	mutable std::map<std::pair<int, int>, chunks::Season> m_seasons;
	std::pair<int, int> m_startRegion{ 0, 0 };
	chunks::Coordinates m_startChunk{ -1, -1 };
	// The door of its healing centre (an envoy stands beside it)
	ska::Point<int> m_startDoor{ -1, -1 };
	ska::Point<int> m_atelier{ -1, -1 };
	// The moats of the regions asked, their middle (their file in the world)
	std::map<std::pair<int, int>, std::optional<ska::Point<int>>> m_moats;
	std::string m_atelierMap;
	// The heights of the infinite world (the water a summer dries), the colours of the cells ; the chunks come since takeArrived
	std::unique_ptr<worldgen::Infinite> m_heights;
	// The plan of the carnet de route of a game loaded in a room (groundAt), before m_heights
	std::unique_ptr<worldgen::Infinite> m_journeyPlan;
	// The borders of the painted world (none : a world before them, a room)
	std::unique_ptr<borders::Borders> m_borders;
	// Which regions have a dungeon (World/Dungeon/Places) : the moat of a cave
	dungeon::Places m_places;
	mutable std::map<std::pair<int, int>, std::set<std::pair<int, int>>> m_icedStairs;
	worldgen::RgbImage m_corr;
	std::vector<chunks::Coordinates> m_arrived;
	std::vector<std::pair<std::string, std::string>> m_rooms;
	chunks::Depth depthAt(int x, int y);
	// The number of a chunk (0 .. 9999)
	int rollOf(chunks::Coordinates c) const;
	// An envoy stands in a chunk (its roll, not out at sea)
	bool envoyIn(chunks::Coordinates c);
};
