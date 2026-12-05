#include <algorithm>
#include <cmath>
#include <chrono>
#include <filesystem>
#include <fstream>
#include "Game/__internalConfig/LoggerConfig.h"
#include "WorldStreamer.h"
#include "Core/Dev/Profiler.h"
#include "Dungeon/Moat.h"
#include "Chunks/Blank.h"
#include "WorldImpl.h"
#include "ChunkEntities.h"
#include "WorldLoader.h"
#include "../Data/SavePaths.h"
#include "../../Utils/IDs.h"
#include "Base/IO/Readers/IniReader.h"
#include "Core/Exceptions/CorruptedFileException.h"
#include "Core/Exceptions/ExceptionTrigger.h"
#include "Core/Utils/TimeUtils.h"
#include "Core/Draw/DrawableContainer.h"
#include "Graphic/Texture.h"
#include "Graphic/SDLSurface.h"
#include "World/TilesetLoaderImage.h"
#include "World/TilesetEventLoaderText.h"
#include "World/TileWorldPhysics.h"
#include "Physic/Space.h"
#include "Chunks/ChunkGenerator.h"
#include "Generation/InfiniteFiles.h"
#include "Generation/Region.h"
#include "Generation/Noise.h"

namespace {
	// Chunks being prepared at once
	constexpr auto PendingMax = 2;
	// An infinite world : its chunks written ahead of the player, within this many blocks (on a thread ; else only the
	// ones to load)
	constexpr auto GenerateRadius = chunks::LoadRadius + 60;

	ska::SDLSurface Surface(const worldgen::RgbImage& image, const ska::Color* key = nullptr) {
		auto surface = ska::SDLSurface{};
		if (image.width > 0 && image.height > 0) {
			surface.loadFromRgb(image.rgb.data(), image.width, image.height, key);
		}
		return surface;
	}

	// The size (blocks) of a map : of its ground layer
	ska::Point<int> MapSize(const std::string& name) {
		auto file = std::ifstream{ MapDirectory(name) + "/" + name + ".bmp", std::ios::binary };
		unsigned char header[26] = {};
		if (!file.read(reinterpret_cast<char*>(header), sizeof(header))) {
			ska::ExceptionTrigger<ska::CorruptedFileException>("No map " + name + " in " + WorldDirectory());
		}
		const auto number = [&header](int at) {
			return static_cast<int>(header[at] | (header[at + 1] << 8) | (header[at + 2] << 16) | (static_cast<unsigned int>(header[at + 3]) << 24));
		};
		const auto height = number(22);
		return { number(18), height < 0 ? -height : height };
	}

	bool IsMap(const std::string& name) {
		return std::ifstream{ MapIni(name) }.good();
	}

	// A region after the other, in the order they come first : the writer keeps only a few regions built, going from one to
	// another and back builds them again
	void ByRegion(const std::vector<chunks::Coordinates>::iterator first, const std::vector<chunks::Coordinates>::iterator last) {
		const auto regionOf = [](const chunks::Coordinates& c) { return std::make_pair(c.x / worldgen::RegionChunks, c.y / worldgen::RegionChunks); };
		auto order = std::map<std::pair<int, int>, std::size_t>{};
		for (auto it = first; it != last; ++it) {
			order.emplace(regionOf(*it), order.size());
		}
		std::stable_sort(first, last, [&](const auto& a, const auto& b) { return order.at(regionOf(a)) < order.at(regionOf(b)); });
	}

	chunks::Grid GridOf(const std::string& map) {
		const auto chunk = chunks::Parse(map);
		// The outdoors of an infinite world : WorldChunks x WorldChunks chunks, written as the player comes near them
		if (chunk && worldgen::InfiniteSeed(WorldDirectory())) {
			return chunks::Grid{ worldgen::WorldChunks, worldgen::WorldChunks, worldgen::Chunk, worldgen::Chunk, {} };
		}
		const auto size = MapSize(map);
		auto grid = chunks::Grid{ 1, 1, size.x, size.y, {} };
		if (!chunk) {
			grid.single = map;
			return grid;
		}
		// The outdoors : the chunks there are
		grid.width = chunk->x + 1;
		grid.height = chunk->y + 1;
		while (IsMap("w_" + std::to_string(grid.width) + "_0")) {
			grid.width++;
		}
		while (IsMap("w_0_" + std::to_string(grid.height))) {
			grid.height++;
		}
		return grid;
	}
}

WorldStreamer::WorldStreamer(WorldImpl& world, const ska::TilesetCorrespondanceMapper& mapper, ChunkEntities& entities) :
	m_world(world),
	m_mapper(mapper),
	m_entities(entities),
	// The fixed step runs (tools/sad-run --fixed-step) : the same chunks at the same steps every time
	m_queue(chunks::MakePrepareQueue(ska::TimeUtils::fixedStep())) {
}

WorldStreamer::~WorldStreamer() = default;

const chunks::Paths& WorldStreamer::pathsOf(const chunks::Coordinates c) {
	if (const auto found = m_paths.find(c); found != m_paths.end()) {
		return found->second;
	}
	const auto name = m_grid.name(c);
	const auto ini = ska::IniReader{ MapIni(name) };
	const auto chipset = TilesetName(ini.get<std::string>("Chipset file"));
	// The level of its zone (the infinite world)
	if (ini.exists("Zone level")) {
		m_zones[c] = ini.get<int>("Zone level");
	}
	return m_paths.emplace(c, chunks::PathsOf(MapDirectory(name), name, chipset + ".png")).first->second;
}

int WorldStreamer::zoneAt(const ska::Point<int> block) const {
	if (!m_grid.single.empty()) {
		return 0;
	}
	const auto found = m_zones.find(m_grid.at(block.x, block.y));
	return found == m_zones.end() ? 0 : found->second;
}

std::optional<ska::Point<int>> WorldStreamer::nearestBoss(const ska::Point<int> block) const {
	if (!m_seed || !m_grid.single.empty()) {
		return std::nullopt;
	}
	// The boss regions of the squares of regions around (one a square : the nearest is in one of them)
	const auto region = worldgen::RegionOf(block.x, block.y);
	const auto sx = worldgen::FloorDiv(region.first, worldgen::LairBoss);
	const auto sy = worldgen::FloorDiv(region.second, worldgen::LairBoss);
	auto best = std::optional<ska::Point<int>>{};
	auto bestDistance = 0LL;
	for (auto y = sy - 2; y <= sy + 2; y++) {
		for (auto x = sx - 2; x <= sx + 2; x++) {
			const auto boss = worldgen::BossRegionOf(x, y, *m_seed);
			const auto to = ska::Point<int>{ boss.first * worldgen::Region + worldgen::Region / 2 - block.x, boss.second * worldgen::Region + worldgen::Region / 2 - block.y };
			const auto distance = static_cast<long long>(to.x) * to.x + static_cast<long long>(to.y) * to.y;
			if (!best || distance < bestDistance) {
				best = to;
				bestDistance = distance;
			}
		}
	}
	return best;
}

chunks::Season WorldStreamer::regionSeason(const int rx, const int ry) const {
	const auto found = m_seasons.find({ rx, ry });
	if (found != m_seasons.end()) {
		return found->second;
	}
	const auto chosen = m_chosenSeason ? m_chosenSeason(rx, ry) : std::nullopt;
	auto natural = chunks::NaturalSeason(rx, ry, *m_seed, m_startRegion.first, m_startRegion.second);
	// (The frozen lake : the winter, until a season is painted on its stone)
	if (m_places.lakeRegion() == std::make_pair(rx, ry)) {
		natural = chunks::Season::Winter;
	}
	// (The region of a cave : its moat is water until a season is chosen there)
	if (m_heights != nullptr && (natural == chunks::Season::Summer || natural == chunks::Season::Winter) && dungeon::CaveRegion(*m_heights, m_places, rx, ry)) {
		natural = natural == chunks::Season::Summer ? chunks::Season::Spring : chunks::Season::Autumn;
	}
	// (A peak : the winter, always, whatever is chosen there : Places::peaks)
	if (m_heights != nullptr && m_places.peakAt(*m_heights, rx, ry) >= 0) {
		return m_seasons[{ rx, ry }] = chunks::Season::Winter;
	}
	return m_seasons[{ rx, ry }] = chosen.value_or(natural);
}

bool WorldStreamer::icedStair(const int x, const int y) const {
	if (peakAt(x, y) < 0) {
		return false;
	}
	const auto region = worldgen::RegionOf(x, y);
	auto found = m_icedStairs.find({ region.first, region.second });
	if (found == m_icedStairs.end()) {
		auto in = std::ifstream{ WorldDirectory() + "peak_" + std::to_string(region.first) + "_" + std::to_string(region.second) + ".txt" };
		if (!in) {
			return false;
		}
		auto stairs = std::set<std::pair<int, int>>{};
		for (auto sx = 0, sy = 0; in >> sx >> sy;) {
			stairs.emplace(sx, sy);
		}
		found = m_icedStairs.emplace(std::make_pair(region.first, region.second), std::move(stairs)).first;
	}
	return found->second.count({ x, y }) > 0;
}

