#include <algorithm>
#include <cmath>
#include <chrono>
#include <filesystem>
#include <fstream>
#include "Game/__internalConfig/LoggerConfig.h"
#include "WorldStreamer.h"
#include "StreamerHelpers.h"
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
#include "MapNames.h"
#include "Sizes.h"
#include "Base/IO/Assets.h"

using streamer::Surface;
using streamer::SummerCrossing;
using streamer::OneTint;

namespace {
	// Chunks being prepared at once
	constexpr auto PendingMax = 2;
	// An infinite world : its chunks written ahead of the player, within this many blocks (on a thread ; else only the
	// ones to load)
	constexpr auto GenerateRadius = chunks::LoadRadius + 60;

	// The size (blocks) of a map : of its ground layer
	ska::Point<int> MapSize(const std::string& name) {
		auto file = ska::Assets::stream(MapDirectory(name) + "/" + name + ".bmp");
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
		return ska::Assets::exists(MapIni(name));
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
		while (IsMap(mapnames::Chunk(grid.width, 0))) {
			grid.width++;
		}
		while (IsMap(mapnames::Chunk(0, grid.height))) {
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
	m_queue(chunks::MakePrepareQueue(ska::TimeUtils::fixedStep())),
	m_streaming(*this, m_grid, { chunks::LoadRadius, chunks::UnloadRadius, chunks::VisibleRadius, GenerateRadius, PendingMax }) {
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
	// (Written by an older generator : kept as it is, said once ; none written : before the versions of the generator)
	if (const auto version = ini.exists("Generator version") ? ini.get<int>("Generator version") : 0; version < worldgen::GeneratorVersion) {
		SLOG(ska::LogLevel::Info) << "Chunk " << name << " : written by the generator " << (version > 0 ? std::to_string(version) : std::string{ "before the versions" }) << ", kept";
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

bool WorldStreamer::moatOpen(const int x, const int y, const borders::Land land, const int ford) const {
	// (Its heart beaten : open for good, each ford in every season ; the variable douves_<the key of the land>, SCRIPTING.md "The lands as files")
	if (ford >= 0 && m_variable && m_variable("douves_" + borders::KeyOf(static_cast<int>(land))) != 0) {
		return true;
	}
	const auto region = worldgen::RegionOf(x, y);
	return ford >= 0 && static_cast<int>(regionSeason(region.first, region.second)) == borders::MoatOf(land).seasonOf(ford);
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
	// (The region of a moat : its water is water, a kind of moat closed, until a season is chosen there ; the summer a spring, the winter an
	// autumn, another season the first one it may have)
	if (const auto barred = m_borders != nullptr && m_borders->hasMoats() ? m_borders->moatSeasons(rx, ry) : 0; (barred & (1 << static_cast<int>(natural))) != 0) {
		const auto first = natural == chunks::Season::Summer ? chunks::Season::Spring : natural == chunks::Season::Winter ? chunks::Season::Autumn
			: natural == chunks::Season::Spring ? chunks::Season::Autumn : chunks::Season::Spring;
		natural = first;
		for (auto s = 0; s < 4 && (barred & (1 << static_cast<int>(natural))) != 0; s++) {
			natural = static_cast<chunks::Season>(s);
		}
	}
	if (m_heights != nullptr && (natural == chunks::Season::Summer || natural == chunks::Season::Winter) && dungeon::CaveRegion(*m_heights, m_places, rx, ry)) {
		natural = natural == chunks::Season::Summer ? chunks::Season::Spring : chunks::Season::Autumn;
	}
	// (The spring of the stream of a ring : never the season of its stream, it opens the band then, until a season is chosen there : as a
	// moat ; the next season)
	if (m_heights != nullptr) {
		for (const auto& r : m_places.rings(*m_heights)) {
			if (r.radius > 0 && r.kind.stream > 0 && static_cast<int>(natural) == r.kind.season
				&& worldgen::RegionOf(r.source.first, r.source.second) == worldgen::Cell2{ rx, ry }) {
				natural = static_cast<chunks::Season>((r.kind.season + 1) % 4);
			}
		}
	}
	// (A peak : its eternal snow is its own, Infinite::InSnow ; its region lives its seasons)
	return m_seasons[{ rx, ry }] = chosen.value_or(natural);
}

bool WorldStreamer::icedStair(const int x, const int y) const {
	if (peakAt(x, y) < 0) {
		return false;
	}
	const auto region = worldgen::RegionOf(x, y);
	auto found = m_icedStairs.find({ region.first, region.second });
	if (found == m_icedStairs.end()) {
		auto in = ska::Assets::stream(WorldDirectory() + "peak_" + std::to_string(region.first) + "_" + std::to_string(region.second) + ".txt");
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

chunks::RingKind WorldStreamer::ringAt(const int x, const int y, const dungeon::Places::Ring** which) const {
	if (m_heights == nullptr || m_borders == nullptr) {
		return chunks::RingKind::None;
	}
	const auto seed = m_heights->seed();
	for (const auto& r : m_places.rings(*m_heights)) {
		if (which != nullptr) {
			*which = &r;
		}
		if (const auto pit = dungeon::Places::PitAt(r, x, y, seed); pit != 0) {
			return pit == 1 ? chunks::RingKind::Pit : chunks::RingKind::PitRim;
		}
		const auto band = dungeon::Places::BandAt(r, x, y, seed);
		if (!band && !dungeon::Places::StreamAt(r, x, y, seed)) {
			continue;
		}
		const auto source = worldgen::RegionOf(r.source.first, r.source.second);
		const auto running = r.kind.stream > 0 && static_cast<int>(regionSeason(source.first, source.second)) == r.kind.season;
		if (band) {
			return running && dungeon::Places::OpenAt(r, x, y, seed) ? chunks::RingKind::Opened : chunks::RingKind::Band;
		}
		return running ? chunks::RingKind::Stream : chunks::RingKind::Bed;
	}
	if (which != nullptr) {
		*which = nullptr;
	}
	return chunks::RingKind::None;
}

bool WorldStreamer::openPool(const int x, const int y) const {
	constexpr auto Pool = 6;
	constexpr auto OpenPools = 0.16;
	return m_heights != nullptr && worldgen::H01(worldgen::FloorDiv(x, Pool), worldgen::FloorDiv(y, Pool), m_heights->seed() + 4219) < OpenPools;
}

bool WorldStreamer::driftPatch(const int x, const int y) const {
	// (Heaps of a smooth noise, irregular : about a tenth of the open snowy ground)
	constexpr auto Size = 4.5;
	constexpr auto Drifts = 0.78;
	return m_heights != nullptr && worldgen::ValueNoise(x / Size, y / Size, m_heights->seed() + 5311) > Drifts;
}

std::string WorldStreamer::caveOf(const int x, const int y) const {
	if (m_heights == nullptr) {
		return {};
	}
	const auto region = worldgen::RegionOf(x, y);
	if (m_places.peakAt(*m_heights, region.first, region.second) != static_cast<int>(borders::Beyond())) {
		return {};
	}
	const auto top = m_places.summitOf(*m_heights, region.first, region.second);
	if (!top || worldgen::RegionOf(top->first, top->second) != region) {
		return {};
	}
	return "w_glace_" + std::to_string(region.first) + "_" + std::to_string(region.second);
}

bool WorldStreamer::crevasseAt(const int x, const int y) {
	constexpr auto Cell = 9;
	constexpr auto Cracked = 0.14;
	if (m_heights == nullptr || peakAt(x, y) < 0 || caveOf(x, y).empty() || depthAt(x, y) != chunks::Depth::Land) {
		return false;
	}
	const auto cx = worldgen::FloorDiv(x, Cell), cy = worldgen::FloorDiv(y, Cell);
	const auto seed = m_heights->seed();
	if (worldgen::H01(cx, cy, seed + 733) >= Cracked) {
		return false;
	}
	// (Its block in its cell, away from the cell's edges ; not by the door of its cave)
	const auto ox = 2 + static_cast<int>(worldgen::H01(cx, cy, seed + 734) * (Cell - 4)), oy = 2 + static_cast<int>(worldgen::H01(cx, cy, seed + 735) * (Cell - 4));
	return worldgen::FloorMod(x, Cell) == ox && worldgen::FloorMod(y, Cell) == oy;
}

int WorldStreamer::footingAt(const int x, const int y) {
	if (m_heights == nullptr || peakAt(x, y) < 0) {
		return Ground;
	}
	if (depthAt(x, y) != chunks::Depth::Land) {
		return openPool(x, y) ? Ground : Ice;
	}
	if (crevasseAt(x, y)) {
		return Crevasse;
	}
	return driftPatch(x, y) ? Drift : Ground;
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
	// Under its eternal snow only (Infinite::InSnow : what is seen, the snow biome there) : its ice, its cold, its climbs
	const auto peak = m_places.peakOf(*m_heights, region.first, region.second);
	return peak && worldgen::Infinite::InSnow(*peak, x, y, m_heights->seed()) ? land : -1;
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

std::optional<WorldStreamer::Envoy> WorldStreamer::nearestEnvoy(const ska::Point<int> block, const std::function<bool(const std::string&)>& finished) {
	if (!m_seed || !m_grid.single.empty()) {
		return std::nullopt;
	}
	const auto here = m_grid.at(block.x, block.y);
	auto best = std::optional<Envoy>{};
	auto bestDistance = 0LL;
	for (auto ring = 0; ring <= 40; ring++) {
		for (auto dy = -ring; dy <= ring; dy++) {
			for (auto dx = -ring; dx <= ring; dx++) {
				const auto c = chunks::Coordinates{ here.x + dx, here.y + dy };
				if (std::max(std::abs(dx), std::abs(dy)) != ring || !m_grid.contains(c) || !envoyIn(c)) {
					continue;
				}
				const auto middle = c == m_startChunk ? m_startDoor : ska::Point<int>{ m_grid.originX(c) + m_grid.chunkWidth / 2, m_grid.originY(c) + m_grid.chunkHeight / 2 };
				const auto distance = static_cast<long long>(middle.x - block.x) * (middle.x - block.x) + static_cast<long long>(middle.y - block.y) * (middle.y - block.y);
				if ((!best || distance < bestDistance) && !finished(m_grid.name(c))) {
					best = Envoy{ middle, c };
					bestDistance = distance;
				}
			}
		}
		if (best) {
			return best;
		}
	}
	return best;
}

bool WorldStreamer::envoyIn(const chunks::Coordinates c) {
	if (rollOf(c) % 50 != 23) {
		return false;
	}
	const auto middle = c == m_startChunk ? m_startDoor : ska::Point<int>{ m_grid.originX(c) + m_grid.chunkWidth / 2, m_grid.originY(c) + m_grid.chunkHeight / 2 };
	return biomeAt(middle) != 4;
}

std::vector<std::string> WorldStreamer::envoysIn(const int left, const int top, const int right, const int bottom) {
	auto out = std::vector<std::string>{};
	if (!m_seed || !m_grid.single.empty()) {
		return out;
	}
	const auto from = m_grid.at(left, top);
	const auto to = m_grid.at(right, bottom);
	for (auto y = from.y; y <= to.y; y++) {
		for (auto x = from.x; x <= to.x; x++) {
			const auto c = chunks::Coordinates{ x, y };
			if (m_grid.contains(c) && envoyIn(c)) {
				out.push_back(m_grid.name(c));
			}
		}
	}
	return out;
}

int WorldStreamer::rollOf(const chunks::Coordinates c) const {
	// (The chunk of the first village : an envoy, always ; nothing else hidden there)
	if (c == m_startChunk) {
		return 23;
	}
	return static_cast<int>(worldgen::H01(c.x, c.y, *m_seed + 930) * 10000);
}

int WorldStreamer::lookAt(const int x, const int y) {
	// (Its biome, or its variant in its land of the borders, as the generator : worldgen::Infinite::setLands)
	const auto& kinds = worldgen::BiomeKinds();
	auto kind = m_heights->baseBiome(x, y);
	if (kinds.hasVariants() && m_borders != nullptr) {
		const auto land = m_borders->landAt(x, y);
		kind = kinds.variant(kind, land == borders::PaperLand() ? -1 : static_cast<int>(land));
	}
	return static_cast<int>(kinds[kind].look);
}

int WorldStreamer::biomeAt(const ska::Point<int> block) {
	if (!m_seed || !m_grid.single.empty() || m_heights == nullptr) {
		return -1;
	}
	// (A peak : the snows, its wild chromis and its battles, Data/Battle/encounters.miniska habitat, backdrop.miniska ; its water is ice, always
	// the winter there)
	if (peakAt(block.x, block.y) >= 0) {
		return 2;
	}
	// (A biome of the data : the drawn biome it is, a pack's heath a meadow ; 4 the sea)
	return m_heights->continent(block.x, block.y) < 0.4 ? 4 : static_cast<int>(lookAt(block.x, block.y));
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
		return static_cast<chunks::MapGround>(worldgen::BiomeKinds()[plan.baseBiome(x, y)].look);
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
		return static_cast<chunks::MapGround>(lookAt(x, y));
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
	// (The moat of an island : deep, its ford shallow, whatever the terrain ; its shores lowered as the generator does, Infinite::landHeight)
	auto shore = -1.;
	auto shoreFord = false;
	if (m_borders != nullptr && m_borders->hasMoats()) {
		auto ford = false;
		const auto water = m_borders->waterAt(x, y, ford);
		if (water >= 1.) {
			return ford ? chunks::Depth::Shallow : chunks::Depth::Deep;
		}
		shore = water;
		shoreFord = ford;
	}
	auto moat = m_moats.find(region);
	if (moat == m_moats.end()) {
		auto in = ska::Assets::stream(WorldDirectory() + dungeon::MoatFile(region.first, region.second));
		auto at = ska::Point<int>{};
		moat = m_moats.emplace(region, in >> at.x >> at.y ? std::optional{ at } : std::nullopt).first;
	}
	if (moat->second) {
		const auto dx = x - moat->second->x, dy = y - moat->second->y, d = dx * dx + dy * dy;
		if (d <= dungeon::MoatWater * dungeon::MoatWater + dungeon::MoatWater) {
			return d <= dungeon::MoatIsland * dungeon::MoatIsland + dungeon::MoatIsland ? chunks::Depth::Land : chunks::Depth::Shallow;
		}
	}
	auto height = m_heights->landHeight(x, y);
	if (shore > 0.) {
		const auto w = worldgen::Smooth(shore);
		height = std::min(height, height * (1. - w) + (shoreFord ? 0.375 : 0.30) * w);
	}
	if (height >= 0.40) {
		return chunks::Depth::Land;
	}
	// (The ford up its shores : shallow to the dry ground, the summer dries all of it)
	if (shore > 0. && shoreFord) {
		return chunks::Depth::Shallow;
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

std::vector<std::string> WorldStreamer::unmade() const {
	auto result = std::vector<std::string>{};
	for (const auto& [c, chunk] : m_chunks) {
		if (m_world.chunkScriptsPending({ c.x, c.y })) {
			result.push_back(chunk->name);
		}
	}
	return result;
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
	m_streaming.loadAround(block.x, block.y);
	settings(block);
	return block;
}

bool WorldStreamer::prepare(const std::string& map, const ska::Point<int> localBlock) {
	const auto chunk = chunks::Parse(map);
	// (A room, a dungeon : there already. No worker to wait for : written as it is entered)
	auto* generator = chunk && m_generator != nullptr && m_generator->folder() == WorldDirectory() && worldgen::InfiniteSeed(WorldDirectory()) ? m_generator.get() : nullptr;
	const auto grid = chunks::Grid{ worldgen::WorldChunks, worldgen::WorldChunks, worldgen::Chunk, worldgen::Chunk, {} };
	return m_streaming.await(generator, grid, chunk ? chunk->x * worldgen::Chunk + localBlock.x : 0, chunk ? chunk->y * worldgen::Chunk + localBlock.y : 0);
}

void WorldStreamer::leave() {
	m_streaming.leave();
}

// The chunks come and leave as the engine says (ska::streaming::ChunkStreamer) : what is not written yet is bare paper
// meanwhile (paperKind 4), the trainer kept out of it (present)
void WorldStreamer::update(const ska::Point<int> block) {
	if (m_heights != nullptr) {
		m_heights->release(3000);
	}
	m_streaming.update(block.x, block.y);
	settings(block);
}

void WorldStreamer::request(const std::uint64_t id, const chunks::Coordinates c) {
	auto wanted = 0U;
	if (const auto seasons = seasonsOf(c); seasons) {
		wanted |= 1U << static_cast<unsigned int>(seasons->base);
		for (const auto& o : seasons->over) {
			wanted |= 1U << static_cast<unsigned int>(o.season);
		}
	}
	m_queue->request(id, pathsOf(c), wanted);
}

std::optional<std::pair<std::uint64_t, chunks::Images>> WorldStreamer::prepared() {
	if (auto done = m_queue->poll()) {
		return std::make_pair(done->id, std::move(done->images));
	}
	return std::nullopt;
}

chunks::Images WorldStreamer::read(const chunks::Coordinates c) {
	return chunks::Decode(chunks::Read(pathsOf(c)));
}

ska::streaming::ChunkGeneration* WorldStreamer::generation() {
	return generating() ? m_generator.get() : nullptr;
}

// (A region after the other)
void WorldStreamer::order(const std::vector<chunks::Coordinates>::iterator first, const std::vector<chunks::Coordinates>::iterator last) {
	ByRegion(first, last);
}

void WorldStreamer::writtenAtOnce(const chunks::Coordinates c, const std::chrono::milliseconds time) {
	SLOG(ska::LogLevel::Info) << "Chunk " << m_grid.name(c) << " written at once in " << time.count() << " ms";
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
		// (No village near the moat of an island : the villages of the world written, Generation/InfiniteFiles)
		if (m_borders != nullptr && m_borders->hasMoats()) {
			infinite.setVillageMoat([edges = m_borders.get()](int x, int y, bool& ford) { return edges->moatAt(x, y, ford); });
		}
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
		m_atelierMap = mapnames::Chunk(worldgen::FloorDiv(m_atelier.x, worldgen::Chunk), worldgen::FloorDiv(m_atelier.y + 1, worldgen::Chunk));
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
		return edges->landAt(x, y) != borders::PaperLand();
	}
	// (A crossing that needs more than one tint, between two lands, out of them : paper still ; the Etudes are their own blocks)
	const auto& crossing = edges->plan().crossings[static_cast<std::size_t>(k)];
	return OneTint(crossing) || !borders::EtudeOf(crossing).empty();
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
	const auto c = chunks::Coordinates{ worldgen::FloorDiv(x, units::ChunkBlocks), worldgen::FloorDiv(y, units::ChunkBlocks) };
	const auto found = m_chunks.find(c);
	return found == m_chunks.end() || found->second == nullptr || found->second->paper.kind.empty() ? nullptr : &found->second->paper;
}

int WorldStreamer::paperKind(const int x, const int y) const {
	// (Its chunk not there yet, still being written : a page not drawn yet, bare paper rather than black)
	if (m_seed && m_grid.single.empty() && m_chunks.count(m_grid.at(x, y)) == 0) {
		return 4;
	}
	const auto* paper = paperOf(x, y);
	return paper == nullptr ? 0 : paper->kind[static_cast<std::size_t>(worldgen::FloorMod(y, units::ChunkBlocks) * units::ChunkBlocks + worldgen::FloorMod(x, units::ChunkBlocks))];
}

int WorldStreamer::paperAlpha(const int x, const int y, const int i, const int j) const {
	const auto* paper = paperOf(x, y);
	if (paper == nullptr) {
		return 255;
	}
	const auto lx = worldgen::FloorMod(x, units::ChunkBlocks), ly = worldgen::FloorMod(y, units::ChunkBlocks);
	return paper->alpha[(static_cast<std::size_t>(ly * PaperParts + j) * units::ChunkBlocks + lx) * PaperParts + i];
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
	const auto atelier = name == mapnames::Room(m_atelier.x, m_atelier.y);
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
	} else if (mapnames::IsRoom(name)) {
		auto kind = std::string{ atelier ? "atelier" : "house" };
		auto events = ska::Assets::stream(directory + "/" + name + "E.txt");
		for (auto line = std::string{}; !atelier && std::getline(events, line);) {
			if (line.find("nurse") != std::string::npos) {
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
	const auto unmade = m_world.chunkScriptsPending({ c.x, c.y });
	m_entities.leave(found->second->name, blocksOf(c));
	if (unmade) {
		m_entities.unmade(found->second->name);
		SLOG_STATIC(ska::LogLevel::Info, WorldStreamer) << "Chunk " << found->second->name << " left before its events ran : they run when it comes again";
	}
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

