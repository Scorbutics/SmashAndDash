#include "DungeonFiles.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <tuple>
#include "../Generation/Noise.h"
#include "../Generation/Region.h"
#include "Ford.h"
#include "Moat.h"
#include "Croquis.h"
#include "../MapNames.h"

namespace fs = std::filesystem;

std::optional<dungeon::Site> dungeon::SiteOf(const Catalog& catalog, worldgen::Infinite& infinite, const worldgen::World& world, const Places& places, const int rx, const int ry, const std::pair<int, int> start, const std::optional<std::pair<int, int>> near, const std::function<bool(int, int)>& open) {
	using namespace worldgen;
	const auto seed = infinite.seed();
	// (The masterpiece of the home land there when its kind stands in the valley, dungeon::HomeInValley ; else the region of the start is as any)
	const auto home = RegionOf(start.first, start.second) == Cell2{ rx, ry } && HomeInValley();
	// (The one of the start : the masterpiece of the home land, whatever the faction there)
	const auto start_region = RegionOf(start.first, start.second);
	const auto kind = home ? std::optional<int>{ borders::HomeLand() } : places.at(infinite, rx, ry, { start_region.first, start_region.second });
	if (!kind) {
		return std::nullopt;
	}
	const auto tower = *kind == borders::Tower();
	// An open place, off what stands there, not on the edge of a chunk ; the one of the start : a short walk from the village
	auto best = std::optional<std::tuple<double, int, int>>{};
	// (On the island of its moat : its middle)
	const auto moated = near && infinite.moat(near->first, near->second) == 1;
	// (The white tower : near the middle of its Blank island, cleared as the island of a moat : InfiniteFiles)
	const auto white = places.whiteRegion() == std::pair<int, int>{ rx, ry };
	// (Its island 40 blocks wide each way : nothing there near its middle (a crossing of roads, a cliff), farther on it before anywhere in the
	// region, off the island)
	const auto widest = white ? 30 : moated ? 0 : 14;
	for (auto Near = moated ? 0 : white ? 10 : 14; Near <= widest && !best; Near += 10) {
		for (auto y = ry * Region + 8; y < (ry + 1) * Region - 8; y++) {
			for (auto x = rx * Region + 8; x < (rx + 1) * Region - 8; x++) {
				if (FloorMod(x, Chunk) < 3 || FloorMod(x, Chunk) > Chunk - 4 || FloorMod(y, Chunk) < 3 || FloorMod(y, Chunk) > Chunk - 4) {
					continue;
				}
				const auto dx = std::abs(x - start.first);
				const auto dy = std::abs(y - start.second);
				if (home && (std::max(dx, dy) < 36 || std::max(dx, dy) > 70)) {
					continue;
				}
				if (near && std::max(std::abs(x - near->first), std::abs(y - near->second)) > Near) {
					continue;
				}
				const auto roll = H01(x, y, seed + 810);
				const auto key = std::make_tuple(roll, y, x);
				if (best && !(key < *best)) {
					continue;
				}
				if ((open && !open(x, y)) || !places.stands(rx, ry, x, y)) {
					continue;
				}
				auto ok = true;
				// (The tower is wider, and stands on its plaza)
				for (auto j = moated ? -2 : tower ? -7 : -3; j <= (moated ? 2 : 3) && ok; j++) {
					for (auto i = tower ? -4 : -2; i <= (tower ? 4 : 2) && ok; i++) {
						ok = world.walk(x + i, y + j) && (moated || white || world.taken().count({ x + i, y + j }) == 0);
					}
				}
				// (A tower : rather where its plaza is free of what is not cut, a cliff, a house, the water)
				auto worse = 0;
				if (ok && tower) {
					for (auto j = -12; j <= 8; j++) {
						for (auto i = -9; i <= 9; i++) {
							worse += world.walk(x + i, y + j) ? 0 : 1;
						}
					}
				}
				const auto rated = std::make_tuple(roll + static_cast<double>(worse / 6), y, x);
				if (ok && (!best || rated < *best)) {
					best = rated;
				}
			}
		}
	}
	if (!best && near) {
		return SiteOf(catalog, infinite, world, places, rx, ry, start, {}, open);
	}
	if (!best) {
		return std::nullopt;
	}
	auto site = Site{};
	site.y = std::get<1>(*best);
	site.x = std::get<2>(*best);
	const auto cx = FloorDiv(site.x, Chunk);
	const auto cy = FloorDiv(site.y, Chunk);
	site.place.first = home;
	site.place.theme = catalog.of(*kind);
	// (In the Beyond, a kind of a pack may take the place of the one it is like, by its share (a tower too, never the white one) ; the
	// masterpiece of a land (the dungeon of the start : its kind's), the one of masterpiece=true)
	if (!tower && (home || places.landOf(rx, ry))) {
		if (const auto* masterpiece = catalog.masterpieceOf(*kind)) {
			site.place.theme = *masterpiece;
		}
	} else if (!white) {
		if (const auto* variant = catalog.variantOf(*kind, rx, ry, seed)) {
			site.place.theme = *variant;
		}
	}
	// (Its faction the one of the place : a land like a base faction borrows its content)
	site.place.theme.faction = *kind;
	site.place.id = mapnames::Dungeon(site.place.theme.kind, rx, ry);
	// (The tower : for who beat the four others)
	constexpr auto TowerLevel = 35;
	site.place.level = std::max(tower ? TowerLevel : 3, infinite.zoneLevel(cx, cy));
	// (A masterpiece : the peak of its land, above its two small dungeons wherever it stands : its rooms from MasterLift above their level,
	// its champion and its boss above their guardian ; Floors : the boss)
	constexpr auto MasterLift = 6;
	if (!tower && *kind >= 0 && *kind < borders::LandCount()) {
		site.place.level = std::max(site.place.level, places.smallLevel(infinite, *kind) + MasterLift);
	}
	site.place.map = mapnames::Chunk(cx, cy);
	site.place.x = site.x - cx * Chunk;
	site.place.y = site.y - cy * Chunk + 1;
	site.layout = Generate(site.place.theme, static_cast<std::uint64_t>(seed) * 1000003ULL + static_cast<std::uint64_t>(rx) * 4099ULL + static_cast<std::uint64_t>(ry), home);
	return site;
}