int WorldStreamer::peakAt(const int x, const int y) const {
	if (m_heights == nullptr) {
		return -1;
	}
	const auto region = worldgen::RegionOf(x, y);
	const auto land = m_places.peakAt(*m_heights, region.first, region.second);
	if (land < 0) {
		return -1;
	}
	// The mountain only : where its rings rise around its summit (Infinite::peakRise ; its region is in winter all of it, regionSeason, but
	// its ice, its cold and its climbs are on the mountain : a region is 320 blocks wide, walked without a refill nor a stair it was a trap)
	const auto peak = m_places.peakOf(*m_heights, region.first, region.second);
	if (!peak) {
		return -1;
	}
	const auto d = std::hypot(static_cast<double>(x - peak->at.first), static_cast<double>(y - peak->at.second));
	return d < static_cast<double>(peak->rise * peak->ring) ? land : -1;
}

std::array<chunks::Season, 9> WorldStreamer::seasonsAround(const int rx, const int ry) const {
	auto around = std::array<chunks::Season, 9>{};
	for (auto j = 0; j < 3; j++) {
		for (auto i = 0; i < 3; i++) {
			around[static_cast<std::size_t>(j * 3 + i)] = regionSeason(rx + i - 1, ry + j - 1);
		}
	}
	return around;
}

std::optional<chunks::SeasonMix> WorldStreamer::valleyMix(const double x, const double y) const {
	if (!m_seed || m_borders == nullptr || !m_borders->insideValley(x, y)) {
		return std::nullopt;
	}
	const auto region = worldgen::RegionOf(static_cast<int>(std::floor(x)), static_cast<int>(std::floor(y)));
	if (m_chosenSeason && m_chosenSeason(region.first, region.second)) {
		return std::nullopt;
	}
	const auto& start = m_borders->plan().start;
	return chunks::ValleyMix(start.first, start.second, *m_seed, x, y);
}

std::optional<chunks::ChunkSeasons> WorldStreamer::seasonsOf(const chunks::Coordinates c) const {
	if (!m_seed || !m_grid.single.empty()) {
		return std::nullopt;
	}
	const auto around = seasonsAround(worldgen::FloorDiv(c.x, worldgen::RegionChunks), worldgen::FloorDiv(c.y, worldgen::RegionChunks));
	return chunks::SeasonsOf(around, worldgen::FloorMod(c.x, worldgen::RegionChunks), worldgen::FloorMod(c.y, worldgen::RegionChunks), m_grid.originX(c), m_grid.originY(c),
		[this](const double x, const double y) { return valleyMix(x, y); });
}

std::optional<ska::Point<int>> WorldStreamer::nearestEnvoy(const ska::Point<int> block) {
	if (!m_seed || !m_grid.single.empty()) {
		return std::nullopt;
	}
	const auto here = m_grid.at(block.x, block.y);
	auto best = std::optional<ska::Point<int>>{};
	for (auto ring = 0; ring <= 40; ring++) {
		for (auto dy = -ring; dy <= ring; dy++) {
			for (auto dx = -ring; dx <= ring; dx++) {
				const auto c = chunks::Coordinates{ here.x + dx, here.y + dy };
				if (std::max(std::abs(dx), std::abs(dy)) != ring || !m_grid.contains(c) || rollOf(c) % 50 != 23) {
					continue;
				}
				const auto middle = c == m_startChunk ? m_startDoor : ska::Point<int>{ m_grid.originX(c) + m_grid.chunkWidth / 2, m_grid.originY(c) + m_grid.chunkHeight / 2 };
				if (biomeAt(middle) == 4) {
					continue;
				}
				const auto to = ska::Point<int>{ middle.x - block.x, middle.y - block.y };
				if (!best || to.x * to.x + to.y * to.y < best->x * best->x + best->y * best->y) {
					best = to;
				}
			}
		}
		if (best) {
			return best;
		}
	}
	return std::nullopt;
}

int WorldStreamer::rollOf(const chunks::Coordinates c) const {
	// (The chunk of the first village : an envoy, always ; nothing else hidden there)
	if (c == m_startChunk) {
		return 23;
	}
	return static_cast<int>(worldgen::H01(c.x, c.y, *m_seed + 930) * 10000);
}

int WorldStreamer::biomeAt(const ska::Point<int> block) {
	if (!m_seed || !m_grid.single.empty() || m_heights == nullptr) {
		return -1;
	}
	// (A peak : the snows, its wild Pokemon and its battles, Data/Battle/encounters.miniska habitat, backdrop.miniska ; its water is ice, always
	// the winter there)
	if (peakAt(block.x, block.y) >= 0) {
		return 2;
	}
	return m_heights->continent(block.x, block.y) < 0.4 ? 4 : static_cast<int>(m_heights->baseBiome(block.x, block.y));
}

chunks::MapGround WorldStreamer::groundAt(const int x, const int y) {
	if (m_heights == nullptr) {
		// (A game loaded in a room : a plan of its world for the map alone, its water without the moats nor the lake)
		if (m_journeyPlan == nullptr) {
			const auto seed = worldgen::InfiniteSeed(WorldDirectory());
			if (!seed) {
				return chunks::MapGround::Meadow;
			}
			m_journeyPlan = std::make_unique<worldgen::Infinite>(*seed);
		}
		auto& plan = *m_journeyPlan;
		if (plan.continent(x, y) < 0.4) {
			return chunks::MapGround::Sea;
		}
		const auto height = plan.landHeight(x, y);
		if (height < 0.40) {
			return height >= 0.355 && plan.continent(x, y) > 0.6 ? chunks::MapGround::Shallow : chunks::MapGround::Sea;
		}
		return static_cast<chunks::MapGround>(plan.baseBiome(x, y));
	}
	if (m_heights->continent(x, y) < 0.4) {
		return chunks::MapGround::Sea;
	}
	switch (depthAt(x, y)) {
	case chunks::Depth::Deep:
		return chunks::MapGround::Sea;
	case chunks::Depth::Shallow:
		return chunks::MapGround::Shallow;
	default:
		return static_cast<chunks::MapGround>(m_heights->baseBiome(x, y));
	}
}

chunks::Depth WorldStreamer::depthAt(const int x, const int y) {
	// (The water of the terrain : below 0.40 ; the sea does not dry)
	// (The moat of a cave : shallow, whatever the terrain)
	const auto region = worldgen::RegionOf(x, y);
	// (The frozen lake : shallow, its bed in summer)
	if (const auto& lake = m_places.lake(); lake) {
		const auto dx = x - lake->middle.first, dy = y - lake->middle.second, d = dx * dx + dy * dy;
		if (d <= lake->water * lake->water + lake->water) {
			return d <= lake->island * lake->island + lake->island ? chunks::Depth::Land : chunks::Depth::Shallow;
		}
	}
	auto moat = m_moats.find(region);
	if (moat == m_moats.end()) {
		auto in = std::ifstream{ WorldDirectory() + dungeon::MoatFile(region.first, region.second) };
		auto at = ska::Point<int>{};
		moat = m_moats.emplace(region, in >> at.x >> at.y ? std::optional{ at } : std::nullopt).first;
	}
	if (moat->second) {
		const auto dx = x - moat->second->x, dy = y - moat->second->y, d = dx * dx + dy * dy;
		if (d <= dungeon::MoatWater * dungeon::MoatWater + dungeon::MoatWater) {
			return d <= dungeon::MoatIsland * dungeon::MoatIsland + dungeon::MoatIsland ? chunks::Depth::Land : chunks::Depth::Shallow;
		}
	}
	const auto height = m_heights->landHeight(x, y);
	if (height >= 0.40) {
		return chunks::Depth::Land;
	}
	return height >= 0.355 && m_heights->continent(x, y) > 0.6 ? chunks::Depth::Shallow : chunks::Depth::Deep;
}

std::vector<std::pair<std::string, std::string>> WorldStreamer::takeRooms() {
	auto result = std::move(m_rooms);
	m_rooms.clear();
	return result;
}

std::vector<WorldStreamer::Arrived> WorldStreamer::takeArrived() {
	auto result = std::vector<Arrived>{};
	for (const auto& c : m_arrived) {
		const auto blocks = blocksOf(c);
		const auto season = seasonAt({ blocks.x, blocks.y });
		if (m_chunks.count(c) != 0 && season) {
			result.push_back({ m_grid.name(c), blocks, *season, rollOf(c), c == m_startChunk ? std::optional{ m_startDoor } : std::nullopt, m_grid.name(c) == m_atelierMap ? std::optional{ m_atelier } : std::nullopt });
		}
	}
	m_arrived.clear();
	return result;
}

