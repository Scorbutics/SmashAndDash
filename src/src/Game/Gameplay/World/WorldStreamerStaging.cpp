#include <set>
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

// A chunk staged for the map (WorldStreamer) : its paper and crossings, the Etudes and the lake, its seasons, its textures

using streamer::Surface;
using streamer::SummerCrossing;
using streamer::OneTint;

namespace {
	// The parts of a chunk staged, timed (SKA_PROFILE)
	const std::string StageBordersPart = "stage borders";
	const std::string StageSeasonsPart = "stage seasons";
	const std::string StageTexturesPart = "stage textures";
}

const worldgen::RgbImage& WorldStreamer::etudeDrawing(const std::string& name) {
	return drawing("Resources/Etude/" + name + ".png");
}

const worldgen::RgbImage& WorldStreamer::drawing(const std::string& path) {
	auto found = m_etudeDrawings.find(path);
	if (found == m_etudeDrawings.end()) {
		auto cell = worldgen::RgbImage{};
		try {
			cell = worldgen::ReadPng("./" + path);
		} catch (const std::exception& e) {
			SLOG(ska::LogLevel::Error) << "Borders : no drawing " << path << " : " << e.what();
		}
		found = m_etudeDrawings.emplace(path, std::move(cell)).first;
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
	constexpr auto Tile = units::BlockPixels;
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
	// The region of the water only (6 columns of the 4 first rows, 3 of the 4 next : Generation/Chipset InWaterRegion) : the cells beside it
	// are the chunk's own animated tiles
	for (auto y = 0; y < std::min(m_water.height, 8 * Tile); y++) {
		const auto columns = y < 4 * Tile ? 6 : 3;
		std::copy(m_water.at(0, y), m_water.at(0, y) + std::min(m_water.width, columns * Tile) * 3, chipset.at(0, y));
	}
}

void WorldStreamer::stageEtude(chunks::Images& images, const chunks::Coordinates c, const int k) {
	const auto* edges = borders();
	const auto& crossing = edges->plan().crossings[static_cast<std::size_t>(k)];
	const auto originX = m_grid.originX(c), originY = m_grid.originY(c);
	// (Its band and landings are within Paper / 2 + a landing of its middle, across and along)
	constexpr auto Reach = borders::Paper / 2 + 3;
	if (crossing.at.first < originX - Reach || crossing.at.first >= originX + units::ChunkBlocks + Reach
		|| crossing.at.second < originY - Reach || crossing.at.second >= originY + units::ChunkBlocks + Reach) {
		return;
	}
	const auto variable = [this](const std::string& name) { return m_variable ? m_variable(name) : 0; };
	const auto id = std::to_string(k);
	const auto state = borders::EtudeState{ (m_crossingSeason ? m_crossingSeason(k) : 0) - 1, variable("etude_" + id) == 1, variable("etude_" + id + "_fini") != 0 };
	using What = borders::EtudeCell;
	auto& ground = images.image[chunks::Ground];
	auto what = std::vector<What>(static_cast<std::size_t>(ground.width) * static_cast<std::size_t>(ground.height), borders::Cells::Out);
	const auto at = [&](const int x, const int y) -> What {
		if (x < 0 || y < 0 || x >= ground.width || y >= ground.height) {
			return borders::Cells::Out;
		}
		return what[static_cast<std::size_t>(y * ground.width + x)];
	};
	auto any = false;
	auto used = std::set<What>{};
	for (auto y = 0; y < ground.height; y++) {
		for (auto x = 0; x < ground.width; x++) {
			const auto cell = edges->etudeCell(k, originX + x, originY + y, state);
			what[static_cast<std::size_t>(y * ground.width + x)] = cell;
			any = any || cell != borders::Cells::Out;
			used.insert(cell);
		}
	}
	if (!any) {
		return;
	}
	// A wet Etude (some of its cells hold water : its script's) : the water first, all of it, nothing over it ; then the beds dried. The
	// others : their own ground, nothing over it
	const auto& etude = borders::EtudeOf(crossing);
	const auto wet = !borders::IsCave(etude) && borders::KindOf(etude).wet;
	if (wet) {
		ensureWater(images);
	}
	for (auto y = 0; y < ground.height; y++) {
		for (auto x = 0; x < ground.width; x++) {
			if (at(x, y) == borders::Cells::Out) {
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
			return w == borders::Cells::Out ? chunks::Depth::Land : borders::CellOf(w).shallow() ? chunks::Depth::Shallow : chunks::Depth::Deep;
		}, originX, originY);
	}
	// The floors, walked on ; then the walls (their ground replaced, as the floors : an object on a ground cell is drawn over the middle
	// layer) ; then the obstacles
	// (By their names : the same chipset whatever Etude defined its cells first)
	using Kind = borders::Cell::What;
	auto named = std::vector<What>(used.begin(), used.end());
	std::sort(named.begin(), named.end(), [](const What a, const What b) { return borders::CellOf(a).name < borders::CellOf(b).name; });
	for (const auto pass : { Kind::Floor, Kind::Wall }) {
		for (const auto cell : named) {
			const auto& c = borders::CellOf(cell);
			const auto wall = c.what == Kind::Wall || c.what == Kind::BedWall;
			if (cell == borders::Cells::Out || c.drawing.empty() || wall != (pass == Kind::Wall)) {
				continue;
			}
			chunks::Floor(images, m_corr, etudeDrawing(c.drawing), 1, 4, [&, cell = cell](int x, int y) { return at(x, y) == cell; }, wall);
		}
	}
	for (const auto cell : named) {
		if (const auto& c = borders::CellOf(cell); c.what == Kind::Obstacle) {
			chunks::Obstacle(images, m_corr, obstacleDrawing(c.sprite), [&, cell = cell](int x, int y) { return at(x, y) == cell; });
		}
	}
}

void WorldStreamer::stageLake(chunks::Images& images, const chunks::Coordinates c) {
	const auto& lake = m_places.lake();
	if (!lake) {
		return;
	}
	const auto originX = m_grid.originX(c), originY = m_grid.originY(c);
	const auto [mx, my] = lake->middle;
	if (mx + lake->water < originX || mx - lake->water >= originX + units::ChunkBlocks || my + lake->water < originY || my - lake->water >= originY + units::ChunkBlocks) {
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

void WorldStreamer::stageRing(chunks::Images& images, const chunks::Coordinates c) {
	if (m_heights == nullptr) {
		return;
	}
	const auto originX = m_grid.originX(c), originY = m_grid.originY(c);
	const auto near = [&](const dungeon::Places::Ring& r) {
		const auto reach = dungeon::Places::RingReach(r) + 3;
		return r.radius > 0 && r.summit.first + reach >= originX && r.summit.first - reach < originX + units::ChunkBlocks
			&& r.summit.second + reach >= originY && r.summit.second - reach < originY + units::ChunkBlocks;
	};
	for (const auto& ring : m_places.rings(*m_heights)) {
		if (!near(ring)) {
			continue;
		}
		const auto begin = std::chrono::steady_clock::now();
		const auto at = [&](const int x, const int y) {
			const dungeon::Places::Ring* which = nullptr;
			const auto kind = ringAt(originX + x, originY + y, &which);
			return which == &ring ? kind : chunks::RingKind::None;
		};
		const auto band = [&](const int x, const int y) { return at(x, y) != chunks::RingKind::None; };
		chunks::ClearObjects(images, m_corr, band, true);
		// (Its ground flat : a cliff under it would be a wall nobody sees on the arc opened, on the bed of the stream)
		chunks::Level(images, m_corr, band);
		const auto& t = ring.kind.textures;
		const auto drawn = chunks::Ring(images, m_corr, { &drawing(t[0]), &drawing(t[1]), &drawing(t[2]), &drawing(t[3]) }, ring.kind.colours, at, originX,
			originY);
		if (drawn > 0) {
			SLOG(ska::LogLevel::Info) << "Chunk " << m_grid.name(c) << " : " << drawn << " blocks of the ring of the peak (" << ring.kind.name << "), "
				<< std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - begin).count() << " us";
		}
	}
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

// The paper of the borders on the chunk : what stands there taken away, its blocks blanked, the way through each crossing
// made walkable ; the blocks of paper
int WorldStreamer::blankPaper(chunks::Images& images, const chunks::Coordinates c, const borders::Borders& edges) {
	const auto originX = m_grid.originX(c), originY = m_grid.originY(c);
	const auto crossingOf = [&](const int x, const int y) { return edges.crossingAt(originX + x, originY + y); };
	// The crossings : the summer one is shallow water (its bed once its stones are painted summer) ; the others stay paper until opened
	// (their obstacles : later)
	constexpr auto ApproachLong = 12.;
	const auto approach = [&](const int x, const int y) {
		const auto wx = originX + x, wy = originY + y;
		const auto& crossings = edges.plan().crossings;
		for (auto k = 0u; k < crossings.size(); k++) {
			if (std::abs(wx - crossings[k].at.first) > 40 || std::abs(wy - crossings[k].at.second) > 40) {
				continue;
			}
			const auto [u, t] = edges.crossingFrame(static_cast<int>(k), wx + 0.5, wy + 0.5);
			if (std::abs(u) <= borders::CrossingWidth / 2. + 1.5 && std::abs(t) <= borders::Paper / 2. + ApproachLong
				&& (edges.crossingAt(wx, wy) == static_cast<int>(k) || edges.landAt(wx, wy) != borders::PaperLand())) {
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
	if (m_heights != nullptr && m_places.peakAt(*m_heights, worldgen::RegionOf(originX, originY).first, worldgen::RegionOf(originX, originY).second) >= 0) {
		chunks::Blank(images, m_corr, [&](const int x, const int y) { return icedStair(originX + x, originY + y); });
	}
	// The way through each crossing and its approaches, a way on foot whatever the terrain there (terraces, rocks) : the generator does not
	// know the borders
	chunks::Level(images, m_corr, approach);
	return blank;
}

// The crossings out of the valley : flooded or dried by the season painted on their stones, the obstacles of the others
WorldStreamer::Crossed WorldStreamer::dressCrossings(chunks::Images& images, const chunks::Coordinates c, const borders::Borders& edges) {
	const auto originX = m_grid.originX(c), originY = m_grid.originY(c);
	const auto crossingOf = [&](const int x, const int y) { return edges.crossingAt(originX + x, originY + y); };
	auto flooded = 0, bed = 0, obstacles = 0;
	{
		auto& ground = images.image[chunks::Ground];
		auto dry = false;
		for (auto y = 0; y < ground.height; y++) {
			for (auto x = 0; x < ground.width; x++) {
				const auto k = crossingOf(x, y);
				// (Only in the band : on the banks their own ground, the water under the lip of the tear)
				if (k < 0 || !OneTint(edges.plan().crossings[static_cast<std::size_t>(k)]) || edges.paperAt(originX + x + 0.5, originY + y + 0.5, false) < -0.5) {
					continue;
				}
				// (Nothing stands there, taken above ; the water of the other crossings is their bed)
				if (!SummerCrossing(edges.plan().crossings[static_cast<std::size_t>(k)])) {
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
				if (k < 0 || edges.plan().crossings[static_cast<std::size_t>(k)].tints != 1 << season || crossingOpen(k)
					|| edges.paperAt(originX + x + 0.5, originY + y + 0.5, false) < -0.5) {
					return false;
				}
				return std::abs(edges.crossingFrame(k, originX + x + 0.5, originY + y + 0.5).second) <= 1.2;
			});
		}
		// The kinds of moat (EDGE "moat <kind>" : Data/World/moats) : their obstacle all over their band (what stood there taken away ; a kind
		// drawn as paper : bare paper, a wall, its torn edge drawn by paperMask), but on the way through of a ford while its region is in the
		// season of that ford
		if (edges.hasMoats()) {
			auto sheets = std::set<int>{};
			for (auto l = 0; l < borders::LandCount(); l++) {
				const auto kind = borders::MoatOf(borders::LandOf(l));
				if (borders::IsMoatLand(borders::LandOf(l)) && !kind.water()) {
					sheets.insert(kind.paper ? 0 : kind.sheet);
				}
			}
			for (const auto sheet : sheets) {
				const auto band = [&](const int x, const int y, bool& open) {
					auto way = false;
					auto land = borders::PaperLand();
					auto ford = -1;
					if (edges.moatAt(originX + x, originY + y, way, &land, &ford) < 1.) {
						return false;
					}
					const auto kind = borders::MoatOf(land);
					if (kind.water() || (kind.paper ? 0 : kind.sheet) != sheet) {
						return false;
					}
					open = way && moatOpen(originX + x, originY + y, land, ford);
					return true;
				};
				chunks::ClearObjects(images, m_corr, [&](const int x, const int y) { auto open = false; return band(x, y, open); }, true);
				if (sheet == 0) {
					obstacles += chunks::Blank(images, m_corr, [&](const int x, const int y) { auto open = false; return band(x, y, open) && !open; });
				} else {
					obstacles += chunks::Obstacle(images, m_corr, obstacleDrawing(sheet), [&](const int x, const int y) { auto open = false; return band(x, y, open) && !open; });
				}
			}
		}
		// (Painted summer : its bed, walked on ; the water in the way through of the other crossings : their bed, always)
		bed = chunks::Dry(images, m_corr, [&](const int x, const int y) {
			const auto k = crossingOf(x, y);
			if (k < 0 || !OneTint(edges.plan().crossings[static_cast<std::size_t>(k)]) || edges.paperAt(originX + x + 0.5, originY + y + 0.5, false) < -0.5) {
				return chunks::Depth::Land;
			}
			return !SummerCrossing(edges.plan().crossings[static_cast<std::size_t>(k)]) || dry ? chunks::Depth::Shallow : chunks::Depth::Land;
		}, originX, originY);
	}
	return { flooded, bed, obstacles };
}

// The bare paper of the chunk as PaperLook draws it ; "any" : something of it is paper or faded
WorldStreamer::ChunkPaper WorldStreamer::paperMask(const chunks::Coordinates c, const borders::Borders& edges, bool& any) {
	const auto originX = m_grid.originX(c), originY = m_grid.originY(c);
	const auto crossingOf = [&](const int x, const int y) { return edges.crossingAt(originX + x, originY + y); };
	// (A crossing that needs more than one tint, between two lands, out of them : paper still, its obstacles to come)
	const auto closedPaper = [&](const int x, const int y) {
		const auto k = crossingOf(x, y);
		return k >= 0 && !OneTint(edges.plan().crossings[static_cast<std::size_t>(k)]) && borders::EtudeOf(edges.plan().crossings[static_cast<std::size_t>(k)]).empty();
	};
	constexpr auto Side = units::ChunkBlocks;
	const auto alphaOf = [](const double in) { return static_cast<std::uint8_t>(in <= 0. ? 255 : PaperAlpha * std::min(in, PaperFar) / PaperFar); };
	// (The blank hole near this chunk, not cleared : its middle ; a hole stands well inside its region, the one of the middle of the chunk)
	const auto hole = [&]() -> std::optional<worldgen::Block> {
		const auto [rx, ry] = worldgen::RegionOf(originX + Side / 2, originY + Side / 2);
		const auto site = m_heights != nullptr ? m_places.hole(*m_heights, rx, ry) : std::nullopt;
		const auto near = site && site->first >= originX - dungeon::HoleCore && site->first < originX + Side + dungeon::HoleCore
			&& site->second >= originY - dungeon::HoleCore && site->second < originY + Side + dungeon::HoleCore;
		return near && holeAt(site->first, site->second) ? site : std::nullopt;
	}();
	// (A kind of moat drawn as paper : its band, torn, but on the way of a ford opened ; -1e9 : none)
	const auto miasm = [&](const double px, const double py) {
		if (!edges.hasMoats()) {
			return -1e9;
		}
		const auto band = edges.moatBand(px, py);
		if (!band || !borders::MoatOf(band->land).paper) {
			return -1e9;
		}
		const auto bx = static_cast<int>(std::floor(px)), by = static_cast<int>(std::floor(py));
		return band->ford >= 0 && moatOpen(bx, by, band->land, band->ford) ? std::min(band->inside, band->way) : band->inside;
	};
	auto paper = ChunkPaper{};
	paper.kind.assign(static_cast<std::size_t>(Side) * Side, 0);
	paper.alpha.assign(static_cast<std::size_t>(Side) * Side * PaperParts * PaperParts, 255);
	for (auto y = 0; y < Side; y++) {
		for (auto x = 0; x < Side; x++) {
			const auto inAt = [&](const double px, const double py) {
				const auto bx = static_cast<int>(std::floor(px)) - originX, by = static_cast<int>(std::floor(py)) - originY;
				const auto in = edges.paperAt(px, py);
				// (A blank hole : its core bare paper, walked on : Places hole)
				const auto core = hole ? dungeon::HoleCore + 0.5 - std::hypot(px - hole->first - 0.5, py - hole->second - 0.5) : -1e9;
				return std::max({ core, miasm(px, py), in < 0. && bx >= 0 && by >= 0 && bx < Side && by < Side && closedPaper(bx, by) ? 1.5 : in });
			};
			const auto middle = inAt(originX + x + 0.5, originY + y + 0.5);
			const auto k = static_cast<std::size_t>(y * Side + x);
			// (A crossing with no season painted on its stones : faded, drawn as is but washed out)
			if (const auto crossing = crossingOf(x, y); crossing >= 0 && !closedPaper(x, y) && (!m_crossingSeason || m_crossingSeason(crossing) == 0)
				&& edges.paperAt(originX + x + 0.5, originY + y + 0.5, false) >= -0.5) {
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
	return paper;
}

void WorldStreamer::stageBorders(Staging& staging) {
	const auto c = staging.at;
	const auto name = m_grid.name(c);
	auto& images = staging.images;
	auto& drawn = staging.drawn;
	// The bare paper (World/Borders) : before the seasons (their copies of the chipset have its cells). Its walls are the blocks the
	// borders say (landAt) ; the edge drawn is smooth (paperAt) : a value each quarter of a block where it goes through
	const auto* edges = borders();
	if (edges == nullptr) {
		return;
	}
	const auto profiled = ska::Profiler::Scope{ StageBordersPart };
	const auto begin = std::chrono::steady_clock::now();
	const auto blank = blankPaper(images, c, *edges);
	const auto crossed = dressCrossings(images, c, *edges);
	// (The Etudes : their own blocks ; their cells keep the colours they are drawn with, whatever the season : drawn)
	drawn.first = images.image[chunks::Chipset].height / static_cast<int>(BlockSize);
	for (auto k = 0u; k < edges->plan().crossings.size(); k++) {
		if (!borders::EtudeOf(edges->plan().crossings[k]).empty()) {
			stageEtude(images, c, static_cast<int>(k));
		}
	}
	stageLake(images, c);
	stageRing(images, c);
	drawn.second = images.image[chunks::Chipset].height / static_cast<int>(BlockSize);
	auto any = false;
	// (The end of the game : the borders drawn on, Levels/white.miniska ; their paper is a sketch of the land under it, walked on)
	const auto drawnOn = m_variable && m_variable("bords_dessines") != 0;
	auto paper = paperMask(c, *edges, any);
	if (any && !drawnOn) {
		staging.paper = std::move(paper);
	} else {
		staging.paper = ChunkPaper{};
	}
	if (blank > 0 || any) {
		SLOG(ska::LogLevel::Info) << "Chunk " << name << " : " << blank << " blocks of paper, " << crossed.flooded << " of a crossing flooded, " << crossed.bed << " dried, " << crossed.obstacles << " of obstacles, "
			<< std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - begin).count() << " us";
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
			if (x >= 0 && y >= 0 && x < units::ChunkBlocks && y < units::ChunkBlocks) {
				return seasons->blocks[static_cast<std::size_t>(y * units::ChunkBlocks + x)];
			}
			if (const auto valley = valleyMix(originX + x + 0.5, originY + y + 0.5); valley) {
				return chunks::Main(*valley);
			}
			return chunks::Main(chunks::MixAt(around, static_cast<float>(worldgen::FloorMod(c.x, worldgen::RegionChunks) * units::ChunkBlocks + x),
				static_cast<float>(worldgen::FloorMod(c.y, worldgen::RegionChunks) * units::ChunkBlocks + y), originX + x, originY + y));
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
		// (The eternal snow of a peak : its water is ice whatever the season, but a few open pools, patches of about 6 blocks, where the
		// swimmers of the ice surface)
		const auto region = worldgen::RegionOf(originX, originY);
		const auto snowy = m_heights != nullptr && m_places.peakAt(*m_heights, region.first, region.second) >= 0;
		const auto underSnow = [&](const int x, const int y) {
			return snowy && peakAt(originX + x, originY + y) >= 0 && !openPool(originX + x, originY + y);
		};
		if (has(chunks::Season::Winter) || snowy) {
			frozen = chunks::Freeze(images, m_corr, [&](int x, int y) {
				return (season(x, y) == chunks::Season::Winter || underSnow(x, y)) && (m_borders == nullptr || m_borders->crossingAt(m_grid.originX(c) + x, m_grid.originY(c) + y) < 0);
			});
		}
		// The snowdrifts of the massif (footingAt) : a heap of snow drawn over its open snowy ground, nothing standing there (Sprites/Charsets/
		// pnj1072 : tools/assets/abilities3d.sh), over the ground cell most of them have
		if (snowy) {
			auto& ground = images.image[chunks::Ground];
			const auto open = [&](const int x, const int y) {
				for (const auto layer : { chunks::Middle, chunks::Top }) {
					const auto& image = images.image[layer];
					if (x < image.width && y < image.height && !(image.at(x, y)[0] == 255 && image.at(x, y)[1] == 255 && image.at(x, y)[2] == 255)) {
						return false;
					}
				}
				return true;
			};
			const auto drift = [&](const int x, const int y) {
				return peakAt(originX + x, originY + y) >= 0 && depthAt(originX + x, originY + y) == chunks::Depth::Land && driftPatch(originX + x, originY + y) && open(x, y)
					&& !crevasseAt(originX + x, originY + y);
			};
			// (The crevasses : their crack drawn over the ground, seen coming ; nothing standing there)
			const auto crevasse = [&](const int x, const int y) { return open(x, y) && crevasseAt(originX + x, originY + y); };
			auto counts = std::map<std::pair<int, int>, int>{};
			auto cellOf = std::map<std::uint32_t, std::pair<int, int>>{};
			for (auto y = 0; y < m_corr.height; y++) {
				for (auto x = 0; x < m_corr.width; x++) {
					const auto* p = m_corr.at(x, y);
					cellOf.emplace((static_cast<std::uint32_t>(p[0]) << 16U) | (static_cast<std::uint32_t>(p[1]) << 8U) | p[2], std::make_pair(x, y));
				}
			}
			for (auto y = 0; y < ground.height; y++) {
				for (auto x = 0; x < ground.width; x++) {
					if (drift(x, y) || crevasse(x, y)) {
						const auto* p = ground.at(x, y);
						if (const auto found = cellOf.find((static_cast<std::uint32_t>(p[0]) << 16U) | (static_cast<std::uint32_t>(p[1]) << 8U) | p[2]); found != cellOf.end()) {
							counts[found->second]++;
						}
					}
				}
			}
			if (!counts.empty()) {
				const auto base = std::max_element(counts.begin(), counts.end(), [](const auto& a, const auto& b) { return a.second < b.second; })->first;
				chunks::Floor(images, m_corr, obstacleDrawing(DriftSheet), base.first, base.second, drift);
				chunks::Floor(images, m_corr, obstacleDrawing(CrevasseSheet), base.first, base.second, crevasse);
			}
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

class WorldStreamer::Parts : public ska::streaming::ChunkStaging {
public:
	Parts(WorldStreamer& streamer, Staging staging) : m_streamer(streamer), m_staging(std::move(staging)) {}

	// (All of them in a step : 90 ms on a phone)
	bool advance() override {
		if (m_staging.part == 0) {
			m_streamer.stageBorders(m_staging);
		} else if (m_staging.part == 1) {
			m_streamer.stageSeasons(m_staging);
		} else {
			m_staged = m_streamer.stageTextures(m_staging);
			return true;
		}
		m_staging.part++;
		return false;
	}

	void commit() override {
		m_streamer.commit(std::move(*m_staged));
	}

private:
	WorldStreamer& m_streamer;
	Staging m_staging;
	std::optional<Staged> m_staged;
};

std::unique_ptr<ska::streaming::ChunkStaging> WorldStreamer::stage(const chunks::Coordinates c, chunks::Images images) {
	return std::make_unique<Parts>(*this, stageBegin(c, std::move(images)));
}