namespace {
	// Open ground near a place (ex, ey), off what stands there, not on the edge of a chunk, in its region, the nearest first (then by the dice)
	std::optional<std::pair<int, int>> OpenNear(const worldgen::World& world, const std::int64_t seed, const int ex, const int ey, const std::function<bool(int, int)>& open) {
		using namespace worldgen;
		constexpr auto Near = 18;
		auto best = std::optional<std::tuple<double, int, int>>{};
		for (auto y = ey - Near; y <= ey + Near; y++) {
			for (auto x = ex - Near; x <= ex + Near; x++) {
				if (FloorMod(x, Chunk) < 3 || FloorMod(x, Chunk) > Chunk - 4 || FloorMod(y, Chunk) < 3 || FloorMod(y, Chunk) > Chunk - 4) {
					continue;
				}
				const auto rated = std::make_tuple(std::hypot(x - ex, y - ey) / Near + H01(x, y, seed + 812) * 0.5, y, x);
				if ((best && !(rated < *best)) || (open && !open(x, y)) || RegionOf(x, y) != RegionOf(ex, ey)) {
					continue;
				}
				auto ok = true;
				for (auto j = -3; j <= 3 && ok; j++) {
					for (auto i = -2; i <= 2 && ok; i++) {
						ok = world.walk(x + i, y + j) && world.taken().count({ x + i, y + j }) == 0;
					}
				}
				if (ok) {
					best = rated;
				}
			}
		}
		if (!best) {
			return std::nullopt;
		}
		return std::make_pair(std::get<2>(*best), std::get<1>(*best));
	}
}