std::optional<chunks::Season> WorldStreamer::seasonAt(const ska::Point<int> block) const {
	if (!m_seed || !m_grid.single.empty()) {
		return std::nullopt;
	}
	if (const auto valley = valleyMix(block.x + 0.5, block.y + 0.5); valley) {
		return chunks::Main(*valley);
	}
	const auto region = worldgen::RegionOf(block.x, block.y);
	return regionSeason(region.first, region.second);
}

ska::Rectangle WorldStreamer::blocksOf(const chunks::Coordinates c) const {
	return { m_grid.originX(c), m_grid.originY(c), m_grid.chunkWidth, m_grid.chunkHeight };
}

ska::Point<int> WorldStreamer::originOf(const std::string& map) const {
	const auto c = chunks::Parse(map);
	if (!m_grid.single.empty() || !c || !m_grid.contains(*c)) {
		return { 0, 0 };
	}
	return { m_grid.originX(*c), m_grid.originY(*c) };
}

const ska::Tileset& WorldStreamer::tilesetAt(const ska::Point<int> block) const {
	auto found = m_chunks.find(m_grid.at(block.x, block.y));
	if (found == m_chunks.end() && m_current) {
		found = m_chunks.find(*m_current);
	}
	if (found == m_chunks.end()) {
		found = m_chunks.begin();
	}
	assert(found != m_chunks.end() && "No chunk loaded");
	return *found->second->tileset;
}

std::vector<std::pair<std::string, ska::Rectangle>> WorldStreamer::loaded() const {
	auto result = std::vector<std::pair<std::string, ska::Rectangle>>{};
	for (const auto& [c, chunk] : m_chunks) {
		result.emplace_back(chunk->name, blocksOf(c));
	}
	return result;
}

ska::Point<int> WorldStreamer::enter(const std::string& map, const ska::Point<int> localBlock, ska::cp::Space& space) {
	m_space = &space;
	m_grid = GridOf(map);
	openGenerator();
	m_paths.clear();
	m_seasons.clear();
	m_arrived.clear();
	m_current = std::nullopt;
	m_world.reset(WorldDirectory() + (m_grid.single.empty() ? "outdoors" : m_grid.single), m_grid.width, m_grid.height, m_grid.chunkWidth, m_grid.chunkHeight, 3);
	const auto origin = originOf(map);
	const auto block = ska::Point<int>{ origin.x + localBlock.x, origin.y + localBlock.y };
	for (const auto& c : m_grid.around(block.x, block.y, chunks::LoadRadius)) {
		loadNow(c);
	}
	settings(block);
	return block;
}

bool WorldStreamer::prepare(const std::string& map, const ska::Point<int> localBlock) {
	m_awaited.clear();
	const auto chunk = chunks::Parse(map);
	// (A room, a dungeon : there already. No worker to wait for : written as it is entered)
	if (!chunk || m_generator == nullptr || m_generator->folder() != WorldDirectory() || !m_generator->awaitable() || !worldgen::InfiniteSeed(WorldDirectory())) {
		return true;
	}
	const auto grid = chunks::Grid{ worldgen::WorldChunks, worldgen::WorldChunks, worldgen::Chunk, worldgen::Chunk, {} };
	for (const auto& c : grid.around(chunk->x * worldgen::Chunk + localBlock.x, chunk->y * worldgen::Chunk + localBlock.y, chunks::LoadRadius)) {
		if (!m_generator->written(c)) {
			m_awaited.push_back(c);
		}
	}
	if (m_awaited.empty()) {
		return true;
	}
	ByRegion(m_awaited.begin(), m_awaited.end());
	m_generator->wish(m_awaited);
	m_generator->step();
	return false;
}

void WorldStreamer::leave() {
	while (!m_chunks.empty()) {
		unload(m_chunks.begin()->first);
	}
	// What is being prepared is for this world : thrown away when it comes
	m_pending.clear();
	m_awaited.clear();
	m_ready.clear();
	m_staged = std::nullopt;
	m_staging = std::nullopt;
}

void WorldStreamer::update(const ska::Point<int> block) {
	if (m_heights != nullptr) {
		m_heights->release(3000);
	}
	while (auto prepared = m_queue->poll()) {
		const auto found = m_pending.find(prepared->id);
		if (found != m_pending.end()) {
			m_ready.emplace(found->second, std::move(prepared->images));
			m_pending.erase(found);
		}
	}

	// Gone too far
	auto leaving = std::vector<chunks::Coordinates>{};
	for (const auto& [c, chunk] : m_chunks) {
		if (m_grid.distance(c, block.x, block.y) > chunks::UnloadRadius) {
			leaving.push_back(c);
		}
	}
	for (const auto& c : leaving) {
		unload(c);
	}
	for (auto it = m_ready.begin(); it != m_ready.end();) {
		it = m_grid.distance(it->first, block.x, block.y) > chunks::UnloadRadius ? m_ready.erase(it) : std::next(it);
	}

	// The chunk begun at the steps before goes on : its borders, its seasons, its textures, a part a step (all of them in a step : 90 ms
	// on a phone), then it is put on the map
	auto busy = false;
	if (m_staging) {
		busy = true;
		auto& staging = *m_staging;
		if (m_grid.distance(staging.at, block.x, block.y) > chunks::UnloadRadius) {
			m_staging = std::nullopt;
		} else if (staging.part == 0) {
			stageBorders(staging);
			staging.part = 1;
		} else if (staging.part == 1) {
			stageSeasons(staging);
			staging.part = 2;
		} else {
			m_staged = stageTextures(staging);
			m_staging = std::nullopt;
		}
	} else if (m_staged) {
		auto staged = std::move(*m_staged);
		m_staged = std::nullopt;
		if (m_grid.distance(staged.at, block.x, block.y) <= chunks::UnloadRadius) {
			commit(std::move(staged));
			busy = true;
		}
	}
	// An infinite world : the chunks to write, the nearest first (those of a map about to be entered first of all : prepare)
	if (generating() && m_awaited.empty()) {
		auto wishes = std::vector<chunks::Coordinates>{};
		const auto radius = m_generator->synchronous() ? chunks::LoadRadius : GenerateRadius;
		for (const auto& c : m_grid.around(block.x, block.y, radius)) {
			if (m_chunks.count(c) == 0 && !m_generator->written(c)) {
				wishes.push_back(c);
			}
		}
		// (Out of those to load : a region after the other)
		ByRegion(std::find_if(wishes.begin(), wishes.end(), [&](const auto& c) { return m_grid.distance(c, block.x, block.y) > chunks::LoadRadius; }), wishes.end());
		m_generator->wish(std::move(wishes));
		m_generator->step();
	}
	// To come, the nearest first
	for (const auto& c : m_grid.around(block.x, block.y, chunks::LoadRadius)) {
		if (m_chunks.count(c) != 0) {
			continue;
		}
		// (an infinite world : once written, but the ones the player would see missing)
		if (m_grid.distance(c, block.x, block.y) > chunks::VisibleRadius && !ready(c)) {
			continue;
		}
		if (m_grid.distance(c, block.x, block.y) <= chunks::VisibleRadius) {
			// (Not written yet, and on its way : writing it here would freeze the game for seconds, a region to plan. The game
			// goes on, the trainer does not walk into it : present)
			if (generating() && m_generator->awaitable() && !m_generator->written(c)) {
				continue;
			}
			// The chunk the trainer stands in : now. The others in sight : prepared away from the game as the rest, bare paper meanwhile
			// (paperKind 4), the trainer kept out of them (present) ; loaded here at once, they froze a phone (a chunk read, decoded, its
			// seasons painted in the frame : 250 ms and more)
			if (m_grid.at(block.x, block.y) == c) {
				loadNow(c);
				busy = true;
				continue;
			}
		}
		const auto ready = m_ready.find(c);
		if (ready != m_ready.end()) {
			// One part of one chunk a step
			if (!busy && !m_staged && !m_staging) {
				auto images = std::move(ready->second);
				m_ready.erase(ready);
				m_staging = stageBegin(c, std::move(images));
				busy = true;
			}
			continue;
		}
		const auto pending = std::any_of(m_pending.begin(), m_pending.end(), [&c](const auto& p) { return p.second == c; });
		const auto staged = (m_staged && m_staged->at == c) || (m_staging && m_staging->at == c);
		if (!pending && !staged && m_pending.size() < PendingMax) {
			const auto id = ++m_lastRequest;
			m_pending.emplace(id, c);
			auto wanted = 0U;
			if (const auto seasons = seasonsOf(c); seasons) {
				wanted |= 1U << static_cast<unsigned int>(seasons->base);
				for (const auto& o : seasons->over) {
					wanted |= 1U << static_cast<unsigned int>(o.season);
				}
			}
			m_queue->request(id, pathsOf(c), wanted);
		}
	}
	settings(block);
}

