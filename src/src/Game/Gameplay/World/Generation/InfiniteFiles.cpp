#include <iostream>
#include <array>
#include <cmath>
#include <functional>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <stdexcept>
#include "InfiniteFiles.h"
#include "City.h"
#include <cstdio>
#include "../Borders/Borders.h"
#include "Png.h"
#include "../Dungeon/DungeonFiles.h"
#include "../Dungeon/Moat.h"
#include "../Dungeon/LakeCave.h"
#include "../Dungeon/Croquis.h"
#include "../Dungeon/Cave.h"
#include "Climb.h"
#include "Noise.h"
#include "../MapNames.h"
#include "Base/IO/Assets.h"

namespace fs = std::filesystem;

namespace {
	// The rest of a line, its spaces before trimmed
	std::string Rest(std::istream& in) {
		auto rest = std::string{};
		std::getline(in, rest);
		const auto first = rest.find_first_not_of(' ');
		return first == std::string::npos ? std::string{} : rest.substr(first);
	}

	// An event of a thing of an Etude, its marks replaced : $k the crossing, $x $y its block in the world
	std::string ThingEvent(std::string line, const int k, const worldgen::Block& at) {
		for (const auto& [mark, value] : { std::pair<std::string, int>{ "$k", k }, { "$x", at.first }, { "$y", at.second } }) {
			for (auto i = line.find(mark); i != std::string::npos; i = line.find(mark, i)) {
				line.replace(i, mark.size(), std::to_string(value));
			}
		}
		return line;
	}

	// The regions kept at once (a region built : its plan, its tiles, its images, about 40 MB)
	constexpr std::size_t KeptRegions = 2;
	// The caches of the infinite world forgotten past this many values (pure functions : computed again when asked)
	constexpr std::size_t CacheMax = 1500000;
}

struct worldgen::InfiniteWriter::Data {
	Shapes shapes;
	std::vector<RoomTemplate> templates;
	std::unique_ptr<Atlas> atlas;
	RgbImage corr;
	SpawnTable spawns;
};

struct worldgen::InfiniteWriter::Built {
	int rx = 0, ry = 0;
	std::unique_ptr<RegionBuilder> plan;
	std::unique_ptr<World> world;
	std::unique_ptr<TileImages> images;
	// Its dungeon, when it has one
	std::optional<dungeon::Site> dungeon;
	// The small dungeons of the lands whose place is in the region (dungeon::Places::smalls)
	std::vector<dungeon::Site> smalls;
	// The Croquis of the region (the first one : the region of the start ; one in each land : the region where the valley comes in) : their
	// id, where their canvas stands
	std::vector<std::pair<int, Block>> croquis;
	// Its thickets of brambles (Levels/bramble.miniska) : their middle
	std::vector<Block> thickets;
	// Its cracked boulders (Levels/boulder.miniska) : the block of the face of the cliff they seal
	std::vector<Block> boulders;
	// Its fossil in the face of a cliff (Levels/fossil.miniska face : dug with the trowel and a Sol), none
	std::optional<Block> fossil;
	// Its updraft (Levels/glide.miniska : the block of its face, the block of the terrace above), its dark burrow (Levels/burrow.miniska), its
	// standing stone (Levels/spirit.miniska) ; none
	std::optional<std::pair<Block, Block>> updraft;
	std::optional<Block> burrow;
	std::optional<Block> stone;
	// Its neutral structure of the region (Levels/structure.miniska : mine, tour, champignons, epave, serre ; the castles of the lands are
	// dungeon::Places::neutrals) ; none
	std::optional<std::pair<std::string, Block>> structure;
	// The summit of its peak (Levels/peak.miniska : its cairn), its land ; none
	std::optional<std::pair<Block, int>> summit;
	// Its neutral structures (dungeon::Places::neutrals) : the land, which one (0 the outpost, 1 the camp), where it stands
	std::vector<std::tuple<int, int, Block>> neutrals;
	// What the hooks of the packs placed (Hooks.h) : the block, its event line (its marks replaced in write)
	std::vector<std::pair<Block, std::string>> hooked;
};

std::optional<std::int64_t> worldgen::InfiniteSeed(const std::string& folder) {
	auto in = ska::Assets::stream((fs::path{ folder } / InfiniteFile).string());
	auto line = std::string{};
	while (std::getline(in, line)) {
		if (line.rfind("seed=", 0) == 0) {
			return std::stoll(line.substr(5));
		}
	}
	return std::nullopt;
}

namespace {
	// A dungeon stands this many blocks from the paper at least (its plaza, its tree)
	constexpr double AwayFromPaper = 6.;
}

bool worldgen::InfiniteWriter::pitAt(const int x, const int y) const {
	for (const auto& r : m_places.rings(*m_plain)) {
		if (dungeon::Places::PitAt(r, x, y, m_seed) != 0) {
			return true;
		}
	}
	return false;
}

worldgen::InfiniteWriter::InfiniteWriter(std::int64_t seed, std::string folder, std::string worldPath, Resources resources) :
	m_seed(seed), m_folder(std::move(folder)), m_worldPath(std::move(worldPath)), m_resources(std::move(resources)),
	m_world(std::make_unique<Infinite>(seed)), m_plain(std::make_unique<Infinite>(seed)) {
	// The level its zones start from (the Tomes : Gameplay/Data/Tomes.h writes it in a new world's folder ; none : 0)
	if (const auto text = ska::Assets::read((fs::path{ m_folder } / "tome.txt").string())) {
		auto in = std::istringstream{ *text };
		for (auto line = std::string{}; std::getline(in, line);) {
			if (line.rfind("baseline=", 0) == 0) {
				const auto baseline = std::max(0, std::atoi(line.c_str() + 9));
				m_world->setBaseline(baseline);
				m_plain->setBaseline(baseline);
			}
		}
	}
}

worldgen::InfiniteWriter::~InfiniteWriter() = default;

void worldgen::InfiniteWriter::prepare() {
	if (m_data != nullptr) {
		return;
	}
	// The way on foot to a cave, known before any region is built
	// (Looked for once, kept in the world)
	const auto fordFile = (fs::path{ m_folder } / "ford.txt").string();
	{
		auto in = ska::Assets::stream(fordFile);
		auto ford = dungeon::Ford{};
		auto count = std::size_t{ 0 };
		if (in >> ford.region.first >> ford.region.second >> ford.end.first >> ford.end.second >> ford.water >> count) {
			for (auto key = std::uint64_t{ 0 }; in >> key;) {
				ford.sand.insert(key);
			}
			if (ford.sand.size() == count) {
				m_ford = std::move(ford);
			}
		}
	}
	// The borders of the painted world : the village of the start may be another one (World/Borders), before anything asks for it
	fs::create_directories(fs::path{ m_folder });
	if (const auto plan = borders::LoadOrFit(m_folder, *m_plain)) {
		m_world->setStart(plan->village);
		m_borders = std::make_unique<borders::Borders>(*plan, m_seed);
		// (The variants of the biomes in the lands : by the numbers of borders::Land, the paper none)
		if (BiomeKinds().hasVariants()) {
			m_world->setLands([edges = m_borders.get()](int x, int y) {
				const auto land = edges->landAt(x, y);
				return land == borders::PaperLand() ? -1 : static_cast<int>(land);
			});
			// (The capitals of the lands : their cities)
			m_world->setLandMiddles([edges = m_borders.get()](int land) { return edges->middleOf(static_cast<borders::Land>(land)); });
		}
	}
	// (The moats of the islands : the land lowered under their water, the roads around it ; the plain world as it is, its places off them)
	if (m_borders != nullptr && m_borders->hasMoats()) {
		m_world->setLandMoat([edges = m_borders.get()](int x, int y, bool& ford) { return edges->waterAt(x, y, ford); });
		m_world->setFordWay([edges = m_borders.get()](int x, int y) { return edges->fordWay(x, y); }, m_borders->fordEnds());
		m_plain->setVillageMoat([edges = m_borders.get()](int x, int y, bool& ford) { return edges->moatAt(x, y, ford); });
	}
	m_places = dungeon::Places{ *m_plain, m_borders.get() };
	const auto kept = m_ford.has_value();
	if (!kept) {
		m_ford = dungeon::FindFord(*m_plain, m_places).value_or(dungeon::Ford{});
	}
	m_world->setFord(m_ford->sand);
	m_world->setMoats([this](int rx, int ry) { return dungeon::MoatOf(*m_plain, m_places, rx, ry); });
	// (The peaks rise : World/Dungeon/Places, the summit of the plan)
	m_world->setPeaks([this](int rx, int ry) { return m_places.peakOf(*m_plain, rx, ry); });
	m_world->setLake(m_places.lake());
	m_dungeons = dungeon::LoadCatalog(m_resources.dungeons);
	auto data = std::make_unique<Data>();
	const auto root = m_resources.root + "/Worldgen";
	auto shapesFile = ska::Assets::stream(root + "/shapes.txt");
	auto index = ska::Assets::stream(root + "/tiles.txt");
	if (!shapesFile || !index) {
		throw std::runtime_error{ "worldgen : no " + root + "/shapes.txt or tiles.txt" };
	}
	data->shapes = Shapes::Parse(shapesFile);
	data->templates = LoadRoomTemplates(root + "/rooms");
	data->atlas = LoadAtlas(root);
	data->corr = ReadPng(m_resources.root + "/Chipsets/corr.png");
	data->spawns = LoadSpawns(m_resources.spawns);
	m_data = std::move(data);
	fs::create_directories(fs::path{ m_folder } / "Chipsets");
	if (!kept) {
		auto out = std::ofstream{ fordFile };
		out << m_ford->region.first << " " << m_ford->region.second << " " << m_ford->end.first << " " << m_ford->end.second << " " << m_ford->water << " " << m_ford->sand.size() << "\n";
		for (const auto key : m_ford->sand) {
			out << key << "\n";
		}
	}
	auto out = std::ofstream{ (fs::path{ m_folder } / InfiniteFile).string() };
	out << "[World]\nseed=" << m_seed << "\nchunks=" << WorldChunks << "\n";
}