std::optional<dungeon::Site> dungeon::ValleySiteOf(const Catalog& catalog, worldgen::Infinite& infinite, const worldgen::World& world, const std::pair<int, int> near, const std::function<bool(int, int)>& open) {
	using namespace worldgen;
	const auto found = OpenNear(world, infinite.seed(), near.first, near.second, open);
	if (!found) {
		return std::nullopt;
	}
	auto site = Site{};
	site.x = found->first;
	site.y = found->second;
	const auto cx = FloorDiv(site.x, Chunk);
	const auto cy = FloorDiv(site.y, Chunk);
	// (A painter's hut : the Croquis are drawn in the workshop's way, the base's ; its "land" the valley)
	site.place.theme = catalog.themes[0];
	site.place.small = ValleySmall();
	site.place.croquis = 0;
	site.place.id = SmallId(site.place.theme.kind, ValleySmall() / 2, ValleySmall() % 2);
	// (The valley : its own zone, a little above the first fights)
	site.place.level = std::max(4, infinite.zoneLevel(cx, cy));
	site.place.map = mapnames::Chunk(cx, cy);
	site.place.x = site.x - cx * Chunk;
	site.place.y = site.y - cy * Chunk + 1;
	site.layout = GenerateSmall(site.place.theme, static_cast<std::uint64_t>(infinite.seed()) * 1000003ULL + 4ULL * 7919ULL + 17ULL);
	return site;
}

std::optional<dungeon::Site> dungeon::IceSiteOf(const Catalog& catalog, worldgen::Infinite& infinite, const worldgen::World& world, const int rx, const int ry,
	const std::pair<int, int> near, const std::function<bool(int, int)>& open) {
	using namespace worldgen;
	// (A crack in the snow, 3 x 3 blocks open : a summit is terraces and ice, rarely wider ; the nearest within 40 blocks, in its region)
	constexpr auto Near = 40;
	auto found = std::optional<std::tuple<double, int, int>>{};
	for (auto y = near.second - Near; y <= near.second + Near; y++) {
		for (auto x = near.first - Near; x <= near.first + Near; x++) {
			if (FloorMod(x, Chunk) < 3 || FloorMod(x, Chunk) > Chunk - 4 || FloorMod(y, Chunk) < 3 || FloorMod(y, Chunk) > Chunk - 4 || RegionOf(x, y) != Cell2{ rx, ry }) {
				continue;
			}
			const auto rated = std::make_tuple(std::hypot(x - near.first, y - near.second), y, x);
			if ((found && !(rated < *found)) || (open && !open(x, y))) {
				continue;
			}
			auto ok = true;
			for (auto j = -1; j <= 1 && ok; j++) {
				for (auto i = -1; i <= 1 && ok; i++) {
					ok = world.walk(x + i, y + j) && world.taken().count({ x + i, y + j }) == 0;
				}
			}
			if (ok) {
				found = rated;
			}
		}
	}
	if (!found) {
		return std::nullopt;
	}
	auto site = Site{};
	site.x = std::get<2>(*found);
	site.y = std::get<1>(*found);
	const auto cx = FloorDiv(site.x, Chunk);
	const auto cy = FloorDiv(site.y, Chunk);
	site.place.theme = catalog.ice;
	// (Its words the sea land's)
	site.place.theme.faction = std::max(0, borders::SeaLand());
	site.place.small = IceSmall();
	site.place.id = "w_" + site.place.theme.kind + "_" + std::to_string(rx) + "_" + std::to_string(ry);
	// (The level of the massif there, a little more)
	site.place.level = infinite.zoneLevel(cx, cy) + 2;
	site.place.map = mapnames::Chunk(cx, cy);
	site.place.x = site.x - cx * Chunk;
	site.place.y = site.y - cy * Chunk + 1;
	site.layout = GenerateSmall(site.place.theme, static_cast<std::uint64_t>(infinite.seed()) * 1000003ULL + static_cast<std::uint64_t>(rx) * 7919ULL + static_cast<std::uint64_t>(ry) * 104729ULL + 91ULL);
	return site;
}