bool WorldStreamer::present(const int x, const int y) const {
	return m_chunks.count(m_grid.at(x, y)) != 0;
}

void WorldStreamer::openGenerator() {
	const auto seed = m_grid.single.empty() ? worldgen::InfiniteSeed(WorldDirectory()) : std::nullopt;
	m_seed = seed;
	if (!seed) {
		return;
	}
	if (m_generator != nullptr && m_generator->folder() == WorldDirectory()) {
		return;
	}
	{
		// The region of the first village (where the game starts)
		m_heights = std::make_unique<worldgen::Infinite>(*seed);
		m_corr = worldgen::ReadPng("./Resources/Chipsets/corr.png");
		auto& infinite = *m_heights;
		// The borders of the painted world (World/Borders) : the start may be another village ; fitted the first time (1 to 6 s), then read
		std::filesystem::create_directories(WorldDirectory());
		const auto plan = borders::LoadOrFit(WorldDirectory(), infinite);
		m_borders = plan ? std::make_unique<borders::Borders>(*plan, *seed) : nullptr;
		m_places = dungeon::Places{ infinite, m_borders.get() };
		for (const auto& peak : m_places.peaks(infinite)) {
			if (peak) {
				SLOG(ska::LogLevel::Info) << "Peak : its summit near block (" << peak->first << ", " << peak->second << "), region " << worldgen::RegionOf(peak->first, peak->second).first << " " << worldgen::RegionOf(peak->first, peak->second).second;
			}
		}
		SLOG(ska::LogLevel::Info) << "Borders : " << (plan ? "the start at village " + std::to_string(plan->village.first) + " " + std::to_string(plan->village.second)
			+ " (moved " + std::to_string(plan->moved) + "), valley " + std::to_string(plan->valley) + ", outer " + std::to_string(plan->outer) : std::string{ "none" });
		const auto [i, j] = infinite.start();
		const auto* village = infinite.village(i, j);
		const auto center = village != nullptr ? village->v.center : worldgen::Block{ worldgen::Center, worldgen::Center };
		m_startRegion = worldgen::RegionOf(center.first, center.second);
		m_startDoor = { center.first, center.second };
		const auto atelier = village != nullptr ? worldgen::AtelierDoor(village->v) : center;
		m_atelier = { atelier.first, atelier.second };
		m_atelierMap = "w_" + std::to_string(worldgen::FloorDiv(m_atelier.x, worldgen::Chunk)) + "_" + std::to_string(worldgen::FloorDiv(m_atelier.y + 1, worldgen::Chunk));
		for (const auto& building : village != nullptr ? village->v.buildings : std::vector<worldgen::Building>{}) {
			if (building.kind == "center") {
				m_startDoor = { building.x0 + building.door, building.y0 + building.doorRow };
			}
		}
		// (The ground in front of the door, where everyone stands : the door can be on the last row of its chunk)
		constexpr auto Before = 6;
		m_startChunk = { worldgen::FloorDiv(m_startDoor.x, worldgen::Chunk), worldgen::FloorDiv(m_startDoor.y + Before, worldgen::Chunk) };
	}
	auto writer = chunks::TakeOver(WorldDirectory());
	if (writer == nullptr) {
		writer = std::make_unique<worldgen::InfiniteWriter>(*seed, WorldDirectory(), WorldDirectory());
	}
	m_generator = std::make_unique<chunks::Generator>(std::move(writer), ska::TimeUtils::fixedStep());
	SLOG(ska::LogLevel::Info) << "Chunks : the infinite world of seed " << *seed << " (" << WorldDirectory() << ")"
		<< (m_generator->synchronous() ? ", written in the steps of the game" : ", written on a thread");
}

bool WorldStreamer::ready(const chunks::Coordinates c) {
	if (!generating()) {
		return true;
	}
	return m_generator->written(c);
}

void WorldStreamer::loadNow(const chunks::Coordinates c) {
	if (generating() && !m_generator->written(c)) {
		const auto begin = std::chrono::steady_clock::now();
		m_generator->now(c);
		SLOG(ska::LogLevel::Info) << "Chunk " << m_grid.name(c) << " written at once in "
			<< std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - begin).count() << " ms";
	}
	if (m_staged && m_staged->at == c) {
		auto staged = std::move(*m_staged);
		m_staged = std::nullopt;
		commit(std::move(staged));
		return;
	}
	// (Being staged a part a step : its parts left now)
	if (m_staging && m_staging->at == c) {
		auto staging = std::move(*m_staging);
		m_staging = std::nullopt;
		if (staging.part <= 0) {
			stageBorders(staging);
		}
		if (staging.part <= 1) {
			stageSeasons(staging);
		}
		commit(stageTextures(staging));
		return;
	}
	for (auto it = m_pending.begin(); it != m_pending.end();) {
		it = it->second == c ? m_pending.erase(it) : std::next(it);
	}
	const auto ready = m_ready.find(c);
	if (ready != m_ready.end()) {
		auto images = std::move(ready->second);
		m_ready.erase(ready);
		commit(stage(c, std::move(images)));
		return;
	}
	commit(stage(c, chunks::Decode(chunks::Read(pathsOf(c)))));
}

namespace {
	// The crossing into the Marees : the summer opens it (the shallow water dries)
	bool SummerCrossing(const borders::Crossing& c) {
		return c.tints == 1 << static_cast<int>(chunks::Season::Summer);
	}

	bool OneTint(const borders::Crossing& c) {
		return c.tints != 0 && (c.tints & (c.tints - 1)) == 0;
	}

}

const worldgen::RgbImage& WorldStreamer::etudeDrawing(const std::string& name) {
	auto found = m_etudeDrawings.find(name);
	if (found == m_etudeDrawings.end()) {
		auto cell = worldgen::RgbImage{};
		try {
			cell = worldgen::ReadPng("./Resources/Etude/" + name + ".png");
		} catch (const std::exception& e) {
			SLOG(ska::LogLevel::Error) << "Borders : no drawing " << name << " for the Etudes : " << e.what();
		}
		found = m_etudeDrawings.emplace(name, std::move(cell)).first;
	}
	return found->second;
}

const worldgen::RgbImage& WorldStreamer::obstacleDrawing(const int sheet) {
	auto found = m_obstacles.find(sheet);
	if (found == m_obstacles.end()) {
		auto cell = worldgen::RgbImage{};
		try {
			cell = chunks::CellOfSheet(worldgen::ReadPng("./Sprites/Charsets/pnj" + std::to_string(sheet) + ".png"));
		} catch (const std::exception& e) {
			SLOG(ska::LogLevel::Error) << "Borders : no drawing for the obstacle " << sheet << " : " << e.what();
		}
		found = m_obstacles.emplace(sheet, std::move(cell)).first;
	}
	return found->second;
}

void WorldStreamer::ensureWater(chunks::Images& images) {
	constexpr auto Tile = 48;
	auto& chipset = images.image[chunks::Chipset];
	const auto key = [](const std::uint8_t* p) { return p[0] == 190 && p[1] == 151 && p[2] == 255; };
	if (chipset.width < 6 * Tile || chipset.height < 8 * Tile || !key(chipset.at(Tile + Tile / 2, 4 * Tile + Tile / 2))) {
		return;
	}
	if (m_water.width == 0) {
		try {
			m_water = worldgen::ReadPng("./Resources/Chipsets/water.png");
		} catch (const std::exception& e) {
			SLOG(ska::LogLevel::Error) << "Chunks : no water cells : " << e.what();
			return;
		}
	}
	for (auto y = 0; y < std::min(m_water.height, 8 * Tile); y++) {
		std::copy(m_water.at(0, y), m_water.at(0, y) + std::min(m_water.width, 6 * Tile) * 3, chipset.at(0, y));
	}
}