worldgen::Start worldgen::InfiniteWriter::start() {
	if (!m_start) {
		const auto [i, j] = m_world->start();
		const auto* v = m_world->village(i, j);
		const auto [tx, ty] = v != nullptr ? v->v.center : Block{ Center, Center };
		const auto cx = tx / Chunk;
		const auto cy = ty / Chunk;
		m_start = Start{ mapnames::Chunk(cx, cy), tx - cx * Chunk, ty - cy * Chunk + 1 };
	}
	return *m_start;
}

void worldgen::InfiniteWriter::spawn(Start& start) {
	const auto [i, j] = m_world->start();
	if (const auto* v = m_world->village(i, j); v != nullptr) {
		const auto [x, y] = AtelierDoor(v->v);
		// (Right in front of it, where its way out leads)
		const auto cx = x / Chunk;
		const auto cy = (y + 1) / Chunk;
		start.spawnMap = mapnames::Chunk(cx, cy);
		start.spawnX = x - cx * Chunk;
		start.spawnY = y + 1 - cy * Chunk;
	}
}

bool worldgen::InfiniteWriter::written(int cx, int cy) const {
	const auto name = mapnames::Chunk(cx, cy);
	// (its last file : a chunk being written, or left half written, is not)
	return fs::exists(fs::path{ m_folder } / name / "scripts.data");
}

const worldgen::World& worldgen::InfiniteWriter::regionWorld(int rx, int ry) {
	return *region(rx, ry).world;
}