std::optional<dungeon::Site> dungeon::SmallSiteOf(const Catalog& catalog, worldgen::Infinite& infinite, const worldgen::World& world, const Places& places, const int land, const int which, const std::function<bool(int, int)>& open) {
	using namespace worldgen;
	const auto& small = places.smalls(infinite)[static_cast<std::size_t>(land)][static_cast<std::size_t>(which)];
	if (!small) {
		return std::nullopt;
	}
	const auto seed = infinite.seed();
	const auto [ex, ey] = small->entrance;
	// Open ground near its place, off what stands there, not on the edge of a chunk, the nearest first (then by the dice) ; none so near (the
	// ground taken : a village, a moat, a cliff) : farther, in the region of its place (its chunks are written with it)
	const auto home = RegionOf(ex, ey);
	const auto x0 = home.first * Region, y0 = home.second * Region;
	auto best = std::optional<std::tuple<double, int, int>>{};
	for (const auto Near : { 18, 48, Region }) {
		for (auto y = std::max(ey - Near, y0); y <= std::min(ey + Near, y0 + Region - 1); y++) {
			for (auto x = std::max(ex - Near, x0); x <= std::min(ex + Near, x0 + Region - 1); x++) {
				if (FloorMod(x, Chunk) < 3 || FloorMod(x, Chunk) > Chunk - 4 || FloorMod(y, Chunk) < 3 || FloorMod(y, Chunk) > Chunk - 4) {
					continue;
				}
				const auto rated = std::make_tuple(std::hypot(x - ex, y - ey) / Near + H01(x, y, seed + 812) * 0.5, y, x);
				if ((best && !(rated < *best)) || (open && !open(x, y))) {
					continue;
				}
				auto ok = true;
				for (auto j = -3; j <= 3 && ok; j++) {
					for (auto i = -2; i <= 2 && ok; i++) {
						ok = world.walk(x + i, y + j) && world.taken().count({ x + i, y + j }) == 0;
					}
				}
				if (ok) {
					best = rated;
				}
			}
		}
		if (best) {
			break;
		}
	}
	if (!best) {
		return std::nullopt;
	}
	auto site = Site{};
	site.y = std::get<1>(*best);
	site.x = std::get<2>(*best);
	const auto cx = FloorDiv(site.x, Chunk);
	const auto cy = FloorDiv(site.y, Chunk);
	site.place.theme = catalog.of(small->theme);
	// (A kind of a pack may take its place, by its small=)
	if (const auto* variant = catalog.smallOf(small->theme, land, which, infinite.seed())) {
		site.place.theme = *variant;
		site.place.theme.faction = small->theme;
	}
	site.place.small = 2 * land + which;
	site.place.croquis = which == 0 ? 1 + land : -1;
	site.place.id = SmallId(site.place.theme.kind, land, which);
	// (The level of its land : both small dungeons of a land alike, Places::smallLevel)
	site.place.level = places.smallLevel(infinite, land);
	site.place.map = mapnames::Chunk(cx, cy);
	site.place.x = site.x - cx * Chunk;
	site.place.y = site.y - cy * Chunk + 1;
	site.layout = GenerateSmall(site.place.theme, static_cast<std::uint64_t>(seed) * 1000003ULL + static_cast<std::uint64_t>(land) * 7919ULL + static_cast<std::uint64_t>(which) * 104729ULL + 17ULL);
	return site;
}

std::string dungeon::SmallId(const std::string& kind, const int land, const int which) {
	return "w_" + kind + "_petit_" + std::to_string(land) + std::to_string(which);
}