void WorldStreamer::stageEtude(chunks::Images& images, const chunks::Coordinates c, const int k) {
	const auto* edges = borders();
	const auto& crossing = edges->plan().crossings[static_cast<std::size_t>(k)];
	const auto originX = m_grid.originX(c), originY = m_grid.originY(c);
	// (Its band and landings are within Paper / 2 + a landing of its middle, across and along)
	constexpr auto Reach = borders::Paper / 2 + 3;
	if (crossing.at.first < originX - Reach || crossing.at.first >= originX + chunks::ChunkSide + Reach
		|| crossing.at.second < originY - Reach || crossing.at.second >= originY + chunks::ChunkSide + Reach) {
		return;
	}
	const auto variable = [this](const std::string& name) { return m_variable ? m_variable(name) : 0; };
	const auto id = std::to_string(k);
	const auto state = borders::EtudeState{ (m_crossingSeason ? m_crossingSeason(k) : 0) - 1, variable("etude_" + id) == 1, variable("etude_" + id + "_fini") != 0 };
	using What = borders::EtudeCell;
	auto& ground = images.image[chunks::Ground];
	auto what = std::vector<What>(static_cast<std::size_t>(ground.width) * static_cast<std::size_t>(ground.height), What::Out);
	const auto at = [&](const int x, const int y) -> What {
		if (x < 0 || y < 0 || x >= ground.width || y >= ground.height) {
			return What::Out;
		}
		return what[static_cast<std::size_t>(y * ground.width + x)];
	};
	auto any = false;
	for (auto y = 0; y < ground.height; y++) {
		for (auto x = 0; x < ground.width; x++) {
			const auto cell = edges->etudeCell(k, originX + x, originY + y, state);
			what[static_cast<std::size_t>(y * ground.width + x)] = cell;
			any = any || cell != What::Out;
		}
	}
	if (!any) {
		return;
	}
	// The dam : the water first, all of it, nothing over it ; then the beds dried. The others : their own ground, nothing over it
	const auto kind = borders::EtudeOf(crossing);
	const auto wet = kind == borders::Etude::Dam || kind == borders::Etude::Gallery || kind == borders::Etude::Herbarium || kind == borders::Etude::Amphora;
	if (wet) {
		ensureWater(images);
	}
	for (auto y = 0; y < ground.height; y++) {
		for (auto x = 0; x < ground.width; x++) {
			if (at(x, y) == What::Out) {
				continue;
			}
			if (wet) {
				std::copy(m_corr.at(1, 4), m_corr.at(1, 4) + 3, ground.at(x, y));
			}
			for (const auto layer : { chunks::Middle, chunks::Top }) {
				auto& image = images.image[layer];
				if (x < image.width && y < image.height) {
					std::fill(image.at(x, y), image.at(x, y) + 3, 255);
				}
			}
		}
	}
	if (wet) {
		chunks::Dry(images, m_corr, [&](const int x, const int y) {
			const auto w = at(x, y);
			return w == What::Bed || w == What::Rocks || w == What::Canvas ? chunks::Depth::Shallow : w == What::Out ? chunks::Depth::Land : chunks::Depth::Deep;
		}, originX, originY);
	}
	// The floors, walked on ; the walls
	for (const auto& [cell, name] : { std::pair{ What::Lily, "lily" }, std::pair{ What::Deck, "deck" }, std::pair{ What::Vines, "vines" }, std::pair{ What::Ashes, "ashes" },
			 std::pair{ What::Mouth, "cave_mouth" }, std::pair{ What::Ice, "cave_ice" }, std::pair{ What::CaveFloor, "cave_floor" }, std::pair{ What::Raft, "gallery_raft" } }) {
		chunks::Floor(images, m_corr, etudeDrawing(name), 1, 4, [&, cell = cell](int x, int y) { return at(x, y) == cell; });
	}
	// (The walls of the kiln : their ground replaced, as the floors : an object on a ground cell is drawn over the middle layer)
	for (const auto& [cell, name] : { std::pair{ What::Ravine, "ravine" }, std::pair{ What::Thicket, "thicket" }, std::pair{ What::Rock, "cave_rock" },
			 std::pair{ What::Curtain, "cave_curtain" }, std::pair{ What::Chasm, "cave_chasm" }, std::pair{ What::Canvas, "gallery_canvas" },
			 std::pair{ What::DamWall, "dam_wall" } }) {
		chunks::Floor(images, m_corr, etudeDrawing(name), 1, 4, [&, cell = cell](int x, int y) { return at(x, y) == cell; }, true);
	}
	chunks::Obstacle(images, m_corr, obstacleDrawing(969), [&](int x, int y) { return at(x, y) == What::Rocks; });
}

void WorldStreamer::stageLake(chunks::Images& images, const chunks::Coordinates c) {
	const auto& lake = m_places.lake();
	if (!lake) {
		return;
	}
	const auto originX = m_grid.originX(c), originY = m_grid.originY(c);
	const auto [mx, my] = lake->middle;
	if (mx + lake->water < originX || mx - lake->water >= originX + chunks::ChunkSide || my + lake->water < originY || my - lake->water >= originY + chunks::ChunkSide) {
		return;
	}
	const auto within = [&](const int x, const int y, const int radius) {
		const auto dx = originX + x - mx, dy = originY + y - my;
		return dx * dx + dy * dy <= radius * radius + radius;
	};
	// (Its mouth : on the middle of its islet, its season whatever ; drawn over the ground of its block : its cell, by its colour)
	if (const auto lx = mx - originX, ly = my - originY; lx >= 0 && ly >= 0 && lx < images.image[chunks::Ground].width && ly < images.image[chunks::Ground].height) {
		const auto* here = images.image[chunks::Ground].at(lx, ly);
		auto cell = std::pair{ 1, 4 };
		for (auto r = 0; r < m_corr.height; r++) {
			for (auto c = 0; c < m_corr.width; c++) {
				if (std::equal(here, here + 3, m_corr.at(c, r))) {
					cell = { c, r };
					r = m_corr.height;
					break;
				}
			}
		}
		chunks::Floor(images, m_corr, etudeDrawing("lake_mouth"), cell.first, cell.second, [&](int x, int y) { return x == lx && y == ly; });
	}
	const auto [rx, ry] = worldgen::RegionOf(mx, my);
	if (regionSeason(rx, ry) == chunks::Season::Winter) {
		chunks::Floor(images, m_corr, etudeDrawing("lake_thin_ice"), 1, 4, [&](int x, int y) { return within(x, y, lake->water) && !within(x, y, lake->island); }, true);
	}
}

std::optional<worldgen::Block> WorldStreamer::holeAt(const int x, const int y) const {
	if (borders() == nullptr || m_heights == nullptr) {
		return std::nullopt;
	}
	const auto [rx, ry] = worldgen::RegionOf(x, y);
	const auto hole = m_places.hole(*m_heights, rx, ry);
	if (!hole) {
		return std::nullopt;
	}
	const auto dx = x - hole->first, dy = y - hole->second;
	if (dx * dx + dy * dy > dungeon::HoleRadius * dungeon::HoleRadius + dungeon::HoleRadius) {
		return std::nullopt;
	}
	if (m_variable && m_variable("tache_" + std::to_string(hole->first) + "_" + std::to_string(hole->second)) != 0) {
		return std::nullopt;
	}
	return hole;
}

bool WorldStreamer::standable(const int x, const int y) const {
	const auto* edges = borders();
	if (edges == nullptr || (m_variable && m_variable("bords_dessines") != 0)) {
		return true;
	}
	const auto k = edges->crossingAt(x, y);
	if (k < 0) {
		return edges->landAt(x, y) != borders::Land::Paper;
	}
	// (A crossing that needs more than one tint, between two lands, out of them : paper still ; the Etudes are their own blocks)
	const auto& crossing = edges->plan().crossings[static_cast<std::size_t>(k)];
	return OneTint(crossing) || borders::EtudeOf(crossing) != borders::Etude::None;
}

bool WorldStreamer::crossingOpen(const int k) const {
	if (m_borders == nullptr || k < 0 || static_cast<std::size_t>(k) >= m_borders->plan().crossings.size() || !m_crossingSeason) {
		return false;
	}
	const auto painted = m_crossingSeason(k);
	const auto tints = m_borders->plan().crossings[static_cast<std::size_t>(k)].tints;
	// (One tint only : the crossings of two lands and out of them need more, later)
	return painted > 0 && (tints & (tints - 1)) == 0 && (tints & (1 << (painted - 1))) != 0;
}

std::optional<ska::Point<int>> WorldStreamer::home() const {
	if (!m_seed || m_atelier.x < 0) {
		return std::nullopt;
	}
	return ska::Point<int>{ m_atelier.x, m_atelier.y + 1 };
}

const WorldStreamer::ChunkPaper* WorldStreamer::paperOf(const int x, const int y) const {
	const auto c = chunks::Coordinates{ worldgen::FloorDiv(x, chunks::ChunkSide), worldgen::FloorDiv(y, chunks::ChunkSide) };
	const auto found = m_chunks.find(c);
	return found == m_chunks.end() || found->second == nullptr || found->second->paper.kind.empty() ? nullptr : &found->second->paper;
}

int WorldStreamer::paperKind(const int x, const int y) const {
	// (Its chunk not there yet, still being written : a page not drawn yet, bare paper rather than black)
	if (m_seed && m_grid.single.empty() && m_chunks.count(m_grid.at(x, y)) == 0) {
		return 4;
	}
	const auto* paper = paperOf(x, y);
	return paper == nullptr ? 0 : paper->kind[static_cast<std::size_t>(worldgen::FloorMod(y, chunks::ChunkSide) * chunks::ChunkSide + worldgen::FloorMod(x, chunks::ChunkSide))];
}