worldgen::InfiniteWriter::Built& worldgen::InfiniteWriter::region(int rx, int ry) {
	for (auto it = m_regions.begin(); it != m_regions.end(); ++it) {
		if ((*it)->rx == rx && (*it)->ry == ry) {
			m_regions.splice(m_regions.begin(), m_regions, it);
			return *m_regions.front();
		}
	}
	prepare();
	if (m_world->cached() > CacheMax) {
		m_world->forget();
		m_plain->forget();
	}
	while (m_regions.size() >= KeptRegions) {
		m_regions.pop_back();
	}
	auto built = std::make_unique<Built>();
	built->rx = rx;
	built->ry = ry;
	checkStop();
	built->plan = std::make_unique<RegionBuilder>(*m_world, rx, ry);
	checkStop();
	const auto [vi, vj] = m_world->start();
	if (const auto* village = m_world->village(vi, vj); village != nullptr) {
		built->plan->setAtelier(AtelierDoor(village->v));
	}
	// (The moats that can be in its window : their islands, their stones)
	auto clear = std::vector<std::pair<int, int>>{};
	for (auto j = -1; j <= 1; j++) {
		for (auto i = -1; i <= 1; i++) {
			if (const auto middle = m_world->moatOf(rx + i, ry + j); middle) {
				for (auto dy = -dungeon::MoatIsland; dy <= dungeon::MoatIsland; dy++) {
					for (auto dx = -dungeon::MoatIsland; dx <= dungeon::MoatIsland; dx++) {
						clear.emplace_back(middle->first + dx, middle->second + dy);
						clear.emplace_back(middle->first + dx / 2, middle->second + dungeon::MoatWater + 2 + dy / 4);
					}
				}
			}
		}
	}
	// (The white tower : the middle of its Blank island cleared, its plaza there : dungeon::SiteOf)
	if (const auto& white = m_places.white(); white && std::abs(RegionOf(white->first, white->second).first - rx) <= 1 && std::abs(RegionOf(white->first, white->second).second - ry) <= 1) {
		for (auto dy = -20; dy <= 14; dy++) {
			for (auto dx = -16; dx <= 16; dx++) {
				clear.emplace_back(white->first + dx, white->second + dy);
			}
		}
	}
	// (A blank hole : its middle cleared, its heart reached)
	for (auto j = -1; j <= 1; j++) {
		for (auto i = -1; i <= 1; i++) {
			if (const auto hole = m_places.hole(*m_plain, rx + i, ry + j)) {
				for (auto dy = -dungeon::HoleCore - 2; dy <= dungeon::HoleCore + 2; dy++) {
					for (auto dx = -dungeon::HoleCore - 2; dx <= dungeon::HoleCore + 2; dx++) {
						clear.emplace_back(hole->first + dx, hole->second + dy);
					}
				}
			}
		}
	}
	// (The frozen lake : its islet, its stone)
	if (const auto& lake = m_places.lake(); lake && std::abs(RegionOf(lake->middle.first, lake->middle.second).first - rx) <= 1 && std::abs(RegionOf(lake->middle.first, lake->middle.second).second - ry) <= 1) {
		for (auto dy = -lake->island; dy <= lake->island; dy++) {
			for (auto dx = -lake->island; dx <= lake->island; dx++) {
				clear.emplace_back(lake->middle.first + dx, lake->middle.second + dy);
				clear.emplace_back(lake->middle.first + dx / 2, lake->middle.second + lake->water + 2 + dy / 4);
			}
		}
	}
	// (The ring of a peak, its stream and its pit : nothing on them, an item, a sign, an updraft would stand in its band ; the game draws them,
	// WorldStreamer::stageRing)
	for (const auto& v : m_places.rings(*m_plain)) {
		const auto reach = dungeon::Places::RingReach(v) + 2;
		const auto home = RegionOf(v.summit.first, v.summit.second);
		if (v.radius == 0 || std::abs(home.first - rx) > 1 || std::abs(home.second - ry) > 1) {
			continue;
		}
		for (auto dy = -reach; dy <= reach; dy++) {
			for (auto dx = -reach; dx <= reach; dx++) {
				const auto x = v.summit.first + dx, y = v.summit.second + dy;
				if (dungeon::Places::BandAt(v, x, y, m_seed) || dungeon::Places::StreamAt(v, x, y, m_seed) || dungeon::Places::PitAt(v, x, y, m_seed) != 0) {
					clear.emplace_back(x, y);
				}
			}
		}
	}
	built->plan->setClear(clear);
	// The hooks of the packs (Hooks.h) asked what they place : their ruins built with the region (World::placeRemains), their events after it
	if (!m_hooksMade) {
		m_hooksMade = true;
		m_hooks = MakeRegionHooks();
	}
	for (const auto& error : CityErrors()) {
		std::cerr << "Cities : " << error << "\n";
	}
	for (const auto& error : VillageErrors()) {
		std::cerr << "Villages : " << error << "\n";
	}
	auto hooked = std::vector<HookPlace>{};
	if (m_hooks != nullptr) {
		auto asked = HookRegion{};
		asked.rx = rx;
		asked.ry = ry;
		asked.seed = m_seed;
		// (A world whose borders were refused : all of it the Beyond, no ford)
		asked.land = m_borders != nullptr ? LandName(static_cast<int>(m_borders->landAt(rx * Region + Region / 2, ry * Region + Region / 2)))
			: LandName(borders::BeyondNumber);
		for (const auto& v : m_places.rings(*m_plain)) {
			const auto cx = static_cast<int>(std::floor(v.pit.first)), cy = static_cast<int>(std::floor(v.pit.second));
			if (v.radius > 0 && v.kind.pit > 0. && RegionOf(cx, cy) == Cell2{ rx, ry }) {
				asked.pit = { cx - rx * Region, cy - ry * Region, v.kind.pitReach };
			}
		}
		for (const auto& f : m_borders != nullptr ? m_borders->ringFords() : std::vector<borders::Borders::RingFord>{}) {
			asked.fords.push_back(LandName(static_cast<int>(f.land)) + " " + std::to_string(f.index) + " " + std::to_string(f.in.first - rx * Region) + " "
				+ std::to_string(f.in.second - ry * Region) + " " + std::to_string(f.out.first - rx * Region) + " " + std::to_string(f.out.second - ry * Region));
		}
		for (auto j = 0; j < RegionChunks; j++) {
			for (auto i = 0; i < RegionChunks; i++) {
				asked.kinds.emplace_back(BiomeKinds()[m_world->biome((rx * RegionChunks + i) * Chunk + Chunk / 2, (ry * RegionChunks + j) * Chunk + Chunk / 2)].name);
			}
		}
		hooked = m_hooks->place(asked);
		for (const auto& error : m_hooks->errors()) {
			std::cerr << "Region hooks : " << error << "\n";
		}
		auto ruins = std::vector<HookRuin>{};
		for (const auto& place : hooked) {
			if (place.ruin) {
				auto ruin = *place.ruin;
				ruin.x += rx * Region;
				ruin.y += ry * Region;
				for (auto& [x, y] : ruin.path) {
					x += rx * Region;
					y += ry * Region;
				}
				ruins.push_back(std::move(ruin));
			}
		}
		built->plan->setRuins(std::move(ruins));
	}
	built->world = built->plan->build(m_data->shapes, m_data->templates);
	checkStop();
	// Its dungeon (its moat : its entrance stands on its island ; without one : at the end of the ford). Around it nothing grows : built
	// again, the place cleared
	const auto moat = m_world->moatOf(rx, ry);
	{
		// (The white tower : on its Blank island, near its middle)
		const auto white = m_places.whiteRegion() == std::pair<int, int>{ rx, ry };
		const auto near = white ? m_places.white() : moat ? moat : m_ford && m_ford->water > 0 && m_ford->region == std::pair<int, int>{ rx, ry } ? std::optional{ m_ford->end } : std::nullopt;
		const auto from = start();
		const auto at = from.map.find('_', 2);
		built->dungeon = dungeon::SiteOf(*m_dungeons, *m_world, *built->world, m_places, rx, ry, { std::stoi(from.map.substr(2, at - 2)) * Chunk + from.x, std::stoi(from.map.substr(at + 1)) * Chunk + from.y }, near,
			[this](int x, int y) { return m_borders == nullptr || m_borders->paperAt(x + 0.5, y + 0.5) < -AwayFromPaper; });
		// (The white tower : the last of all)
		if (built->dungeon && white) {
			constexpr auto WhiteLevel = 60;
			built->dungeon->place.level = std::max(built->dungeon->place.level, WhiteLevel);
		}
		if (built->dungeon && !moat) {
			const auto around = dungeon::Surroundings(*built->dungeon);
			clear.insert(clear.end(), around.begin(), around.end());
			built->plan->setClear(clear);
			built->world = built->plan->build(m_data->shapes, m_data->templates);
		}
	}
	// Its small dungeons (the lands : two each, Places::smalls), their place cleared the same way
	if (m_borders != nullptr) {
		auto cleared = false;
		for (auto land = 0; land < borders::LandCount(); land++) {
			for (auto which = 0; which < 2; which++) {
				const auto& small = m_places.smalls(*m_world)[static_cast<std::size_t>(land)][static_cast<std::size_t>(which)];
				if (!dungeon::Places::SmallBuilt(land, which) || !small || RegionOf(small->entrance.first, small->entrance.second) != Cell2{ rx, ry }) {
					continue;
				}
				const auto site = dungeon::SmallSiteOf(*m_dungeons, *m_world, *built->world, m_places, land, which, [this, land](int x, int y) {
					return m_borders->paperAt(x + 0.5, y + 0.5) < -AwayFromPaper && m_borders->landAt(x, y) == static_cast<borders::Land>(land);
				});
				if (site) {
					const auto around = dungeon::Surroundings(*site);
					clear.insert(clear.end(), around.begin(), around.end());
					built->smalls.push_back(*site);
					cleared = true;
				}
			}
		}
		// The small dungeon of the valley (the region of the start) : its door where the first Croquis was, a short walk from the village ; the
		// Croquis in its rest room (dungeon::Write)
		{
			const auto from = start();
			const auto at = from.map.find('_', 2);
			const auto home = std::pair<int, int>{ std::stoi(from.map.substr(2, at - 2)) * Chunk + from.x, std::stoi(from.map.substr(at + 1)) * Chunk + from.y };
			const auto away = [this](int x, int y) { return m_borders->paperAt(x + 0.5, y + 0.5) < -AwayFromPaper; };
			if (RegionOf(home.first, home.second) == Cell2{ rx, ry }) {
				if (const auto near = dungeon::CroquisSite(*built->world, m_seed, rx, ry, home, away)) {
					if (const auto site = dungeon::ValleySiteOf(*m_dungeons, *m_world, *built->world, *near, away)) {
						const auto around = dungeon::Surroundings(*site);
						clear.insert(clear.end(), around.begin(), around.end());
						built->smalls.push_back(*site);
						cleared = true;
					}
				}
			}
		}
		// The ice cave of a massif of the Beyond, of a peak of a land whose kind has one : its crevasse in the snow near its summit, in the region
		// of its top
		if (const auto massif = m_places.iceCaveAt(*m_world, rx, ry); massif >= 0) {
			if (const auto top = m_places.summitOf(*m_world, rx, ry); top && RegionOf(top->first, top->second) == Cell2{ rx, ry }) {
				const auto snowy = [this, massif](int x, int y) {
					return m_borders->landAt(x, y) == static_cast<borders::Land>(massif) && m_borders->paperAt(x + 0.5, y + 0.5) < -AwayFromPaper;
				};
				// (Below it, else beside it, above it, nearer : the first open ground of its region)
				for (const auto& [dx, dy] : { Block{ 0, 20 }, Block{ 20, 0 }, Block{ -20, 0 }, Block{ 0, -20 }, Block{ 0, 10 }, Block{ 10, 0 }, Block{ -10, 0 }, Block{ 0, -10 } }) {
					const auto near = Block{ top->first + dx, top->second + dy };
					if (RegionOf(near.first, near.second) != Cell2{ rx, ry }) {
						continue;
					}
					if (const auto site = dungeon::IceSiteOf(*m_dungeons, *m_world, *built->world, rx, ry, near, snowy)) {
						const auto around = dungeon::Surroundings(*site);
						clear.insert(clear.end(), around.begin(), around.end());
						built->smalls.push_back(*site);
						cleared = true;
						break;
					}
				}
			}
		}
		// Its neutral structures : open ground near their place (a structure, the way around it), in the region, the nearest first ; the lands'
		// and the valley's (land borders::ValleyNumber : borders::Valley())
		for (const auto land : borders::LandsAndValley()) {
			for (auto k = 0; k < dungeon::Places::Neutrals; k++) {
				const auto& place = land < borders::LandCount() ? m_places.neutrals(*m_world)[static_cast<std::size_t>(land)][static_cast<std::size_t>(k)]
					: m_places.valleyNeutrals(*m_world)[static_cast<std::size_t>(k)];
				if (!place || RegionOf(place->first, place->second) != Cell2{ rx, ry }) {
					continue;
				}
				// (Near it, else farther : the valley's are chosen on dry ground, not knowing its woods)
				auto best = std::optional<std::tuple<double, int, int>>{};
				for (const auto Near : { 18, 40 }) {
					if (best) {
						break;
					}
					for (auto y = place->second - Near; y <= place->second + Near; y++) {
						for (auto x = place->first - Near; x <= place->first + Near; x++) {
							if (RegionOf(x, y) != Cell2{ rx, ry } || FloorMod(x, Chunk) < 4 || FloorMod(x, Chunk) > Chunk - 5 || FloorMod(y, Chunk) < 4 || FloorMod(y, Chunk) > Chunk - 5
								|| m_borders->landAt(x, y) != static_cast<borders::Land>(land) || m_borders->paperAt(x + 0.5, y + 0.5) > -AwayFromPaper) {
								continue;
							}
							const auto rated = std::make_tuple(std::hypot(x - place->first, y - place->second) / Near + H01(x, y, m_seed + 735) * 0.5, y, x);
							if (best && !(rated < *best)) {
								continue;
							}
							auto ok = true;
							for (auto j = -3; j <= 2 && ok; j++) {
								for (auto i = -3; i <= 3 && ok; i++) {
									ok = built->world->walk(x + i, y + j) && built->world->taken().count({ x + i, y + j }) == 0;
								}
							}
							if (ok) {
								best = rated;
							}
						}
					}
				}
				if (!best) {
					continue;
				}
				const auto x = std::get<2>(*best), y = std::get<1>(*best);
				for (auto j = -4; j <= 3; j++) {
					for (auto i = -4; i <= 4; i++) {
						clear.emplace_back(x + i, y + j);
					}
				}
				built->neutrals.emplace_back(land, k, Block{ x, y });
				cleared = true;
			}
		}
		// The way up a peak : on its ground alone, by walks and climbs (its stairs iced), what stands there cut along it (Generation/Climb WayUp)
		if (m_places.peakAt(*m_world, rx, ry) >= 0) {
			const auto& stairs = built->world->terrain().stairs();
			const auto big = m_places.peakAt(*m_world, rx, ry) == static_cast<int>(borders::Beyond());
			for (const auto& [x, y] : WayUp(built->world->terrain(), rx, ry, *m_places.summitOf(*m_world, rx, ry), [&](int x, int y) { return stairs.count({ x, y }) > 0 || pitAt(x, y); }, big ? BigClimbMargin : ClimbMargin)) {
				for (const auto& [dx, dy] : { Block{ 0, 0 }, Block{ 1, 0 }, Block{ -1, 0 }, Block{ 0, 1 }, Block{ 0, -1 } }) {
					clear.emplace_back(x + dx, y + dy);
				}
				cleared = true;
			}
		}
		if (cleared) {
			built->plan->setClear(clear);
			built->world = built->plan->build(m_data->shapes, m_data->templates);
		}
	}
	checkStop();
	built->images = std::make_unique<TileImages>(*m_data->atlas, built->world->tiles());
	checkStop();
	// The rooms of the region (their doors are in its chunks : entered once one of them is written)
	const auto chipset = "chipset_rooms_" + std::to_string(rx) + "_" + std::to_string(ry);
	if (!fs::exists(fs::path{ m_folder } / "Chipsets" / (chipset + ".png"))) {
		WriteRegionRooms(*built->world, *built->images, m_data->corr, m_resources.root + "/Chipsets/tile_scripts", m_folder, m_worldPath, chipset);
	}
	// (Its moat : the seasons read it, WorldStreamer)
	if (moat) {
		auto out = std::ofstream{ (fs::path{ m_folder } / dungeon::MoatFile(rx, ry)).string() };
		out << moat->first << " " << moat->second << "\n";
	}
	if (built->dungeon) {
		dungeon::Write(*built->dungeon, m_data->corr, m_folder);
		// (The white tower : which one it is, Graphic/GUI/Landmarks)
		if (m_places.whiteRegion() == Cell2{ rx, ry }) {
			auto out = std::ofstream{ (fs::path{ m_folder } / "white.txt").string() };
			out << built->dungeon->place.id << "\n";
		}
	}
	for (const auto& small : built->smalls) {
		dungeon::Write(small, m_data->corr, m_folder);
	}
	// (Their picture near them, Graphic/GUI/Landmarks : w_poste_<land>, w_campement_<land> ; no light on the edge of the screen : found by
	// walking)
	for (const auto& [land, k, at] : built->neutrals) {
		// (The valley's third : its lookout tower, w_tour_<x>_<y>)
		const auto file = land == borders::ValleyNumber && k == 2 ? "w_tour_" + std::to_string(at.first) + "_" + std::to_string(at.second)
			: (k == 0 ? "w_poste_" : k == 1 ? "w_campement_" : "w_chateau_") + std::to_string(land);
		auto landmark = std::ofstream{ (fs::path{ m_folder } / (file + ".landmark")).string() };
		landmark << at.first << " " << at.second << "\n";
	}
	// The first Croquis (dungeon::WriteFloor its room) : in the region of the start, its canvas a short walk from the village
	{
		const auto from = start();
		const auto at = from.map.find('_', 2);
		const auto home = std::pair<int, int>{ std::stoi(from.map.substr(2, at - 2)) * Chunk + from.x, std::stoi(from.map.substr(at + 1)) * Chunk + from.y };
		const auto away = [this](int x, int y) { return m_borders == nullptr || m_borders->paperAt(x + 0.5, y + 0.5) < -AwayFromPaper; };
		const auto write = [&](const int id, const Block& site) {
			built->croquis.emplace_back(id, site);
			const auto [x, y] = site;
			// (Its way on the edge of the screen until it is painted : Graphic/GUI/Landmarks, w_croquis[_<id>]_done ; the one of a land once
			// that land is open, w_croquis_<id>_open)
			{
				auto landmark = std::ofstream{ (fs::path{ m_folder } / (dungeon::CroquisMap(id) + ".landmark")).string() };
				landmark << x << " " << y << "\n";
			}
			dungeon::WriteFloor(dungeon::CroquisRoom(id, mapnames::Chunk(FloorDiv(x, Chunk), FloorDiv(y + 1, Chunk)), FloorMod(x, Chunk), FloorMod(y + 1, Chunk)),
				"atelier", false, false, m_data->corr, m_folder);
		};
		// (In the small dungeon of the valley when there is one : its light leads to its door, Graphic/GUI/Landmarks ; else its room outdoors)
		const auto valley = std::find_if(built->smalls.begin(), built->smalls.end(), [](const dungeon::Site& small) { return small.place.small == dungeon::ValleySmall(); });
		if (valley != built->smalls.end()) {
			auto landmark = std::ofstream{ (fs::path{ m_folder } / (dungeon::CroquisMap(0) + ".landmark")).string() };
			landmark << valley->x << " " << valley->y << "\n";
		} else if (RegionOf(home.first, home.second) == Cell2{ rx, ry }) {
			if (const auto site = dungeon::CroquisSite(*built->world, m_seed, rx, ry, home, away)) {
				write(0, *site);
			}
		}
		// (The Croquis of a land : in the rest room of its first small dungeon, dungeon::Write)
	}
	// The thickets of brambles (Levels/bramble.miniska : cut with the pruning hook and a Plante) : two at most in a region of the lands and of the
	// Beyond, on open ground (their bushes and a way around them), away from the paper, the places of the region and each other
	if (m_borders != nullptr) {
		auto spots = std::vector<std::tuple<double, int, int>>{};
		const auto hole = m_places.hole(*m_world, rx, ry);
		const auto busy = [&](const int x, const int y) {
			const auto near = [x, y](const int px, const int py, const int d) { return std::abs(px - x) < d && std::abs(py - y) < d; };
			if (built->dungeon && near(built->dungeon->x, built->dungeon->y, 16)) {
				return true;
			}
			for (const auto& small : built->smalls) {
				if (near(small.x, small.y, 14)) {
					return true;
				}
			}
			for (const auto& [land, k, at] : built->neutrals) {
				if (near(at.first, at.second, 14)) {
					return true;
				}
			}
			for (const auto& [id, site] : built->croquis) {
				if (near(site.first, site.second, 10)) {
					return true;
				}
			}
			// (A blank hole : its paper and the ring where the brush does nothing)
			return hole && near(hole->first, hole->second, dungeon::HoleCore + 16);
		};
		for (auto y = ry * Region + 4; y < (ry + 1) * Region - 4; y += 6) {
			for (auto x = rx * Region + 4; x < (rx + 1) * Region - 4; x += 6) {
				if (FloorMod(x, Chunk) < 4 || FloorMod(x, Chunk) > Chunk - 5 || FloorMod(y, Chunk) < 4 || FloorMod(y, Chunk) > Chunk - 5) {
					continue;
				}
				const auto land = m_borders->landAt(x, y);
if (land == borders::Valley() || land == borders::PaperLand() || m_borders->blankAt(x, y) || m_borders->paperAt(x + 0.5, y + 0.5) > -(AwayFromPaper + 4.) || busy(x, y)) {
					continue;
				}
				auto open = true;
				for (auto j = -2; j <= 2 && open; j++) {
					for (auto i = -2; i <= 2 && open; i++) {
						open = built->world->walk(x + i, y + j) && built->world->taken().count({ x + i, y + j }) == 0;
					}
				}
				if (open) {
					spots.emplace_back(H01(x, y, m_seed + 733), x, y);
				}
			}
		}
		std::sort(spots.begin(), spots.end());
		// (A standing stone, one region in two : the last of the open places, far from the thickets)
		if (H01(rx, ry, m_seed + 739) < 0.5 && !spots.empty()) {
			const auto& [roll, x, y] = spots.back();
			built->stone = Block{ x, y };
		}
		constexpr auto Thickets = 2;
		constexpr auto Apart = 80;
		for (const auto& [roll, x, y] : spots) {
			if (static_cast<int>(built->thickets.size()) >= Thickets) {
				break;
			}
			if (built->stone && std::abs(built->stone->first - x) < 30 && std::abs(built->stone->second - y) < 30) {
				continue;
			}
			if (std::none_of(built->thickets.begin(), built->thickets.end(), [x = x, y = y](const Block& b) { return std::abs(b.first - x) < Apart && std::abs(b.second - y) < Apart; })) {
				built->thickets.emplace_back(x, y);
			}
		}
	}
	// The cracked boulders (Levels/boulder.miniska : broken with the hammer and a Combat or a Roche) : two at most in a region of the lands and of
	// the Beyond, each sealing a hollow in the face of a cliff that looks down (a straight face three blocks wide, open ground below it), away
	// from the paper, the places of the region, the thickets and each other
	if (m_borders != nullptr) {
		const auto cliff = [&](const int x, const int y) {
			const auto tile = built->world->tile(Layer::Base, x, y);
			return tile >= 0 && !built->world->walk(x, y) && built->world->tiles().key(tile).find("cliff") != std::string::npos;
		};
		const auto free = [&](const int x, const int y) { return built->world->walk(x, y) && built->world->taken().count({ x, y }) == 0; };
		auto faces = std::vector<std::tuple<double, int, int>>{};
		for (auto y = ry * Region + 4; y < (ry + 1) * Region - 4; y++) {
			for (auto x = rx * Region + 4; x < (rx + 1) * Region - 4; x++) {
				if (FloorMod(x, Chunk) < 2 || FloorMod(x, Chunk) > Chunk - 3 || FloorMod(y, Chunk) < 2 || FloorMod(y, Chunk) > Chunk - 4) {
					continue;
				}
				if (!cliff(x - 1, y) || !cliff(x, y) || !cliff(x + 1, y) || !free(x - 1, y + 1) || !free(x, y + 1) || !free(x + 1, y + 1) || !free(x, y + 2)) {
					continue;
				}
				const auto land = m_borders->landAt(x, y);
				if (land == borders::Valley() || land == borders::PaperLand() || m_borders->blankAt(x, y) || m_borders->paperAt(x + 0.5, y + 0.5) > -(AwayFromPaper + 4.)) {
					continue;
				}
				const auto near = [x = x, y = y](const Block& b, const int d) { return std::abs(b.first - x) < d && std::abs(b.second - y) < d; };
				if ((built->dungeon && near({ built->dungeon->x, built->dungeon->y }, 16))
					|| std::any_of(built->smalls.begin(), built->smalls.end(), [&](const dungeon::Site& site) { return near({ site.x, site.y }, 14); })
					|| std::any_of(built->croquis.begin(), built->croquis.end(), [&](const std::pair<int, Block>& c) { return near(c.second, 10); })
					|| std::any_of(built->thickets.begin(), built->thickets.end(), [&](const Block& b) { return near(b, 12); })
					|| std::any_of(built->neutrals.begin(), built->neutrals.end(), [&](const std::tuple<int, int, Block>& n) { return near(std::get<2>(n), 14); })) {
					continue;
				}
				faces.emplace_back(H01(x, y, m_seed + 734), x, y);
			}
		}
		std::sort(faces.begin(), faces.end());
		constexpr auto Boulders = 2;
		constexpr auto Apart = 80;
		for (const auto& [roll, x, y] : faces) {
			if (static_cast<int>(built->boulders.size()) >= Boulders) {
				break;
			}
			if (std::none_of(built->boulders.begin(), built->boulders.end(), [x = x, y = y](const Block& b) { return std::abs(b.first - x) < Apart && std::abs(b.second - y) < Apart; })) {
				built->boulders.emplace_back(x, y);
			}
		}
		// (A fossil in another face, an updraft, a dark burrow : one region in two each, the last of the dice, away from the boulders and each other)
		auto used = built->boulders;
		const auto another = [&](const double salt) -> std::optional<Block> {
			if (H01(rx, ry, m_seed + static_cast<std::int64_t>(salt)) >= 0.5) {
				return std::nullopt;
			}
			for (auto it = faces.rbegin(); it != faces.rend(); ++it) {
				const auto x = std::get<1>(*it), y = std::get<2>(*it);
				if (std::none_of(used.begin(), used.end(), [x, y](const Block& b) { return std::abs(b.first - x) < 20 && std::abs(b.second - y) < 20; })
					&& (H01(x, y, m_seed + static_cast<std::int64_t>(salt)) < 0.5 || it + 1 == faces.rend())) {
					used.emplace_back(x, y);
					return Block{ x, y };
				}
			}
			return std::nullopt;
		};
		built->fossil = another(736);
		// (The updraft, the dark burrow : at the foot of a cliff seen from below, the terrace above it walked on up to 5 blocks over the foot ; one
		// region in two each, the last of the dice, away from the boulders and each other)
		auto feet = std::vector<std::tuple<double, int, int, int>>{};
		for (auto y = ry * Region + 6; y < (ry + 1) * Region - 2; y++) {
			for (auto x = rx * Region + 4; x < (rx + 1) * Region - 4; x++) {
				if (FloorMod(x, Chunk) < 2 || FloorMod(x, Chunk) > Chunk - 3 || FloorMod(y, Chunk) < 2 || FloorMod(y, Chunk) > Chunk - 3
					|| !free(x, y) || !free(x - 1, y) || !free(x + 1, y) || !free(x, y + 1) || built->world->walk(x, y - 1) || built->world->walk(x - 1, y - 1) || built->world->walk(x + 1, y - 1)) {
					continue;
				}
				const auto land = m_borders->landAt(x, y);
				if (land == borders::Valley() || land == borders::PaperLand() || m_borders->blankAt(x, y) || m_borders->paperAt(x + 0.5, y + 0.5) > -(AwayFromPaper + 4.)) {
					continue;
				}
				for (auto up = 2; up <= 5; up++) {
					if (built->world->walk(x, y - up) && built->world->terrain().level(x, y - up) > built->world->terrain().level(x, y)) {
						feet.emplace_back(H01(x, y, m_seed + 737), x, y, y - up);
						break;
					}
				}
			}
		}
		std::sort(feet.begin(), feet.end());
		const auto foot = [&](const std::int64_t salt) -> std::optional<std::pair<Block, Block>> {
			if (H01(rx, ry, m_seed + salt) >= 0.5) {
				return std::nullopt;
			}
			for (auto it = feet.rbegin(); it != feet.rend(); ++it) {
				const auto x = std::get<1>(*it), y = std::get<2>(*it);
				if (std::none_of(used.begin(), used.end(), [x, y](const Block& b) { return std::abs(b.first - x) < 12 && std::abs(b.second - y) < 12; })
					&& (H01(x, y, m_seed + salt) < 0.5 || it + 1 == feet.rend())) {
					used.emplace_back(x, y);
					return std::pair{ Block{ x, y - 1 }, Block{ x, std::get<3>(*it) } };
				}
			}
			return std::nullopt;
		};
		built->updraft = foot(737);
		if (const auto hole = foot(738)) {
			built->burrow = hole->first;
		}
		// Its neutral structure, one region in two (the design, "Neutral structures") : the first kind of a turn drawn from the dice that has
		// its place there ; a mineshaft at the foot of a cliff, a high tower on open ground, a cave of glowing mushrooms on open ground of the
		// woods, a shipwreck in the shallows by a bank, a greenhouse on open ground near a village ; away from the other places of the region
		if (H01(rx, ry, m_seed + 740) < 0.5) {
			const auto away = [&](const int x, const int y) {
				const auto near = [x, y](const Block& b, const int d) { return std::abs(b.first - x) < d && std::abs(b.second - y) < d; };
				return std::none_of(used.begin(), used.end(), [&](const Block& b) { return near(b, 16); })
					&& std::none_of(built->thickets.begin(), built->thickets.end(), [&](const Block& b) { return near(b, 16); })
					&& std::none_of(built->neutrals.begin(), built->neutrals.end(), [&](const std::tuple<int, int, Block>& n) { return near(std::get<2>(n), 30); })
					&& !(built->dungeon && near({ built->dungeon->x, built->dungeon->y }, 30)) && !(built->stone && near(*built->stone, 16))
					&& std::none_of(built->smalls.begin(), built->smalls.end(), [&](const dungeon::Site& site) { return near({ site.x, site.y }, 24); });
			};
			const auto allowed = [&](const int x, const int y) {
				const auto land = m_borders->landAt(x, y);
return land != borders::Valley() && land != borders::PaperLand() && !m_borders->blankAt(x, y) && m_borders->paperAt(x + 0.5, y + 0.5) < -(AwayFromPaper + 6.)
					&& FloorMod(x, Chunk) >= 4 && FloorMod(x, Chunk) <= Chunk - 5 && FloorMod(y, Chunk) >= 4 && FloorMod(y, Chunk) <= Chunk - 5;
			};
			const auto open = [&](const int x, const int y) {
				for (auto j = -2; j <= 2; j++) {
					for (auto i = -2; i <= 2; i++) {
						if (!free(x + i, y + j)) {
							return false;
						}
					}
				}
				return true;
			};
			const auto first = [&](const std::function<bool(int, int)>& fits) -> std::optional<Block> {
				auto best = std::optional<std::tuple<double, int, int>>{};
				for (auto y = ry * Region + 4; y < (ry + 1) * Region - 4; y += 3) {
					for (auto x = rx * Region + 4; x < (rx + 1) * Region - 4; x += 3) {
						const auto roll = H01(x, y, m_seed + 741);
						if ((!best || roll < std::get<0>(*best)) && allowed(x, y) && away(x, y) && fits(x, y)) {
							best = std::make_tuple(roll, x, y);
						}
					}
				}
				return best ? std::optional<Block>{ Block{ std::get<1>(*best), std::get<2>(*best) } } : std::nullopt;
			};
			const std::array<const char*, 5> kinds = { "mine", "tour", "champignons", "epave", "serre" };
			const auto turn = static_cast<int>(H01(rx, ry, m_seed + 742) * kinds.size());
			for (auto k = 0; k < static_cast<int>(kinds.size()) && !built->structure; k++) {
				const std::string kind = kinds[static_cast<std::size_t>((turn + k) % static_cast<int>(kinds.size()))];
				auto at = std::optional<Block>{};
				if (kind == "mine") {
					for (auto it = feet.rbegin(); it != feet.rend() && !at; ++it) {
						const auto x = std::get<1>(*it), y = std::get<2>(*it);
						if (allowed(x, y) && away(x, y)) {
							at = Block{ x, y - 1 };
						}
					}
				} else if (kind == "tour") {
					at = first(open);
				} else if (kind == "champignons") {
					at = first([&](int x, int y) { return open(x, y) && BiomeKinds()[m_world->biome(x, y)].look == Biome::Autumn; });
				} else if (kind == "epave") {
					at = first([&](int x, int y) {
						if (built->world->walk(x, y) || m_world->ocean(x, y) != Sea::Shallows) {
							return false;
						}
						for (const auto& [dx, dy] : { Block{ 2, 0 }, Block{ -2, 0 }, Block{ 0, 2 }, Block{ 0, -2 } }) {
							if (free(x + dx, y + dy)) {
								return true;
							}
						}
						return false;
					});
				} else {
					at = first([&](int x, int y) {
						const auto* v = m_world->villageOf(x, y);
						return open(x, y) && v != nullptr && std::abs(v->v.center.first - x) + std::abs(v->v.center.second - y) < 40 && std::abs(v->v.center.first - x) + std::abs(v->v.center.second - y) > 18;
					});
				}
				if (at) {
					built->structure = std::pair{ kind, *at };
				}
			}
		}
		// The hooks of the packs (Hooks.h) : each thing at the nearest block that fits its need, in the region, off the paper, away from the other places
		// of the region and from each other
		if (!hooked.empty()) {
			const auto fits = [&](const int x, const int y, const bool open) {
				const auto land = m_borders->landAt(x, y);
				if (RegionOf(x, y) != Cell2{ rx, ry } || land == borders::PaperLand() || m_borders->blankAt(x, y) || m_borders->paperAt(x + 0.5, y + 0.5) > -(AwayFromPaper + 2.)
					|| FloorMod(x, Chunk) < 3 || FloorMod(x, Chunk) > Chunk - 4 || FloorMod(y, Chunk) < 3 || FloorMod(y, Chunk) > Chunk - 4) {
					return false;
				}
				const auto near = [x, y](const Block& b, const int d) { return std::abs(b.first - x) < d && std::abs(b.second - y) < d; };
				if (std::any_of(used.begin(), used.end(), [&](const Block& b) { return near(b, 8); })
					|| std::any_of(built->thickets.begin(), built->thickets.end(), [&](const Block& b) { return near(b, 8); })
					|| std::any_of(built->neutrals.begin(), built->neutrals.end(), [&](const std::tuple<int, int, Block>& n) { return near(std::get<2>(n), 16); })
					|| (built->dungeon && near({ built->dungeon->x, built->dungeon->y }, 16)) || (built->stone && near(*built->stone, 8))
					|| (built->structure && near(built->structure->second, 12))
					|| std::any_of(built->smalls.begin(), built->smalls.end(), [&](const dungeon::Site& site) { return near({ site.x, site.y }, 16); })) {
					return false;
				}
				const auto reach = open ? 2 : 0;
				for (auto j = -reach; j <= reach; j++) {
					for (auto i = -reach; i <= reach; i++) {
						if (!free(x + i, y + j)) {
							return false;
						}
					}
				}
				return true;
			};
			for (const auto& place : hooked) {
				if (place.ruin) {
					continue;
				}
				const auto wx = rx * Region + place.x, wy = ry * Region + place.y;
				auto at = std::optional<Block>{};
				// (Ring by ring around the block asked, within 48 blocks ; on a ring, the first in its order)
				for (auto r = 0; r <= 48 && !at; r++) {
					for (auto j = -r; j <= r && !at; j++) {
						for (auto i = -r; i <= r && !at; i++) {
							if ((std::abs(i) == r || std::abs(j) == r) && fits(wx + i, wy + j, place.need == "open")) {
								at = Block{ wx + i, wy + j };
							}
						}
					}
				}
				if (at) {
					used.push_back(*at);
					built->hooked.emplace_back(*at, place.line);
				}
			}
		}
	}
	// The summit of a peak (dungeon::Places::peaks) : its stairs iced (the game makes them walls : WorldStreamer, <world>/peak_<rx>_<ry>.txt), its
	// summit the highest block reached from its edge by climbs (Generation/Climb)
	if (const auto land = m_places.peakAt(*m_world, rx, ry); land >= 0) {
		const auto top = *m_places.summitOf(*m_world, rx, ry);
		// (A peak over several regions, the Beyond's : its summit in the region of its top only)
		const auto own = RegionOf(top.first, top.second) == Cell2{ rx, ry };
		const auto& stairs = built->world->terrain().stairs();
		const auto inRegion = [&](const int x, const int y) { return RegionOf(x, y) == Cell2{ rx, ry }; };
		{
			auto out = std::ofstream{ (fs::path{ m_folder } / ("peak_" + std::to_string(rx) + "_" + std::to_string(ry) + ".txt")).string() };
			for (const auto& [x, y] : stairs) {
				if (inRegion(x, y)) {
					out << x << " " << y << "\n";
				}
			}
		}
		const auto big = land == static_cast<int>(borders::Beyond());
		// (A ring's : its summit out of its pit)
		if (const auto summit = own ? SummitOf(*built->world, rx, ry, top, [&](int x, int y) { return stairs.count({ x, y }) > 0 || pitAt(x, y); }, big ? BigClimbMargin : ClimbMargin) : std::nullopt) {
			if (FloorMod(summit->at.first, Chunk) >= 2 && FloorMod(summit->at.first, Chunk) <= Chunk - 3) {
				built->summit = std::pair{ summit->at, land };
			}
		}
	}
	// The frozen lake : its cave, with its region (its way out : the block before its mouth, on its islet)
	if (const auto region = m_places.lakeRegion(); region && *region == Cell2{ rx, ry }) {
		const auto [mx, my] = m_places.lake()->middle;
		const auto mouth = dungeon::Mouth{ mapnames::Chunk(FloorDiv(mx, Chunk), FloorDiv(my + 1, Chunk)), FloorMod(mx, Chunk), FloorMod(my + 1, Chunk) };
		const auto level = m_world->zoneLevel(FloorDiv(mx, Chunk), FloorDiv(my, Chunk)) + 5;
		for (const auto& floor : dungeon::LakeFloors(dungeon::LakePlan(static_cast<std::uint64_t>(m_seed)), level, mouth, rx, ry)) {
			dungeon::WriteFloor(floor, "lac", true, false, m_data->corr, m_folder);
		}
	}
	// The haunted cave (an Etude of a crossing, Dungeon/Cave) : its rooms, with the region of the middle of its crossing
	if (m_borders != nullptr) {
		const auto& crossings = m_borders->plan().crossings;
		for (auto k = 0u; k < crossings.size(); k++) {
			const auto& c = crossings[k];
			if (!borders::IsCave(borders::EtudeOf(c)) || RegionOf(c.at.first, c.at.second) != Cell2{ rx, ry }) {
				continue;
			}
			const auto mouth = [&](const borders::Land land) {
				// (Out of it : beyond its landings, on its bank)
				const auto side = c.a == land ? -1. : 1.;
				const auto b = m_borders->etudeSpot(static_cast<int>(k), 0., side * (borders::Paper / 2. + borders::EtudeLanding + 0.5));
				return dungeon::Mouth{ mapnames::Chunk(FloorDiv(b.first, Chunk), FloorDiv(b.second, Chunk)), FloorMod(b.first, Chunk), FloorMod(b.second, Chunk) };
			};
			const auto stroke = "trait_" + std::to_string(std::min(static_cast<int>(c.a), static_cast<int>(c.b))) + "_" + std::to_string(std::max(static_cast<int>(c.a), static_cast<int>(c.b)));
			const auto level = m_world->zoneLevel(FloorDiv(c.at.first, Chunk), FloorDiv(c.at.second, Chunk));
			for (const auto& floor : dungeon::HauntedCave(static_cast<int>(k), static_cast<std::uint64_t>(m_seed), level, mouth(std::max(c.a, c.b)), mouth(std::min(c.a, c.b)), c.tints, stroke)) {
				dungeon::WriteFloor(floor, "hantee", false, false, m_data->corr, m_folder);
			}
		}
	}
	// The haunted houses of the hooks (their need "haunt" : World::haunts) : their rooms, with the region of their door (out of it : the block
	// before the door)
	for (const auto& haunt : built->world->haunts()) {
		const auto [dx, dy] = haunt.door;
		const auto front = dungeon::Mouth{ mapnames::Chunk(FloorDiv(dx, Chunk), FloorDiv(dy + 1, Chunk)), FloorMod(dx, Chunk), FloorMod(dy + 1, Chunk) };
		const auto level = m_world->zoneLevel(FloorDiv(dx, Chunk), FloorDiv(dy, Chunk)) + 3;
		for (const auto& floor : dungeon::HauntedHouse(dx, dy, static_cast<std::uint64_t>(m_seed), level, front, haunt.stroke, haunt.tint)) {
			dungeon::WriteFloor(floor, haunt.tiles, false, false, m_data->corr, m_folder);
		}
	}
	m_regions.push_front(std::move(built));
	return *m_regions.front();
}