std::vector<std::pair<int, int>> dungeon::Surroundings(const Site& site) {
	// (An ellipse : the plaza of the tower, as it is drawn ; the foot of the others ; the way to its door)
	const auto tower = site.place.theme.faction == borders::Tower();
	// (A small dungeon : its door is smaller)
	const auto small = site.place.small >= 0;
	const auto wide = tower ? 9 : small ? 4 : 6, up = tower ? 12 : small ? 4 : 5, down = tower ? 8 : small ? 4 : 6;
	auto result = std::vector<std::pair<int, int>>{};
	for (auto y = -up; y <= down; y++) {
		for (auto x = -wide; x <= wide; x++) {
			const auto v = static_cast<double>(y) / (y < 0 ? up + 0.5 : down + 0.5), u = static_cast<double>(x) / (wide + 0.5);
			if (u * u + v * v <= 1. || std::abs(x) <= 1) {
				result.emplace_back(site.x + x, site.y + y);
			}
		}
	}
	return result;
}

bool dungeon::WriteFloor(const Floor& floor, const std::string& kind, const bool cold, const bool roof, const worldgen::RgbImage& corr, const std::string& folder) {
	const auto map = fs::path{ folder } / floor.name;
	if (fs::exists(map / "scripts.data")) {
		return false;
	}
	fs::create_directories(map);
	const auto text = [&map](const std::string& name, const std::string& content) {
		auto out = std::ofstream{ map / name, std::ios::binary | std::ios::trunc };
		if (!(out << content)) {
			throw std::runtime_error{ "dungeon : cannot write " + (map / name).string() };
		}
	};
	const std::pair<const std::vector<Tile>*, const char*> layers[] = { { &floor.base, "" }, { &floor.middle, "M" }, { nullptr, "T" } };
	for (const auto& [tiles, suffix] : layers) {
		auto image = worldgen::RgbImage{ floor.width, floor.height, 255, 255, 255 };
		for (auto y = 0; tiles != nullptr && y < floor.height; y++) {
			for (auto x = 0; x < floor.width; x++) {
				const auto tile = (*tiles)[static_cast<std::size_t>(y * floor.width + x)];
				if (tile != Tile::None) {
					const auto* colour = corr.at(FirstColumn + static_cast<int>(tile) % ChipsetTiles, static_cast<int>(tile) / ChipsetTiles);
					std::copy(colour, colour + 3, image.at(x, y));
				}
			}
		}
		worldgen::WriteFile((map / (floor.name + suffix + ".bmp")).string(), worldgen::EncodeBmp(image));
	}
	// The light : dim, warm, darker along the walls
	auto light = worldgen::RgbImage{ floor.width + 1, floor.height + 1 };
	for (auto y = 0; y <= floor.height; y++) {
		for (auto x = 0; x <= floor.width; x++) {
			auto open = 0;
			for (const auto& [dx, dy] : { std::pair{ 0, 0 }, std::pair{ -1, 0 }, std::pair{ 0, -1 }, std::pair{ -1, -1 } }) {
				open += floor.walk(x + dx, y + dy) ? 1 : 0;
			}
			const auto l = 190 + open * 11;
			auto* p = light.at(x, y);
			// (The tower : the light of the bolts, cold)
			p[0] = static_cast<std::uint8_t>(cold ? l - 10 : l + 8);
			p[1] = static_cast<std::uint8_t>(cold ? l - 8 : l);
			p[2] = static_cast<std::uint8_t>(cold ? l + 12 : l - 18);
			// (The roof : the light of the day)
			if (roof) {
				std::fill(p, p + 3, std::uint8_t{ 255 });
			}
		}
	}
	worldgen::WriteFile((map / (floor.name + "L.png")).string(), worldgen::EncodePng(light));
	text(floor.name + ".ini", "[Chipset]\nfile=./Resources/Dungeon/" + kind + ".png\n\n[Bgm]\nfile=./Music/Greencity.mp3\nvolume=1\n");
	auto events = std::string{ "x y declenchement(1:presser espace||2:sous le hero||0:automatique au chargement de la map) parametresSupplementaires" };
	for (const auto& event : floor.events) {
		events += "\n" + event;
	}
	text(floor.name + "E.txt", events + "\n");
	text("scripts.data", "");
	return true;
}