int WorldStreamer::paperAlpha(const int x, const int y, const int i, const int j) const {
	const auto* paper = paperOf(x, y);
	if (paper == nullptr) {
		return 255;
	}
	const auto lx = worldgen::FloorMod(x, chunks::ChunkSide), ly = worldgen::FloorMod(y, chunks::ChunkSide);
	return paper->alpha[(static_cast<std::size_t>(ly * PaperParts + j) * chunks::ChunkSide + lx) * PaperParts + i];
}

namespace {
	// The parts of a chunk staged, timed (SKA_PROFILE)
	const std::string StageBordersPart = "stage borders";
	const std::string StageSeasonsPart = "stage seasons";
	const std::string StageTexturesPart = "stage textures";
}

WorldStreamer::Staging WorldStreamer::stageBegin(const chunks::Coordinates c, chunks::Images images) {
	// (The chipset as read, when it was repainted ahead : the cells changed from here on are painted here, PaintFrom)
	const auto asRead = images.repainted.empty() ? worldgen::RgbImage{} : images.image[chunks::Chipset];
	const auto name = m_grid.name(c);
	// (A chunk whose files cannot be read, a world that writes its chunks : written again at once, read again ; else nothing to play)
	if (!images.error.empty() && generating()) {
		SLOG(ska::LogLevel::Warn) << "Chunk " << name << " : " << images.error << " : written again";
		std::error_code ignored;
		std::filesystem::remove(std::filesystem::path{ WorldDirectory() } / name / "scripts.data", ignored);
		m_generator->forget(c);
		m_generator->now(c);
		images = chunks::Decode(chunks::Read(pathsOf(c)));
	}
	if (!images.error.empty()) {
		ska::ExceptionTrigger<ska::CorruptedFileException>("Chunk " + name + " : " + images.error);
	}
	auto staging = Staging{};
	staging.at = c;
	staging.asRead = std::move(asRead);
	staging.images = std::move(images);
	return staging;
}

void WorldStreamer::stageBorders(Staging& staging) {
	const auto c = staging.at;
	const auto name = m_grid.name(c);
	auto& images = staging.images;
	auto& paper = staging.paper;
	auto& drawn = staging.drawn;
	// The bare paper (World/Borders) : before the seasons (their copies of the chipset have its cells). Its walls are the blocks the
	// borders say (landAt) ; the edge drawn is smooth (paperAt) : a value each quarter of a block where it goes through
	if (const auto* edges = borders(); edges != nullptr) {
		const auto profiled = ska::Profiler::Scope{ StageBordersPart };
		const auto begin = std::chrono::steady_clock::now();
		const auto originX = m_grid.originX(c), originY = m_grid.originY(c);
		// The crossings : the summer one is shallow water (its bed once its stones are painted summer) ; the others stay paper until opened
		// (their obstacles : later)
		const auto crossingOf = [&](const int x, const int y) { return edges->crossingAt(originX + x, originY + y); };
		// (A crossing that needs more than one tint, between two lands, out of them : paper still, its obstacles to come)
		const auto closedPaper = [&](const int x, const int y) {
			const auto k = crossingOf(x, y);
			return k >= 0 && !OneTint(edges->plan().crossings[static_cast<std::size_t>(k)]) && borders::EtudeOf(edges->plan().crossings[static_cast<std::size_t>(k)]) == borders::Etude::None;
		};
		// (The end of the game : the borders drawn on, Levels/white.miniska ; their paper is a sketch of the land under it, walked on)
		const auto drawnOn = m_variable && m_variable("bords_dessines") != 0;
		constexpr auto ApproachLong = 12.;
		const auto approach = [&](const int x, const int y) {
			const auto wx = originX + x, wy = originY + y;
			const auto& crossings = edges->plan().crossings;
			for (auto k = 0u; k < crossings.size(); k++) {
				if (std::abs(wx - crossings[k].at.first) > 40 || std::abs(wy - crossings[k].at.second) > 40) {
					continue;
				}
				const auto [u, t] = edges->crossingFrame(static_cast<int>(k), wx + 0.5, wy + 0.5);
				if (std::abs(u) <= borders::CrossingWidth / 2. + 1.5 && std::abs(t) <= borders::Paper / 2. + ApproachLong
					&& (edges->crossingAt(wx, wy) == static_cast<int>(k) || edges->landAt(wx, wy) != borders::Land::Paper)) {
					return true;
				}
			}
			return false;
		};
		// What stands on the paper, over a crossing or on its approaches : taken away whole (a tree is several blocks : never cut)
		chunks::ClearObjects(images, m_corr, [&](const int x, const int y) { return !standable(originX + x, originY + y) || crossingOf(x, y) >= 0; }, true);
		chunks::ClearObjects(images, m_corr, approach, false);
		const auto blank = chunks::Blank(images, m_corr, [&](const int x, const int y) { return !standable(originX + x, originY + y); });
		// (The stairs of a peak, iced : walls, its terraces climbed only)
		if (peakAt(originX + 20, originY + 20) >= 0) {
			chunks::Blank(images, m_corr, [&](const int x, const int y) { return icedStair(originX + x, originY + y); });
		}
		// The way through each crossing and its approaches, a way on foot whatever the terrain there (terraces, rocks) : the generator does not
		// know the borders
		chunks::Level(images, m_corr, approach);
		auto flooded = 0, bed = 0, obstacles = 0;
		{
			auto& ground = images.image[chunks::Ground];
			auto dry = false;
			for (auto y = 0; y < ground.height; y++) {
				for (auto x = 0; x < ground.width; x++) {
					const auto k = crossingOf(x, y);
					// (Only in the band : on the banks their own ground, the water under the lip of the tear)
					if (k < 0 || !OneTint(edges->plan().crossings[static_cast<std::size_t>(k)]) || edges->paperAt(originX + x + 0.5, originY + y + 0.5, false) < -0.5) {
						continue;
					}
					// (Nothing stands there, taken above ; the water of the other crossings is their bed)
					if (!SummerCrossing(edges->plan().crossings[static_cast<std::size_t>(k)])) {
						continue;
					}
					if (flooded == 0) {
						ensureWater(images);
					}
					std::copy(m_corr.at(1, 4), m_corr.at(1, 4) + 3, ground.at(x, y));
					dry = dry || crossingOpen(k);
					flooded++;
				}
			}
			// The obstacle of the other crossings out of the valley, until the season they need is painted on their stones : a line of it
			// across their middle, two blocks thick (the spring : the rift ; the autumn : the thicket ; the winter : the cliff)
			for (const auto& [season, sheet] : { std::make_pair(0, 981), std::make_pair(2, 912), std::make_pair(3, 934) }) {
				const auto& drawing = obstacleDrawing(sheet);
				obstacles += chunks::Obstacle(images, m_corr, drawing, [&](const int x, const int y) {
					const auto k = crossingOf(x, y);
					if (k < 0 || edges->plan().crossings[static_cast<std::size_t>(k)].tints != 1 << season || crossingOpen(k)
						|| edges->paperAt(originX + x + 0.5, originY + y + 0.5, false) < -0.5) {
						return false;
					}
					return std::abs(edges->crossingFrame(k, originX + x + 0.5, originY + y + 0.5).second) <= 1.2;
				});
			}
			// (Painted summer : its bed, walked on ; the water in the way through of the other crossings : their bed, always)
			bed = chunks::Dry(images, m_corr, [&](const int x, const int y) {
				const auto k = crossingOf(x, y);
				if (k < 0 || !OneTint(edges->plan().crossings[static_cast<std::size_t>(k)]) || edges->paperAt(originX + x + 0.5, originY + y + 0.5, false) < -0.5) {
					return chunks::Depth::Land;
				}
				return !SummerCrossing(edges->plan().crossings[static_cast<std::size_t>(k)]) || dry ? chunks::Depth::Shallow : chunks::Depth::Land;
			}, originX, originY);
		}
		// (The Etudes : their own blocks ; their cells keep the colours they are drawn with, whatever the season : drawn)
		drawn.first = images.image[chunks::Chipset].height / static_cast<int>(BlockSize);
		for (auto k = 0u; k < edges->plan().crossings.size(); k++) {
			if (borders::EtudeOf(edges->plan().crossings[k]) != borders::Etude::None) {
				stageEtude(images, c, static_cast<int>(k));
			}
		}
		stageLake(images, c);
		drawn.second = images.image[chunks::Chipset].height / static_cast<int>(BlockSize);
		constexpr auto Side = chunks::ChunkSide;
		const auto alphaOf = [](const double in) { return static_cast<std::uint8_t>(in <= 0. ? 255 : PaperAlpha * std::min(in, PaperFar) / PaperFar); };
		auto any = false;
		// (The blank hole near this chunk, not cleared : its middle ; a hole stands well inside its region, the one of the middle of the chunk)
		const auto hole = [&]() -> std::optional<worldgen::Block> {
			const auto [rx, ry] = worldgen::RegionOf(originX + Side / 2, originY + Side / 2);
			const auto site = m_heights != nullptr ? m_places.hole(*m_heights, rx, ry) : std::nullopt;
			const auto near = site && site->first >= originX - dungeon::HoleCore && site->first < originX + Side + dungeon::HoleCore
				&& site->second >= originY - dungeon::HoleCore && site->second < originY + Side + dungeon::HoleCore;
			return near && holeAt(site->first, site->second) ? site : std::nullopt;
		}();
		paper.kind.assign(static_cast<std::size_t>(Side) * Side, 0);
		paper.alpha.assign(static_cast<std::size_t>(Side) * Side * PaperParts * PaperParts, 255);
		for (auto y = 0; y < Side; y++) {
			for (auto x = 0; x < Side; x++) {
				const auto inAt = [&](const double px, const double py) {
					const auto bx = static_cast<int>(std::floor(px)) - originX, by = static_cast<int>(std::floor(py)) - originY;
					const auto in = edges->paperAt(px, py);
					// (A blank hole : its core bare paper, walked on : Places hole)
					const auto core = hole ? dungeon::HoleCore + 0.5 - std::hypot(px - hole->first - 0.5, py - hole->second - 0.5) : -1e9;
					return std::max(core, in < 0. && bx >= 0 && by >= 0 && bx < Side && by < Side && closedPaper(bx, by) ? 1.5 : in);
				};
				const auto middle = inAt(originX + x + 0.5, originY + y + 0.5);
				const auto k = static_cast<std::size_t>(y * Side + x);
				// (A crossing with no season painted on its stones : faded, drawn as is but washed out)
				if (const auto crossing = crossingOf(x, y); crossing >= 0 && !closedPaper(x, y) && (!m_crossingSeason || m_crossingSeason(crossing) == 0)
					&& edges->paperAt(originX + x + 0.5, originY + y + 0.5, false) >= -0.5) {
					paper.kind[k] = 3;
					any = true;
					continue;
				}
				const auto at = [&](const int i, const int j) -> std::uint8_t& { return paper.alpha[(static_cast<std::size_t>(y * PaperParts + j) * Side + x) * PaperParts + i]; };
				if (middle < -1.2) {
					continue;
				}
				any = true;
				if (middle > 1.2) {
					paper.kind[k] = 2;
					for (auto j = 0; j < PaperParts; j++) {
						for (auto i = 0; i < PaperParts; i++) {
							at(i, j) = alphaOf(middle);
						}
					}
					continue;
				}
				auto parts = 0;
				for (auto j = 0; j < PaperParts; j++) {
					for (auto i = 0; i < PaperParts; i++) {
						const auto in = inAt(originX + x + (i + 0.5) / PaperParts, originY + y + (j + 0.5) / PaperParts);
						at(i, j) = alphaOf(in);
						parts += in > 0. ? 1 : 0;
					}
				}
				paper.kind[k] = parts == 0 ? 0 : parts == PaperParts * PaperParts ? 2 : 1;
			}
		}
		if (!any || drawnOn) {
			paper = ChunkPaper{};
		}
		if (blank > 0 || any) {
			SLOG(ska::LogLevel::Info) << "Chunk " << name << " : " << blank << " blocks of paper, " << flooded << " of a crossing flooded, " << bed << " dried, " << obstacles << " of obstacles, "
				<< std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - begin).count() << " us";
		}
	}
}