void worldgen::InfiniteWriter::plan(int rx, int ry) {
	region(rx, ry);
}

std::vector<std::tuple<int, int, worldgen::Block>> worldgen::InfiniteWriter::smallPlaces() {
	auto out = std::vector<std::tuple<int, int, Block>>{};
	if (m_borders == nullptr) {
		return out;
	}
	for (auto land = 0; land < borders::LandCount(); land++) {
		for (auto which = 0; which < 2; which++) {
			const auto& small = m_places.smalls(*m_world)[static_cast<std::size_t>(land)][static_cast<std::size_t>(which)];
			if (small && dungeon::Places::SmallBuilt(land, which)) {
				out.emplace_back(land, which, small->entrance);
			}
		}
	}
	return out;
}

std::vector<std::string> worldgen::InfiniteWriter::smallsIn(int rx, int ry) {
	auto out = std::vector<std::string>{};
	for (const auto& site : region(rx, ry).smalls) {
		out.push_back(site.place.id);
	}
	return out;
}

void worldgen::InfiniteWriter::write(int cx, int cy) {
	auto& built = region(FloorDiv(cx, RegionChunks), FloorDiv(cy, RegionChunks));
	WriteRegionChunk(*built.world, *built.images, m_data->corr, m_data->spawns, m_resources.root + "/Chipsets/tile_scripts", m_folder, m_worldPath, cx, cy);
	// Nothing stands on the paper (World/Borders) : the events of its blocks are not kept (an item, a sign, a lair)
	if (m_borders != nullptr) {
		const auto name = mapnames::Chunk(cx, cy);
		const auto path = (fs::path{ m_folder } / name / (name + "E.txt")).string();
		auto kept = std::string{};
		auto dropped = 0;
		{
			auto in = ska::Assets::stream(path);
			for (auto line = std::string{}; std::getline(in, line);) {
				auto words = std::istringstream{ line };
				auto x = 0, y = 0;
				const auto bx = cx * Chunk, by = cy * Chunk;
				if (words >> x >> y && m_borders->landAt(bx + x, by + y) == borders::PaperLand() && m_borders->crossingAt(bx + x, by + y) < 0) {
					dropped++;
					continue;
				}
				kept += line + "\n";
			}
		}
		if (dropped > 0) {
			{
				auto out = std::ofstream{ path + ".part" };
				out << kept;
			}
			fs::rename(path + ".part", path);
		}
	}
	// The stones of the crossings (Levels/crossing.miniska) : one on each bank
	if (m_borders != nullptr) {
		const auto name = mapnames::Chunk(cx, cy);
		auto out = std::ofstream{ fs::path{ m_folder } / name / (name + "E.txt"), std::ios::binary | std::ios::app };
		const auto& crossings = m_borders->plan().crossings;
		const auto inChunk = [cx, cy](const Block& b) { return FloorDiv(b.first, Chunk) == cx && FloorDiv(b.second, Chunk) == cy; };
		for (auto k = 0u; k < crossings.size(); k++) {
			const auto& crossing = crossings[k];
			const auto& etude = borders::EtudeOf(crossing);
			const auto cave = borders::IsCave(etude);
			// (An Etude : a third stone on its crest ; the haunted cave : in its heart, World/Dungeon/Cave)
			auto stones = std::vector<std::pair<int, Block>>{ { 0, crossing.stoneA }, { 1, crossing.stoneB } };
			if (!etude.empty() && !cave) {
				stones.emplace_back(2, crossing.at);
			}
			// (What its script places : beside the stones of its banks, aside on its crest ; Data/World/etudes/<name>.miniska THINGS)
			auto beside = std::vector<std::pair<Block, std::string>>{};
			auto aside = std::vector<std::pair<int, std::string>>{};
			if (auto* rules = borders::Rules(); rules != nullptr && !etude.empty() && !cave) {
				for (const auto& thing : rules->things(etude)) {
					auto in = std::istringstream{ thing };
					auto anchor = std::string{};
					auto dx = 0, dy = 0;
					in >> anchor;
					if (anchor == "stones" && (in >> dx >> dy)) {
						beside.push_back({ { dx, dy }, Rest(in) });
					} else if (anchor == "aside" && (in >> dx)) {
						aside.push_back({ dx, Rest(in) });
					} else {
						std::cerr << "The Etude " << etude << " : its thing \"" << thing << "\" : stones <dx> <dy> <event> | aside <n> <event>\n";
					}
				}
			}
			const auto event = [&](const Block& b, const std::string& line) {
				out << b.first - cx * Chunk << " " << b.second - cy * Chunk << " 0 " << ThingEvent(line, static_cast<int>(k), b) << "\n";
			};
			for (const auto& [side, stone] : stones) {
				if (inChunk(stone)) {
					out << stone.first - cx * Chunk << " " << stone.second - cy * Chunk << " 0 Levels/crossing.miniska, place, " << k << ", " << side << ", "
						<< stone.first << ", " << stone.second << ", " << crossing.tints << "\n";
				}
				// (The dam : its handwheel beside the stone of each bank)
				for (const auto& [offset, line] : beside) {
					const auto at = Block{ stone.first + offset.first, stone.second + offset.second };
					if (side < 2 && inChunk(at)) {
						event(at, line);
					}
				}
			}
			if (etude.empty()) {
				continue;
			}
			// (The kiln : on its crest, n blocks aside from its stone along the crest, a crossing on a slant too)
			for (const auto& [n, line] : aside) {
				const auto at = m_borders->etudeAside(static_cast<int>(k), n);
				if (inChunk(at)) {
					event(at, line);
				}
			}
			// The haunted cave : its mouths (side 0 : the one of the higher land), into its rooms ; crossed : out of the other one (Levels/cave_mouth.miniska)
			if (cave) {
				for (auto y = cy * Chunk; y < (cy + 1) * Chunk; y++) {
					for (auto x = cx * Chunk; x < (cx + 1) * Chunk; x++) {
						if (m_borders->etudePart(static_cast<int>(k), x, y) != borders::EtudePart::Band) {
							continue;
						}
						const auto [u, t] = m_borders->crossingFrame(static_cast<int>(k), x + 0.5, y + 0.5);
						if (std::abs(u) <= 1.5 && std::abs(t) >= borders::Paper / 2. - 1.5) {
							// (Side 0 : the one of the higher land, the chasm's)
							const auto side = (t < 0. ? crossing.a : crossing.b) == std::max(crossing.a, crossing.b) ? 0 : 1;
							out << x - cx * Chunk << " " << y - cy * Chunk << " 2 Levels/cave_mouth.miniska, enter, " << k << ", " << side << ", "
								<< dungeon::CaveEntry(static_cast<int>(k), static_cast<std::uint64_t>(m_seed), side) << "\n";
						}
					}
				}
				continue;
			}
			// The ends of its way, where the trainer comes onto it from a bank (crossed from a bank to the other : done, the stroke of its two
			// lands, the Carnet mark trait_<a>_<b>)
			const auto stroke = "trait_" + std::to_string(std::min(static_cast<int>(crossing.a), static_cast<int>(crossing.b))) + "_"
				+ std::to_string(std::max(static_cast<int>(crossing.a), static_cast<int>(crossing.b)));
			for (auto y = cy * Chunk; y < (cy + 1) * Chunk; y++) {
				for (auto x = cx * Chunk; x < (cx + 1) * Chunk; x++) {
					if (m_borders->crossingAt(x, y) != static_cast<int>(k) || m_borders->paperAt(x + 0.5, y + 0.5, false) < -0.5) {
						continue;
					}
					const auto t = m_borders->crossingFrame(static_cast<int>(k), x + 0.5, y + 0.5).second;
					if (std::abs(t) >= 6. && std::abs(t) < 7.5) {
						out << x - cx * Chunk << " " << y - cy * Chunk << " 2 Levels/etude.miniska, reach, " << k << ", " << (t < 0. ? 0 : 1) << ", " << stroke << "\n";
					}
				}
			}
		}
	}
	for (const auto& [id, site] : built.croquis) {
		if (const auto line = dungeon::CroquisEntrance(id, site, cx, cy); !line.empty()) {
			const auto name = mapnames::Chunk(cx, cy);
			auto out = std::ofstream{ fs::path{ m_folder } / name / (name + "E.txt"), std::ios::binary | std::ios::app };
			out << line << "\n";
		}
	}
	for (const auto& small : built.smalls) {
		dungeon::AddEntrance(small, m_folder, cx, cy);
	}
	for (const auto& [land, k, at] : built.neutrals) {
		const auto [x, y] = at;
		if (FloorDiv(x, Chunk) != cx || FloorDiv(y, Chunk) != cy) {
			continue;
		}
		const auto name = mapnames::Chunk(cx, cy);
		auto out = std::ofstream{ fs::path{ m_folder } / name / (name + "E.txt"), std::ios::binary | std::ios::app };
		const auto valley = land == borders::ValleyNumber;
		out << x - cx * Chunk << " " << y - cy * Chunk << " 0 Levels/" << (k == 0 ? "outpost" : k == 1 ? "camp" : "structure") << ".miniska, place, " << x << ", " << y << ", " << (k == 2 ? (valley ? "tour, " : "chateau, ") : "") << land;
		if (k == 2) {
			out << ", " << m_world->zoneLevel(cx, cy);
		}
		// (The outpost : its old map shows where the small dungeons of its land are, Levels/outpost.miniska ; the valley's, a land's of OUTPOST
		// "ways", the stones of its two ways out nearest to it)
		const auto ways = borders::OutpostOf(static_cast<borders::Land>(land)) == "ways";
		if (k == 0 && !ways) {
			for (const auto& small : m_places.smalls(*m_world)[static_cast<std::size_t>(land)]) {
				out << ", " << (small ? small->entrance.first : 0) << ", " << (small ? small->entrance.second : 0);
			}
		}
		if (k == 0 && ways && m_borders != nullptr) {
			auto stones = std::vector<std::pair<double, Block>>{};
			const auto self = static_cast<borders::Land>(land);
			for (const auto& c : m_borders->plan().crossings) {
				// (The valley : its ways out, their first stone inside it, as before ; a land : its stone on its side)
				if (valley && c.line == 0) {
					stones.emplace_back(std::hypot(c.stoneA.first - x, c.stoneA.second - y), c.stoneA);
				} else if (!valley && (c.a == self || c.b == self)) {
					const auto stone = m_borders->landAt(c.stoneA.first, c.stoneA.second) == self ? c.stoneA : c.stoneB;
					stones.emplace_back(std::hypot(stone.first - x, stone.second - y), stone);
				}
			}
			std::sort(stones.begin(), stones.end());
			for (auto w = 0; w < 2; w++) {
				out << ", " << (w < static_cast<int>(stones.size()) ? stones[static_cast<std::size_t>(w)].second.first : 0) << ", " << (w < static_cast<int>(stones.size()) ? stones[static_cast<std::size_t>(w)].second.second : 0);
			}
		}
		out << "\n";
	}
	if (built.summit && FloorDiv(built.summit->first.first, Chunk) == cx && FloorDiv(built.summit->first.second, Chunk) == cy) {
		const auto [x, y] = built.summit->first;
		const auto name = mapnames::Chunk(cx, cy);
		auto out = std::ofstream{ fs::path{ m_folder } / name / (name + "E.txt"), std::ios::binary | std::ios::app };
		out << x - cx * Chunk << " " << y - cy * Chunk << " 0 Levels/peak.miniska, place, " << x << ", " << y << ", " << built.summit->second << ", " << m_world->zoneLevel(cx, cy) << "\n";
	}
	const auto append = [&](const Block& at, const std::string& line) {
		if (FloorDiv(at.first, Chunk) != cx || FloorDiv(at.second, Chunk) != cy) {
			return;
		}
		const auto name = mapnames::Chunk(cx, cy);
		auto out = std::ofstream{ fs::path{ m_folder } / name / (name + "E.txt"), std::ios::binary | std::ios::app };
		out << at.first - cx * Chunk << " " << at.second - cy * Chunk << " 0 " << line << "\n";
	};
	const auto zone = std::to_string(m_world->zoneLevel(cx, cy));
	if (built.updraft) {
		const auto& [face, top] = *built.updraft;
		append(face, "Levels/glide.miniska, place, " + std::to_string(face.first) + ", " + std::to_string(face.second) + ", " + std::to_string(top.first) + ", "
			+ std::to_string(top.second) + ", " + zone);
	}
	if (built.burrow) {
		append(*built.burrow, "Levels/burrow.miniska, place, " + std::to_string(built.burrow->first) + ", " + std::to_string(built.burrow->second) + ", " + zone);
	}
	if (built.structure) {
		const auto& [kind, at] = *built.structure;
		append(at, "Levels/structure.miniska, place, " + std::to_string(at.first) + ", " + std::to_string(at.second) + ", " + kind + ", " + std::to_string(static_cast<int>(m_borders->landAt(at.first, at.second))) + ", " + zone);
		// (Its picture near it, Graphic/GUI/Landmarks : w_<kind>_<x>_<y>)
		if (FloorDiv(at.first, Chunk) == cx && FloorDiv(at.second, Chunk) == cy) {
			auto landmark = std::ofstream{ (fs::path{ m_folder } / (mapnames::Dungeon(kind, at.first, at.second) + ".landmark")).string() };
			landmark << at.first << " " << at.second << "\n";
		}
	}
	// (The doors of the haunted houses : into their first room)
	for (const auto& haunt : built.world->haunts()) {
		const auto [dx, dy] = haunt.door;
		if (FloorDiv(dx, Chunk) == cx && FloorDiv(dy, Chunk) == cy) {
			const auto name = mapnames::Chunk(cx, cy);
			auto out = std::ofstream{ fs::path{ m_folder } / name / (name + "E.txt"), std::ios::binary | std::ios::app };
			out << dx - cx * Chunk << " " << dy - cy * Chunk << " 2 Levels/teleport.miniska, " << dungeon::HouseEntry(dx, dy, static_cast<std::uint64_t>(m_seed)) << "\n";
		}
	}
	for (const auto& [at, line] : built.hooked) {
		append(at, HookEvent(line, at.first, at.second, m_world->zoneLevel(cx, cy), static_cast<int>(m_borders->landAt(at.first, at.second))));
	}
	if (built.stone) {
		append(*built.stone, "Levels/spirit.miniska, place, " + std::to_string(built.stone->first) + ", " + std::to_string(built.stone->second) + ", " + zone);
	}
	if (built.fossil && FloorDiv(built.fossil->first, Chunk) == cx && FloorDiv(built.fossil->second, Chunk) == cy) {
		const auto [x, y] = *built.fossil;
		const auto name = mapnames::Chunk(cx, cy);
		auto out = std::ofstream{ fs::path{ m_folder } / name / (name + "E.txt"), std::ios::binary | std::ios::app };
		out << x - cx * Chunk << " " << y - cy * Chunk << " 0 Levels/fossil.miniska, face, " << x << ", " << y << "\n";
	}
	for (const auto& [x, y] : built.boulders) {
		if (FloorDiv(x, Chunk) == cx && FloorDiv(y, Chunk) == cy) {
			const auto name = mapnames::Chunk(cx, cy);
			auto out = std::ofstream{ fs::path{ m_folder } / name / (name + "E.txt"), std::ios::binary | std::ios::app };
			// (The level of its zone : the rare chromis whose home it is, Levels/boulder.miniska)
			out << x - cx * Chunk << " " << y - cy * Chunk << " 0 Levels/boulder.miniska, place, " << x << ", " << y << ", " << m_world->zoneLevel(cx, cy) << "\n";
		}
	}
	for (const auto& [x, y] : built.thickets) {
		if (FloorDiv(x, Chunk) == cx && FloorDiv(y, Chunk) == cy) {
			const auto name = mapnames::Chunk(cx, cy);
			auto out = std::ofstream{ fs::path{ m_folder } / name / (name + "E.txt"), std::ios::binary | std::ios::app };
			out << x - cx * Chunk << " " << y - cy * Chunk << " 0 Levels/bramble.miniska, place, " << x << ", " << y << ", " << m_world->zoneLevel(cx, cy) << "\n";
		}
	}
	if (built.dungeon) {
		dungeon::AddEntrance(*built.dungeon, m_folder, cx, cy);
		// (The white tower : its mark, Levels/white.miniska)
		const auto& site = *built.dungeon;
		const auto name = mapnames::Chunk(cx, cy);
		if (name == site.place.map && m_places.whiteRegion() == RegionOf(site.x, site.y)) {
			auto out = std::ofstream{ fs::path{ m_folder } / name / (name + "E.txt"), std::ios::binary | std::ios::app };
			out << site.place.x << " " << site.place.y << " 0 Levels/white.miniska, mark, " << site.place.id << "\n";
		}
	}
	if (const auto moat = m_world->moatOf(FloorDiv(cx, RegionChunks), FloorDiv(cy, RegionChunks)); moat) {
		dungeon::AddStone(*moat, m_folder, cx, cy);
	}
	// A blank hole : its heart (Levels/hole.miniska ; World/Dungeon/Places hole)
	if (const auto hole = m_places.hole(*m_plain, FloorDiv(cx, RegionChunks), FloorDiv(cy, RegionChunks)); hole && FloorDiv(hole->first, Chunk) == cx && FloorDiv(hole->second, Chunk) == cy) {
		const auto name = mapnames::Chunk(cx, cy);
		auto out = std::ofstream{ fs::path{ m_folder } / name / (name + "E.txt"), std::ios::binary | std::ios::app };
		out << hole->first - cx * Chunk << " " << hole->second - cy * Chunk << " 0 Levels/hole.miniska, heart, " << hole->first << ", " << hole->second << ", "
			<< m_world->zoneLevel(cx, cy) << "\n";
	}
	// The frozen lake : the mouth of its cave (under the trainer : in, the map of the season of the lake), the stone on its bank
	if (const auto& lake = m_places.lake(); lake) {
		const auto [mx, my] = lake->middle;
		const auto [rx, ry] = RegionOf(mx, my);
		const auto name = mapnames::Chunk(cx, cy);
		const auto line = [&](const int x, const int y, const int trigger, const std::string& text) {
			if (FloorDiv(x, Chunk) == cx && FloorDiv(y, Chunk) == cy) {
				auto out = std::ofstream{ fs::path{ m_folder } / name / (name + "E.txt"), std::ios::binary | std::ios::app };
				out << x - cx * Chunk << " " << y - cy * Chunk << " " << trigger << " " << text << "\n";
			}
		};
		const auto entry = dungeon::LakeEntry(dungeon::LakePlan(static_cast<std::uint64_t>(m_seed)), 0);
		line(mx, my, 2, "Levels/lake.miniska, enter, " + entry.substr(entry.find(',') + 2) + ", " + std::to_string(rx) + ", " + std::to_string(ry));
		line(mx, my + lake->water + 2, 0, "Levels/lake.miniska, bank, " + std::to_string(mx) + ", " + std::to_string(my + lake->water + 2) + ", " + std::to_string(rx) + ", " + std::to_string(ry));
	}
}