void dungeon::Write(const Site& site, const worldgen::RgbImage& corr, const std::string& folder) {
	{
		auto landmark = std::ofstream{ fs::path{ folder } / (site.place.id + ".landmark") };
		// (A kind of a pack : its name, its picture Menu/landmarks/<name>.png, its texts : Map.dungeonTheme)
		landmark << site.x << " " << site.y << (site.place.theme.variant.empty() ? "" : " " + site.place.theme.variant);
		// (A land that borrows the kind of another : its own number, the base's never)
		const auto faction = site.place.theme.faction;
		if (faction >= 0 && faction < borders::LandCount() && borders::Like(faction) != faction) {
			landmark << " land=" << faction;
		}
		landmark << "\n";
	}
	// (An ice cave : where a fall into a crevasse of its massif lands, its first floor, 2 blocks further in than where its door leads (not on
	// its way out, stepped on at once) : <id>.entry, WorldStreamer)
	if (site.place.small == IceSmall()) {
		const auto [sx, sy] = Start(site.layout);
		auto entry = std::ofstream{ fs::path{ folder } / (site.place.id + ".entry") };
		entry << site.place.id << "_0 " << sx << " " << sy - 2 << "\n";
	}
	auto floors = Build(site.layout, site.place);
	// The Croquis of its land : its canvas in its rest room (on the floor, the block below it free : the trainer stands there), its room's way
	// out back there
	if (site.place.croquis >= 0) {
		for (auto r = 0; r < static_cast<int>(site.layout.rooms.size()); r++) {
			const auto& room = site.layout.rooms[static_cast<std::size_t>(r)];
			if (room.kind != RoomKind::Rest) {
				continue;
			}
			const auto shape = Shape(site.layout, site.place, r);
			const auto spring = Spot(site.layout, site.place, r, 0);
			const auto wanted = Spot(site.layout, site.place, r, 1);
			const auto floor = [&](const int x, const int y) { return x >= 1 && x < RoomWidth - 1 && y >= 2 && y < RoomHeight - 1 && shape[static_cast<std::size_t>(y * RoomWidth + x)] == Ground::Floor; };
			auto best = std::optional<std::pair<int, std::pair<int, int>>>{};
			for (auto y = 3; y < RoomHeight - 3; y++) {
				for (auto x = 3; x < RoomWidth - 3; x++) {
					if (!floor(x, y) || !floor(x, y + 1) || std::abs(x - spring.first) + std::abs(y - spring.second) < 3) {
						continue;
					}
					const auto d = std::abs(x - wanted.first) + std::abs(y - wanted.second);
					if (!best || d < best->first) {
						best = std::pair{ d, std::pair{ x, y } };
					}
				}
			}
			if (best) {
				auto& f = floors[static_cast<std::size_t>(room.floor)];
				const auto x = room.x * RoomWidth + best->second.first, y = room.y * RoomHeight + best->second.second;
				f.events.push_back(std::to_string(x) + " " + std::to_string(y) + " 0 " + CroquisEvent(site.place.croquis, x, y));
				WriteFloor(CroquisRoom(site.place.croquis, f.name, x, y + 1), "atelier", false, false, corr, folder);
			}
			break;
		}
	}
	const auto tower = site.place.theme.faction == borders::Tower();
	if (tower) {
		floors.push_back(Roof(site.layout, site.place));
	}
	for (const auto& floor : floors) {
		const auto roof = floor.name == site.place.id + "_" + std::to_string(RoofFloor);
		if (!WriteFloor(floor, site.place.theme.chipset.empty() ? site.place.theme.kind : site.place.theme.chipset, tower, roof, corr, folder) || !tower) {
			continue;
		}
		// The tower : the floor of each room is a picture (ska GroundPictures), under the walls
		const auto map = fs::path{ folder } / floor.name;
		const auto text = [&map](const std::string& name, const std::string& content) {
			auto out = std::ofstream{ map / name, std::ios::binary | std::ios::trunc };
			if (!(out << content)) {
				throw std::runtime_error{ "dungeon : cannot write " + (map / name).string() };
			}
		};
		const auto designs = TowerDesigns(site.layout, site.place);
		auto pictures = std::string{};
		for (auto r = std::size_t{ 0 }; r < designs.size(); r++) {
			const auto& room = site.layout.rooms[r];
			if (floor.name == site.place.id + "_" + std::to_string(room.floor)) {
				pictures += std::to_string(room.x * RoomWidth) + " " + std::to_string(room.y * RoomHeight) + " ./Menu/tower_floor_" + std::to_string(designs[r]) + ".png\n";
			}
		}
		if (!pictures.empty()) {
			text("ground.txt", pictures);
			// (Its coils and its lamps on the walls : TowerLight)
			auto coils = std::string{};
			for (auto y = 0; y < floor.height; y++) {
				for (auto x = 0; x < floor.width; x++) {
					const auto face = static_cast<int>(floor.middle[static_cast<std::size_t>(y * floor.width + x)]) - static_cast<int>(Tile::TowerFace);
					if (face == 2 || face == 3) {
						coils += std::to_string(x) + " " + std::to_string(y) + " " + std::to_string(face) + "\n";
					}
				}
			}
			text("coils.txt", coils);
		}
	}
}