void WorldStreamer::stageSeasons(Staging& staging) {
	const auto c = staging.at;
	const auto name = m_grid.name(c);
	auto& images = staging.images;
	const auto& asRead = staging.asRead;
	const auto& drawn = staging.drawn;
	auto& over = staging.over;
	const auto seasons = seasonsOf(c);
	if (seasons) {
		const auto begin = std::chrono::steady_clock::now();
		// (The blocks around the chunk too : asked to the region)
		const auto originX = m_grid.originX(c), originY = m_grid.originY(c);
		const auto around = seasonsAround(worldgen::FloorDiv(c.x, worldgen::RegionChunks), worldgen::FloorDiv(c.y, worldgen::RegionChunks));
		const auto season = [&](const int x, const int y) {
			if (x >= 0 && y >= 0 && x < chunks::ChunkSide && y < chunks::ChunkSide) {
				return seasons->blocks[static_cast<std::size_t>(y * chunks::ChunkSide + x)];
			}
			if (const auto valley = valleyMix(originX + x + 0.5, originY + y + 0.5); valley) {
				return chunks::Main(*valley);
			}
			return chunks::Main(chunks::MixAt(around, static_cast<float>(worldgen::FloorMod(c.x, worldgen::RegionChunks) * chunks::ChunkSide + x),
				static_cast<float>(worldgen::FloorMod(c.y, worldgen::RegionChunks) * chunks::ChunkSide + y), originX + x, originY + y));
		};
		const auto has = [&](const chunks::Season s) { return std::find(seasons->blocks.begin(), seasons->blocks.end(), s) != seasons->blocks.end(); };
		auto dried = 0, frozen = 0;
		if (has(chunks::Season::Summer) && m_heights != nullptr) {
			// (Out of the summer the shallow water stays : it is deep for it)
			dried = chunks::Dry(images, m_corr, [&](int x, int y) {
				const auto depth = depthAt(originX + x, originY + y);
				// (A crossing of the borders has its own season : the one painted on its stones)
				if (m_borders != nullptr && m_borders->crossingAt(originX + x, originY + y) >= 0) {
					return chunks::Depth::Deep;
				}
				return depth == chunks::Depth::Shallow && season(x, y) != chunks::Season::Summer ? chunks::Depth::Deep : depth;
			}, originX, originY);
			if (m_heights->cached() > 400000) {
				m_heights->forgetLater();
			}
		}
		if (has(chunks::Season::Winter)) {
			frozen = chunks::Freeze(images, m_corr, [&](int x, int y) {
				return season(x, y) == chunks::Season::Winter && (m_borders == nullptr || m_borders->crossingAt(m_grid.originX(c) + x, m_grid.originY(c) + y) < 0);
			});
		}
		const auto paint = [&](worldgen::RgbImage& chipset, const chunks::Season in) {
			const auto ahead = std::find_if(images.repainted.begin(), images.repainted.end(), [in](const auto& r) { return r.season == static_cast<int>(in); });
			if (ahead != images.repainted.end()) {
				chunks::PaintFrom(chipset, asRead, ahead->chipset, in, drawn.first, drawn.second);
			} else {
				chunks::Paint(chipset, in, drawn.first, drawn.second);
			}
		};
		for (const auto& o : seasons->over) {
			over.emplace_back(o, images.image[chunks::Chipset]);
			paint(over.back().second, o.season);
		}
		paint(images.image[chunks::Chipset], seasons->base);
		SLOG(ska::LogLevel::Info) << "Chunk " << name << " seasons : " << (1 + over.size()) << ", " << dried << " blocks dried, " << frozen << " frozen, "
			<< std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - begin).count() << " us";
	}
}

WorldStreamer::Staged WorldStreamer::stageTextures(Staging& staging) {
	const auto c = staging.at;
	const auto name = m_grid.name(c);
	auto& images = staging.images;
	auto& paper = staging.paper;
	auto& over = staging.over;
	const auto tilesetName = TilesetName(pathsOf(c)[chunks::Chipset]);
	const auto profiledTextures = ska::Profiler::Scope{ StageTexturesPart };

	const auto key = ska::Color{ ska::Texture::DEFAULT_T_RED, ska::Texture::DEFAULT_T_GREEN, ska::Texture::DEFAULT_T_BLUE, 255 };
	auto chunk = std::make_unique<Chunk>();
	chunk->name = name;
	chunk->paper = std::move(paper);
	const auto tilesetLoader = ska::TilesetLoaderImage{ tilesetName, Surface(images.image[chunks::Chipset], &key), Surface(images.image[chunks::Collisions]),
		Surface(images.image[chunks::Properties]), Surface(images.image[chunks::Mask]) };
	chunk->tileset = std::make_unique<ska::Tileset>(BlockSize, tilesetLoader, ska::TilesetEventLoaderText{ tilesetName });
	if (!over.empty()) {
		auto blend = std::make_unique<ska::TilesetBlend>();
		blend->blocksX = m_grid.chunkWidth;
		blend->blocksY = m_grid.chunkHeight;
		for (auto& [o, image] : over) {
			auto texture = ska::Texture{};
			texture.load(tilesetName + ".png@" + std::to_string(static_cast<int>(o.season)), Surface(image, &key));
			blend->images.push_back({ std::move(texture), o.weights });
		}
		chunk->tileset->setBlend(std::move(blend));
	}
	MarkWater(*chunk->tileset);
	images.repainted.clear();
	return { c, std::move(chunk), std::move(images) };
}