worldgen::InfiniteWorldWriter::InfiniteWorldWriter(std::int64_t seed, std::string folder, std::string worldPath, Resources resources) :
	m_writer(std::make_unique<InfiniteWriter>(seed, std::move(folder), std::move(worldPath), std::move(resources))) {
}

worldgen::InfiniteWorldWriter::~InfiniteWorldWriter() = default;

std::string worldgen::InfiniteWorldWriter::stage() const {
	if (m_step == 0) {
		return "Préparation";
	}
	if (m_step == 1) {
		return "Le climat et les villages";
	}
	if (m_step == 2) {
		return "Le relief, les routes et la nature";
	}
	const auto count = (2 * StartRadius + 1) * (2 * StartRadius + 1);
	return done() ? "Terminé" : "Les cartes (" + std::to_string(m_step - 2) + " / " + std::to_string(count) + ")";
}

bool worldgen::InfiniteWorldWriter::step() {
	if (done() || m_writer == nullptr) {
		return false;
	}
	if (m_step == 0) {
		// A world written again : the files of the world before are left (but the level its zones start from : tome.txt, the Tomes)
		const auto folder = fs::path{ m_writer->folder() };
		if (fs::exists(folder)) {
			const auto tome = ska::Assets::read((folder / "tome.txt").string());
			fs::remove_all(folder);
			if (tome) {
				fs::create_directories(folder);
				auto out = std::ofstream{ folder / "tome.txt", std::ios::trunc };
				out << *tome;
			}
		}
		m_writer->prepare();
	} else if (m_step == 1) {
		m_start = m_writer->start();
		m_writer->spawn(m_start);
		const auto at = m_start.map.find('_', 2);
		m_cx = std::stoi(m_start.map.substr(2, at - 2));
		m_cy = std::stoi(m_start.map.substr(at + 1));
	} else if (m_step == 2) {
		m_writer->plan(FloorDiv(m_cx, RegionChunks), FloorDiv(m_cy, RegionChunks));
	} else {
		const auto k = m_step - 3;
		const auto side = 2 * StartRadius + 1;
		m_writer->write(m_cx - StartRadius + k % side, m_cy - StartRadius + k / side);
	}
	m_step++;
	return !done();
}

worldgen::Start worldgen::GenerateInfiniteWorld(std::int64_t seed, const std::string& folder, const std::string& worldPath, const Resources& resources) {
	auto writer = InfiniteWorldWriter{ seed, folder, worldPath, resources };
	while (writer.step()) {
	}
	return writer.start();
}