void dungeon::AddStone(const worldgen::Block& moat, const std::string& folder, const int cx, const int cy) {
	const auto x = moat.first;
	const auto y = moat.second + MoatWater + 2;
	if (worldgen::FloorDiv(x, worldgen::Chunk) != cx || worldgen::FloorDiv(y, worldgen::Chunk) != cy) {
		return;
	}
	const auto name = mapnames::Chunk(cx, cy);
	auto out = std::ofstream{ fs::path{ folder } / name / (name + "E.txt"), std::ios::binary | std::ios::app };
	out << x - cx * worldgen::Chunk << " " << y - cy * worldgen::Chunk << " 0 Levels/seed.miniska, place, " << x << ", " << y << "\n";
}

void dungeon::AddEntrance(const Site& site, const std::string& folder, const int cx, const int cy) {
	const auto name = mapnames::Chunk(cx, cy);
	if (name != site.place.map) {
		return;
	}
	const auto [sx, sy] = Start(site.layout);
	auto out = std::ofstream{ fs::path{ folder } / name / (name + "E.txt"), std::ios::binary | std::ios::app };
	// The foot of the trunk around the hollow : blocks nothing shows (the tree is drawn by the game, Landmarks)
	for (const auto& [dx, dy] : { std::pair{ -1, 0 }, std::pair{ 1, 0 }, std::pair{ -1, -1 }, std::pair{ 0, -1 }, std::pair{ 1, -1 } }) {
		out << site.place.x + dx << " " << site.place.y - 1 + dy << " 0 Levels/dungeon.miniska, place, trunk, " << site.x + dx << ", " << site.y + dy << ", " << site.place.id << ", "
			<< (dx + 1) + 3 * (dy + 1) << "\n";
	}
	// (The foot of the tower)
	if (site.place.theme.faction == borders::Tower()) {
		for (auto dy = -5; dy <= 0; dy++) {
			for (auto dx = -3; dx <= 3; dx++) {
				const auto trunk = (std::abs(dx) == 1 && dy == 0) || (std::abs(dx) <= 1 && dy == -1);
				if (trunk || (dx == 0 && dy == 0) || std::abs(dx) + std::max(0, -2 - dy) > 4) {
					continue;
				}
				out << site.place.x + dx << " " << site.place.y - 1 + dy << " 0 Levels/dungeon.miniska, place, trunk, " << site.x + dx << ", " << site.y + dy << ", " << site.place.id << ", "
					<< 100 + (dx + 3) + 7 * (dy + 5) << "\n";
			}
		}
	}
	out << site.place.x << " " << site.place.y - 1 << " 0 Levels/dungeon.miniska, place, entrance, " << site.x << ", " << site.y << ", " << site.place.id << ", 0, "
		<< site.place.id << "_0, " << sx << ", " << sy << ", " << site.place.theme.faction << (site.place.small >= 0 ? ", " + std::to_string(site.place.small) : std::string{}) << "\n";
}