// A chunk staged at once (the chunk the trainer stands in, a map entered) ; else a part a step (WorldStreamer::update)
WorldStreamer::Staged WorldStreamer::stage(const chunks::Coordinates c, chunks::Images images) {
	auto staging = stageBegin(c, std::move(images));
	stageBorders(staging);
	stageSeasons(staging);
	return stageTextures(staging);
}

void WorldStreamer::commit(Staged staged) {
	const auto begin = std::chrono::steady_clock::now();
	const auto c = staged.at;
	auto chunk = std::move(staged.chunk);
	auto& images = staged.images;
	const auto name = chunk->name;
	const auto directory = MapDirectory(name);
	const auto& paths = pathsOf(c);
	const auto key = ska::Color{ ska::Texture::DEFAULT_T_RED, ska::Texture::DEFAULT_T_GREEN, ska::Texture::DEFAULT_T_BLUE, 255 };

	const auto loader = BuildWorldLoader(m_mapper, directory, Surface(images.image[chunks::Ground]), Surface(images.image[chunks::Middle]), Surface(images.image[chunks::Top]));
	// The loading events of a chunk run the first time only : its entities are kept after that
	// (The workshop : each time, Levels/start.miniska looks at what is there already)
	const auto atelier = name == "w_room_" + std::to_string(m_atelier.x) + "_" + std::to_string(m_atelier.y);
	m_world.addChunk({ c.x, c.y }, loader, *chunk->tileset, atelier || !m_entities.known(name));

	const auto& light = images.image[chunks::Light];
	if (light.width == m_grid.chunkWidth + 1 && light.height == m_grid.chunkHeight + 1) {
		chunk->light.setPriority(LightMapPriority);
		chunk->light.load(paths[chunks::Light], Surface(light, &key), BlockSize, m_grid.chunkWidth, m_grid.chunkHeight,
			{ m_grid.originX(c) * static_cast<int>(BlockSize), m_grid.originY(c) * static_cast<int>(BlockSize) });
	}

	auto& added = *chunk;
	m_chunks[c] = std::move(chunk);
	buildWalls(c, added);
	buildWaterAround(c);
	m_entities.arrive(name, blocksOf(c));
	if (m_seed && m_grid.single.empty()) {
		m_arrived.push_back(c);
	} else if (name.rfind("w_room_", 0) == 0) {
		auto kind = std::string{ atelier ? "atelier" : "house" };
		auto events = std::ifstream{ directory + "/" + name + "E.txt" };
		for (auto line = std::string{}; !atelier && std::getline(events, line);) {
			if (line.find("pokescript") != std::string::npos) {
				kind = "center";
			} else if (line.find("rest.miniska") != std::string::npos) {
				kind = "rest";
			} else if (line.find("start.miniska") != std::string::npos) {
				kind = "atelier";
			}
		}
		m_rooms.emplace_back(name, kind);
	}
	SLOG_STATIC(ska::LogLevel::Info, WorldStreamer) << "Chunk load " << name << " " << std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - begin).count() << " us";
}

void WorldStreamer::unload(const chunks::Coordinates c) {
	const auto found = m_chunks.find(c);
	if (found == m_chunks.end()) {
		return;
	}
	m_entities.leave(found->second->name, blocksOf(c));
	for (const auto shape : found->second->walls) {
		m_space->removeShape(shape);
	}
	for (const auto shape : found->second->water) {
		m_space->removeShape(shape);
	}
	SLOG_STATIC(ska::LogLevel::Info, WorldStreamer) << "Chunk unload " << found->second->name;
	m_world.removeChunk({ c.x, c.y });
	m_chunks.erase(found);
	buildWaterAround(c);
}

void WorldStreamer::buildWalls(const chunks::Coordinates c, Chunk& chunk) {
	const auto* collisions = m_world.chunkCollisions({ c.x, c.y });
	const auto size = static_cast<int>(BlockSize);
	// The walls are filled (nothing can stand inside a wall, ex : after leaving the water) ; the water is only its outline
	const auto walls = ska::GenerateFilledTileMap(1, *collisions, [](const ska::Tile* b) {
		return b == nullptr || IsWater(*b) ? ska::TileCollision::No : b->collision;
	});
	for (auto r : walls) {
		r.x += m_grid.originX(c) * size;
		r.y += m_grid.originY(c) * size;
		const auto index = m_space->addShape(nullptr, ska::cp::Shape::fromBox(m_space->getStaticBody(), r));
		auto& shape = m_space->getShape(index);
		shape.setBounciness(1.F);
		shape.setFriction(1.F);
		chunk.walls.push_back(index);
	}
}

bool WorldStreamer::water(const int x, const int y) const {
	const auto* block = m_world.getCollisionProfile().getHighestBlockOnPredicate(1, static_cast<std::size_t>(x), static_cast<std::size_t>(y),
		[](const ska::Tile* b) { return b != nullptr && IsWater(*b) ? ska::TileCollision::Yes : ska::TileCollision::No; });
	return block != nullptr && IsWater(*block);
}

void WorldStreamer::buildWater(const chunks::Coordinates c) {
	const auto found = m_chunks.find(c);
	if (found == m_chunks.end()) {
		return;
	}
	auto& chunk = *found->second;
	for (const auto shape : chunk.water) {
		m_space->removeShape(shape);
	}
	chunk.water.clear();
	const auto blocks = blocksOf(c);
	const auto size = static_cast<int>(BlockSize);
	// An edge of a water block, with ground on the other side : out of the world is ground, a chunk not there yet is water
	// (made again when it comes)
	const auto shore = [this](int x, int y) {
		if (x < 0 || y < 0 || x >= m_grid.width * m_grid.chunkWidth || y >= m_grid.height * m_grid.chunkHeight) {
			return true;
		}
		return m_chunks.count(m_grid.at(x, y)) != 0 && !water(x, y);
	};
	const auto add = [this, &chunk](const ska::Rectangle& r) {
		const auto index = m_space->addShape(nullptr, ska::cp::Shape::fromBox(m_space->getStaticBody(), r));
		auto& shape = m_space->getShape(index);
		shape.setBounciness(1.F);
		shape.setFriction(1.F);
		shape.setCollisionType(ChipmunkWaterCollisionType);
		chunk.water.push_back(index);
	};
	// A thin box along each run of edges, its ends in by a pixel (as ska GenerateContourTileMap)
	constexpr auto Depth = 3;
	for (const auto side : { -1, 1 }) {
		// The horizontal edges (above : side -1, below : 1)
		for (auto y = blocks.y; y < blocks.y + blocks.h; y++) {
			auto start = -1;
			for (auto x = blocks.x; x <= blocks.x + blocks.w; x++) {
				const auto edge = x < blocks.x + blocks.w && water(x, y) && shore(x, y + side);
				if (edge && start < 0) {
					start = x;
				} else if (!edge && start >= 0) {
					const auto line = (side < 0 ? y : y + 1) * size;
					add({ start * size + Depth / 2, line - Depth / 2, (x - start) * size - Depth / 2, Depth });
					start = -1;
				}
			}
		}
		// The vertical ones (left : side -1, right : 1)
		for (auto x = blocks.x; x < blocks.x + blocks.w; x++) {
			auto start = -1;
			for (auto y = blocks.y; y <= blocks.y + blocks.h; y++) {
				const auto edge = y < blocks.y + blocks.h && water(x, y) && shore(x + side, y);
				if (edge && start < 0) {
					start = y;
				} else if (!edge && start >= 0) {
					const auto line = (side < 0 ? x : x + 1) * size;
					add({ line - Depth / 2, start * size + Depth / 2, Depth, (y - start) * size - Depth / 2 });
					start = -1;
				}
			}
		}
	}
}

void WorldStreamer::buildWaterAround(const chunks::Coordinates c) {
	for (const auto& [dx, dy] : { std::pair<int, int>{ 0, 0 }, { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 } }) {
		buildWater({ c.x + dx, c.y + dy });
	}
}

void WorldStreamer::settings(const ska::Point<int> block) {
	const auto c = m_grid.at(block.x, block.y);
	if (m_current && *m_current == c) {
		return;
	}
	m_current = c;
	m_world.setMap(MapDirectory(m_grid.name(c)));
}

void WorldStreamer::updateAnimations() {
	for (auto& [c, chunk] : m_chunks) {
		chunk->tileset->update();
	}
}

void WorldStreamer::graphicUpdate(const ska::Rectangle& camera, ska::DrawableContainer& drawables) {
	const auto width = m_grid.chunkWidth * static_cast<int>(BlockSize);
	const auto height = m_grid.chunkHeight * static_cast<int>(BlockSize);
	for (auto& [c, chunk] : m_chunks) {
		const auto x = c.x * width;
		const auto y = c.y * height;
		if (x <= camera.x + camera.w && y <= camera.y + camera.h && x + width >= camera.x && y + height >= camera.y) {
			chunk->light.graphicUpdate(camera, drawables);
		}
	}
}

