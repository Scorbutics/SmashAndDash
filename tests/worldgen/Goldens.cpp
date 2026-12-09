#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <optional>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>
#include "Goldens.h"
#include "Game/Gameplay/World/Generation/Chipset.h"
#include "Game/Gameplay/World/Generation/Climate.h"
#include "Game/Gameplay/World/Generation/Files.h"
#include "Game/Gameplay/World/Generation/Infinite.h"
#include "Game/Gameplay/World/Generation/Layers.h"
#include "Game/Gameplay/World/Generation/Noise.h"
#include "Game/Gameplay/World/Generation/Region.h"
#include "Game/Gameplay/World/Generation/Terrain.h"
#include "Game/Gameplay/World/Generation/Villages.h"

namespace {
	using Out = std::vector<std::string>;

	// The bytes of values, summed up
	class Sum {
	public:
		template <class T>
		Sum& put(T value) {
			unsigned char bytes[sizeof(T)];
			std::memcpy(bytes, &value, sizeof(T));
			m_data.insert(m_data.end(), bytes, bytes + sizeof(T));
			return *this;
		}

		template <class Bytes>
		Sum& bytes(const Bytes& values) {
			for (const auto v : values) {
				m_data.push_back(static_cast<unsigned char>(v));
			}
			return *this;
		}

		// The looks of a corner : the drawn biomes', then the looks of the packs when there are (none : as the corners of 4 biomes were)
		Sum& corner(const worldgen::Corner& c) {
			auto used = std::size_t{ worldgen::BiomeCount };
			for (auto k = used; k < c.size(); k++) {
				if (c[k] != 0) {
					used = c.size();
				}
			}
			for (auto k = std::size_t{ 0 }; k < used; k++) {
				m_data.push_back(c[k]);
			}
			return *this;
		}

		std::string str() const {
			auto h = 0xcbf29ce484222325ULL;
			for (const auto b : m_data) {
				h ^= b;
				h *= 0x100000001b3ULL;
			}
			return std::to_string(h);
		}

	private:
		std::vector<unsigned char> m_data;
	};

	template <class Bytes>
	std::string Of(const Bytes& values) {
		return Sum{}.bytes(values).str();
	}

	template <class... Words>
	std::string Line(const Words&... words) {
		auto line = std::string{};
		const auto add = [&line](const auto& word) {
			if (!line.empty()) {
				line += ' ';
			}
			if constexpr (std::is_arithmetic_v<std::decay_t<decltype(word)>>) {
				line += std::to_string(word);
			} else {
				line += word;
			}
		};
		(add(words), ...);
		return line;
	}

	std::string Join(const std::vector<std::string>& parts, const std::string& separator) {
		auto text = std::string{};
		for (auto i = 0u; i < parts.size(); i++) {
			text += (i ? separator : std::string{}) + parts[i];
		}
		return text;
	}

	// A number as the first golden files wrote it (the shortest text that reads back)
	std::string Number(double value) {
		char buffer[64];
		const auto magnitude = std::fabs(value);
		const auto format = value == 0.0 || (magnitude >= 1e-4 && magnitude < 1e16) ? std::chars_format::fixed : std::chars_format::scientific;
		const auto end = std::to_chars(buffer, buffer + sizeof(buffer), value, format).ptr;
		auto text = std::string(buffer, end);
		if (format == std::chars_format::fixed && text.find('.') == std::string::npos) {
			text += ".0";
		}
		return text;
	}

	std::string Hex(const std::string& text) {
		static const char* digits = "0123456789abcdef";
		auto out = std::string{};
		for (const auto c : text) {
			const auto b = static_cast<unsigned char>(c);
			out += digits[b >> 4];
			out += digits[b & 15];
		}
		return out;
	}

	// A set of blocks, sorted
	template <class Blocks>
	std::string Cells(const Blocks& blocks) {
		auto sorted = std::vector<worldgen::Block>(blocks.begin(), blocks.end());
		std::sort(sorted.begin(), sorted.end());
		auto sum = Sum{};
		for (const auto& [x, y] : sorted) {
			sum.put<std::int32_t>(x).put<std::int32_t>(y);
		}
		return sum.str();
	}

	// Blocks in their order
	std::string Path(const std::vector<worldgen::Block>& path) {
		auto sum = Sum{};
		for (const auto& [x, y] : path) {
			sum.put<std::int32_t>(x).put<std::int32_t>(y);
		}
		return sum.str();
	}

	// A distance of blocks
	template <class Near>
	std::string Distances(const Near& near) {
		auto sum = Sum{};
		for (const auto& [c, d] : near) {
			sum.template put<std::int32_t>(c.first).template put<std::int32_t>(c.second).template put<std::int32_t>(d);
		}
		return sum.str();
	}

	template <class Cells>
	std::string Grounds(const Cells& cells) {
		auto sum = Sum{};
		for (const auto& c : cells) {
			sum.put(static_cast<std::uint8_t>(c.ground)).put(static_cast<std::uint8_t>(c.level));
		}
		return sum.str();
	}

	// A grid of tiles : by rows (";"), the tiles of a row (",")
	template <class Name>
	std::string Grid(const std::vector<worldgen::TileId>& tiles, int width, const Name& name) {
		auto text = std::string{};
		for (auto i = 0u; i < tiles.size(); i++) {
			if (i > 0) {
				text += i % static_cast<unsigned>(width) == 0 ? ";" : ",";
			}
			text += name(tiles[i]);
		}
		return Of(text);
	}

	std::vector<std::uint8_t> FileBytes(const std::filesystem::path& path) {
		auto in = std::ifstream{ path, std::ios::binary };
		return std::vector<std::uint8_t>(std::istreambuf_iterator<char>{ in }, std::istreambuf_iterator<char>{});
	}

	// The pixels of a 24 bits BMP
	worldgen::RgbImage DecodeBmp(const std::vector<std::uint8_t>& file) {
		const auto get32 = [&file](std::size_t at) {
			return static_cast<std::int32_t>(file.at(at) | (file.at(at + 1) << 8) | (file.at(at + 2) << 16) | (static_cast<std::uint32_t>(file.at(at + 3)) << 24));
		};
		if (file.size() < 54 || file[28] != 24) {
			throw std::runtime_error{ "not a 24 bits BMP" };
		}
		const auto offset = static_cast<std::size_t>(get32(10));
		const auto width = get32(18);
		const auto height = get32(22);
		const auto rows = height < 0 ? -height : height;
		const auto stride = (static_cast<std::size_t>(width) * 3 + 3) / 4 * 4;
		auto image = worldgen::RgbImage{ width, rows };
		for (auto y = 0; y < rows; y++) {
			const auto line = static_cast<std::size_t>(height < 0 ? y : rows - 1 - y);
			for (auto x = 0; x < width; x++) {
				const auto* p = &file.at(offset + line * stride + static_cast<std::size_t>(x) * 3);
				auto* out = image.at(x, y);
				out[0] = p[2];
				out[1] = p[1];
				out[2] = p[0];
			}
		}
		return image;
	}

	// A file of a world : the bytes of a text, the size and the pixels of an image
	std::string FileSum(const std::filesystem::path& path) {
		const auto bytes = FileBytes(path);
		const auto ext = path.extension().string();
		if (ext != ".bmp" && ext != ".png" && ext != ".col" && ext != ".prop" && ext != ".mask") {
			return Of(bytes);
		}
		const auto image = ext == ".bmp" ? DecodeBmp(bytes) : worldgen::DecodePng(bytes);
		return Sum{}.put<std::int32_t>(image.width).put<std::int32_t>(image.height).bytes(image.rgb).str();
	}

	// A temporary folder, removed at the end (two runs at once, of two worktrees : not the same)
	struct OwnFolder {
		std::filesystem::path path;
		explicit OwnFolder(const std::string& name)
			: path(std::filesystem::temp_directory_path() / ("sad_worldgen_test_" + name + "_" + std::to_string(std::random_device{}()))) {
			std::filesystem::remove_all(path);
		}
		~OwnFolder() { std::filesystem::remove_all(path); }
	};

	// The files written, summed up, in the order of their names (their wild chromis, Monsters/ : the lines "spawns")
	void Files(Out& out, const std::string& head, const std::filesystem::path& root) {
		auto lines = Out{};
		for (const auto& entry : std::filesystem::recursive_directory_iterator{ root }) {
			if (entry.is_regular_file() && entry.path().parent_path().filename() != "Monsters") {
				lines.push_back(Line(head, std::filesystem::relative(entry.path(), root).generic_string(), FileSum(entry.path())));
			}
		}
		std::sort(lines.begin(), lines.end());
		out.insert(out.end(), lines.begin(), lines.end());
	}

	std::ifstream Resource(const std::string& path) {
		auto file = std::ifstream{ path };
		if (!file.good()) {
			throw std::runtime_error{ "cannot read " + path + " (run from the root of the repository)" };
		}
		return file;
	}

	const worldgen::Shapes& TheShapes() {
		static const auto shapes = [] {
			auto file = Resource("Resources/Worldgen/shapes.txt");
			return worldgen::Shapes::Parse(file);
		}();
		return shapes;
	}

	const std::vector<worldgen::RoomTemplate>& Templates() {
		static const auto templates = worldgen::LoadRoomTemplates("Resources/Worldgen/rooms");
		return templates;
	}

	const worldgen::SpawnTable& TheSpawns() {
		static const auto spawns = worldgen::LoadSpawns("Data/World/spawns.txt");
		return spawns;
	}

	const worldgen::Atlas& TheAtlas() {
		static const auto atlas = [] {
			auto index = Resource("Resources/Worldgen/tiles.txt");
			auto painted = Resource("Resources/Worldgen/painted.txt");
			auto masks = Resource("Resources/Worldgen/masks.txt");
			return worldgen::Atlas{ worldgen::ReadPng("Resources/Worldgen/tiles.png"), index, worldgen::ReadPng("Resources/Worldgen/painted.png"), painted,
				worldgen::ReadPng("Resources/Worldgen/masks.png"), masks };
		}();
		return atlas;
	}

	// ---------------------------------------------------------------- the finite world

	void Noise(Out& out) {
		const long long hashed[][3] = { { 0, 0, 0 }, { 5, -3, 7 }, { -12, 40, 1234 }, { 123456, 654321, 99 } };
		for (const auto& a : hashed) {
			out.push_back(Line("h01", a[0], a[1], a[2], Number(worldgen::H01(a[0], a[1], a[2]))));
		}
		struct Point { double x, y; int seed, octaves; };
		for (const auto& p : { Point{ 0.5, 0.25, 7, 4 }, Point{ -3.7, 12.9, 42, 3 }, Point{ 100.0 / 30.0, 7.0 / 11.0, 57, 2 } }) {
			out.push_back(Line("fbm", Number(p.x), Number(p.y), p.seed, p.octaves, Number(worldgen::Fbm(p.x, p.y, p.seed, p.octaves))));
		}
	}

	// The wild chromis of each kind of chunk, as a chunk writes them : the levels of the table (zone 0 : the finite
	// world) and of a few zones of the infinite world
	void Spawns(Out& out) {
		for (const auto* kind : { "meadow", "autumn", "snow", "desert", "ocean" }) {
			for (const auto zone : { 0, 1, 9, 40 }) {
				const auto files = worldgen::SpawnFiles(TheSpawns(), kind, zone);
				out.push_back(Line("spawns", kind, zone, files.size()));
				for (auto i = 0u; i < files.size(); i++) {
					out.push_back(Line("spawn", kind, zone, std::to_string(i) + ".ini", Of(files[i])));
				}
			}
		}
	}

	void Climate(Out& out, std::int64_t seed, const worldgen::Climate& climate) {
		auto labels = Sum{}, relief = Sum{}, height = Sum{};
		for (auto y = 0; y < climate.height(); y++) {
			for (auto x = 0; x < climate.width(); x++) {
				labels.put(static_cast<std::uint8_t>(climate.label(x, y)));
				relief.put<double>(climate.relief(x, y));
				height.put<double>(climate.rawHeight(x, y));
			}
		}
		auto chunks = std::string{};
		for (auto cy = 0; cy < 8; cy++) {
			for (auto cx = 0; cx < 8; cx++) {
				chunks += std::to_string(static_cast<int>(climate.chunkBiome(cx, cy)));
			}
		}
		out.push_back(Line("labels", seed, labels.str()));
		out.push_back(Line("relief", seed, relief.str()));
		out.push_back(Line("chunks", seed, chunks));
		out.push_back(Line("height", seed, height.str()));
	}

	std::string Village(const worldgen::Village& v) {
		return Line(v.center.first, v.center.second, static_cast<int>(v.biome));
	}

	std::string Shape(const worldgen::Village& v) {
		return Line(v.buildings.size(), Of(v.buildingsRepr()), Cells(v.road), Cells(v.footprint), Cells(v.flowers), Cells(v.yard), Cells(v.pond), Cells(v.pondRing));
	}

	void Plan(Out& out, std::int64_t seed, const worldgen::WorldPlan& plan) {
		out.push_back(Line("town", seed, plan.town().first, plan.town().second));
		for (auto i = 0u; i < plan.villages().size(); i++) {
			const auto& v = plan.villages()[i];
			out.push_back(Line("village", seed, i, Village(v), Hex(v.name), Shape(v)));
		}
		auto weights = Sum{}, mixes = Sum{};
		for (auto y = 0; y < plan.climate().height(); y++) {
			for (auto x = 0; x < plan.climate().width(); x++) {
				for (auto b = std::size_t{ 0 }; b < plan.kinds(); b++) {
					weights.put<double>(plan.weight(x, y, static_cast<worldgen::Kind>(b)));
				}
				for (const auto& [i, j] : { std::pair<int, int>{ x, y }, { x + 1, y }, { x, y + 1 }, { x + 1, y + 1 } }) {
					mixes.corner(plan.corner(i, j));
				}
			}
		}
		out.push_back(Line("near", seed, Distances(plan.nearVillage())));
		out.push_back(Line("weights", seed, weights.str()));
		out.push_back(Line("mixes", seed, mixes.str()));
	}

	void Terrain(Out& out, std::int64_t seed, const worldgen::Terrain& terrain) {
		out.push_back(Line("routes", seed, Cells(terrain.routes()), terrain.routePaths().size()));
		for (const auto& route : terrain.routePaths()) {
			out.push_back(Line("route", seed, route.from, route.to, route.path.size(), Path(route.path)));
		}
		auto cells = std::vector<worldgen::Cell>{};
		for (auto y = 0; y < terrain.height(); y++) {
			for (auto x = 0; x < terrain.width(); x++) {
				cells.push_back(terrain.cell(x, y));
			}
		}
		out.push_back(Line("nearroute", seed, Distances(terrain.nearRoute())));
		out.push_back(Line("terrain", seed, Grounds(cells)));
		out.push_back(Line("stairs", seed, Cells(terrain.stairs())));
		for (const auto& p : terrain.pois()) {
			out.push_back(Line("poi", seed, p.kind, p.x, p.y, p.w, p.h, Path(p.spur), static_cast<int>(p.biome)));
		}
	}

	// The blocks x0 .. x0 + width - 1, y0 .. of a world
	struct Window {
		int x0, y0, width, height;
	};

	std::vector<worldgen::TileId> Layer(const worldgen::World& world, const Window& w, worldgen::Layer layer) {
		auto tiles = std::vector<worldgen::TileId>{};
		for (auto y = w.y0; y < w.y0 + w.height; y++) {
			for (auto x = w.x0; x < w.x0 + w.width; x++) {
				tiles.push_back(world.tile(layer, x, y));
			}
		}
		return tiles;
	}

	const std::pair<const char*, worldgen::Layer> LayerNames[] = {
		{ "base", worldgen::Layer::Base }, { "middle", worldgen::Layer::Middle }, { "top", worldgen::Layer::Top }
	};

	// The blocks walked on, taken, their objects, items, events and light : "kind head value"
	void Contents(Out& out, const std::string& prefix, const std::string& head, const worldgen::World& world, const Window& w,
		const std::vector<std::pair<int, int>>& chunks) {
		auto walk = Sum{}, objects = Sum{}, items = Sum{}, light = Sum{};
		for (auto y = w.y0; y < w.y0 + w.height; y++) {
			for (auto x = w.x0; x < w.x0 + w.width; x++) {
				walk.put(static_cast<std::uint8_t>(world.walk(x, y) ? 1 : 0));
			}
		}
		for (const auto& [c, v] : world.objects()) {
			objects.put<std::int32_t>(c.first).put<std::int32_t>(c.second).put<double>(v);
		}
		for (const auto& item : world.items()) {
			items.put<std::int32_t>(item.x).put<std::int32_t>(item.y).put<std::int32_t>(item.item);
		}
		auto events = std::vector<std::string>{};
		for (const auto& [cx, cy] : chunks) {
			events.push_back(Join(world.chunkEvents(cx, cy), "\n"));
		}
		for (auto j = 0; j <= w.height; j++) {
			for (auto i = 0; i <= w.width; i++) {
				light.bytes(world.cornerLight(w.x0 + i, w.y0 + j));
			}
		}
		out.push_back(Line(prefix + "walk", head, walk.str()));
		out.push_back(Line(prefix + "taken", head, Cells(world.taken())));
		out.push_back(Line(prefix + "objects", head, objects.str()));
		out.push_back(Line(prefix + "items", head, items.str()));
		out.push_back(Line(prefix + "events", head, Of(Join(events, "\f"))));
		out.push_back(Line(prefix + "light", head, light.str()));
	}

	template <class Name>
	std::string RoomSums(const worldgen::Room& room, const Name& name) {
		return Line(room.templateName, Of(Join(room.rows, "\n")), Grid(room.base, room.width, name), Grid(room.middle, room.width, name),
			Of(room.walk), Of(Join(room.events, "\n")));
	}

	void Layers(Out& out, std::int64_t seed, const worldgen::World& world) {
		const auto w = Window{ 0, 0, world.width(), world.height() };
		auto keys = std::vector<std::string>{};
		for (auto t = 0; t < static_cast<int>(world.tiles().size()); t++) {
			keys.push_back("(" + world.tiles().key(t) + ", " + (world.tiles().walkable(t) ? "True" : "False") + ")");
		}
		out.push_back(Line("tiles", seed, world.tiles().size(), Of(Join(keys, "\n"))));
		const auto name = [](worldgen::TileId tile) { return worldgen::TileName(tile); };
		for (const auto& [text, layer] : LayerNames) {
			out.push_back(Line("layer", seed, text, Grid(Layer(world, w, layer), w.width, name)));
		}
		auto chunks = std::vector<std::pair<int, int>>{};
		for (auto cy = 0; cy < w.height / worldgen::Chunk; cy++) {
			for (auto cx = 0; cx < w.width / worldgen::Chunk; cx++) {
				chunks.push_back({ cx, cy });
			}
		}
		Contents(out, "", std::to_string(seed), world, w, chunks);
		for (auto i = 0u; i < world.rooms().size(); i++) {
			out.push_back(Line("room", seed, i, RoomSums(world.rooms()[i], name)));
		}
	}

	using ChipGrid = std::vector<std::vector<std::optional<worldgen::TileUse>>>;

	// A chipset : its sizes, its images, its water, the cells of the blocks of its maps
	std::string ChipsetSums(const worldgen::Chipset& chip, const std::vector<ChipGrid>& grids) {
		auto rows = std::vector<std::string>{};
		for (const auto& grid : grids) {
			for (const auto& line : grid) {
				auto cells = std::vector<std::string>{};
				for (const auto& use : line) {
					if (!use) {
						cells.push_back("-");
					} else {
						const auto& cell = chip.cells.at(*use);
						cells.push_back(std::to_string(cell.first) + "_" + std::to_string(cell.second));
					}
				}
				rows.push_back(Join(cells, ","));
			}
		}
		auto water = std::vector<std::string>{};
		for (const auto& [x, y] : chip.water) {
			water.push_back("(" + std::to_string(x) + ", " + std::to_string(y) + ")");
		}
		return Line(chip.rows, chip.used, Of(chip.image.rgb), Of(chip.col.rgb), Of("[" + Join(water, ", ") + "]"), Of(Join(rows, ";")), Of(chip.mask.rgb));
	}

	void Chipsets(Out& out, std::int64_t seed, const worldgen::World& world) {
		auto images = worldgen::TileImages{ TheAtlas(), world.tiles() };
		for (auto cy = 0; cy < world.height() / worldgen::Chunk; cy++) {
			for (auto cx = 0; cx < world.width() / worldgen::Chunk; cx++) {
				auto grids = std::vector<ChipGrid>{};
				for (const auto& named : LayerNames) {
					auto grid = ChipGrid{};
					for (auto y = cy * worldgen::Chunk; y < (cy + 1) * worldgen::Chunk; y++) {
						auto line = std::vector<std::optional<worldgen::TileUse>>{};
						for (auto x = cx * worldgen::Chunk; x < (cx + 1) * worldgen::Chunk; x++) {
							const auto tile = world.tile(named.second, x, y);
							line.push_back(tile == worldgen::NoTile ? std::nullopt
								: std::optional<worldgen::TileUse>{ worldgen::TileUse{ tile, worldgen::BlockMix(world.terrain().plan(), x, y) } });
						}
						grid.push_back(std::move(line));
					}
					grids.push_back(std::move(grid));
				}
				out.push_back(Line("chipset", seed, cx, cy, ChipsetSums(worldgen::Chipset{ images, worldgen::ChunkTiles(world, cx, cy) }, grids)));
			}
		}
		const auto meadow = worldgen::PureMix(worldgen::Biome::Meadow);
		auto grids = std::vector<ChipGrid>{};
		for (const auto& room : world.rooms()) {
			for (const auto* tiles : { &room.base, &room.middle }) {
				auto grid = ChipGrid{};
				for (auto y = 0; y < room.height; y++) {
					auto line = std::vector<std::optional<worldgen::TileUse>>{};
					for (auto x = 0; x < room.width; x++) {
						const auto tile = (*tiles)[static_cast<std::size_t>(y * room.width + x)];
						line.push_back(tile == worldgen::NoTile ? std::nullopt : std::optional<worldgen::TileUse>{ worldgen::TileUse{ tile, meadow } });
					}
					grid.push_back(std::move(line));
				}
				grids.push_back(std::move(grid));
			}
		}
		out.push_back(Line("roomchipset", seed, ChipsetSums(worldgen::Chipset{ images, worldgen::RoomTiles(world) }, grids)));
	}

	void FiniteWorld(Out& out, std::int64_t seed) {
		const auto plan = worldgen::WorldPlan{ seed, 8, 8 };
		Climate(out, seed, worldgen::Climate{ seed, 8, 8 });
		Plan(out, seed, plan);
		const auto terrain = worldgen::Terrain{ plan };
		Terrain(out, seed, terrain);
		const auto world = worldgen::World{ terrain, TheShapes(), Templates() };
		Layers(out, seed, world);
		Chipsets(out, seed, world);
		if (seed == 7) {
			const auto folder = OwnFolder{ "seed7" };
			const auto start = worldgen::GenerateWorld(seed, folder.path.string(), "./Data/Worlds/seed7/");
			if (start.map != "w_5_4" || start.x != 17 || start.y != 16) {
				throw std::runtime_error{ "the start of the world of the seed 7 is " + start.map + " " + std::to_string(start.x) + " " + std::to_string(start.y) };
			}
			Files(out, "file 7", folder.path);
		}
	}

	// ---------------------------------------------------------------- the infinite world

	// Blocks around the centre of the world and far from it, every 37 blocks
	std::vector<worldgen::Block> Samples() {
		auto out = std::vector<worldgen::Block>{};
		for (const auto oy : { worldgen::Center - 900, worldgen::Center + 3000 }) {
			for (const auto ox : { worldgen::Center - 900, worldgen::Center - 4100 }) {
				for (auto j = 0; j < 40; j++) {
					for (auto i = 0; i < 40; i++) {
						out.push_back({ ox + i * 37, oy + j * 37 });
					}
				}
			}
		}
		return out;
	}

	void InfiniteClimate(Out& out, std::int64_t seed, worldgen::Infinite& world) {
		auto rank3 = Sum{}, rank4 = Sum{}, cells = Sum{};
		for (auto v = -3; v < 68; v++) {
			rank3.put<double>(worldgen::Rank3(v / 64.0));
			rank4.put<double>(worldgen::Rank4(v / 64.0));
		}
		for (auto i = 60; i < 80; i++) {
			for (auto j = 60; j < 80; j++) {
				cells.put<std::int64_t>(worldgen::CellSeed(seed, i, j));
			}
		}
		out.push_back(Line("rank", rank3.str(), rank4.str()));
		out.push_back(Line("cellseed", seed, cells.str()));
		const auto samples = Samples();
		const auto field = [&](const char* name, const auto& put) {
			auto sum = Sum{};
			for (const auto& [x, y] : samples) {
				put(sum, x, y);
			}
			out.push_back(Line(name, seed, sum.str()));
		};
		const auto byte = [](Sum& s, auto value) { s.put(static_cast<std::uint8_t>(value)); };
		field("continent", [&](Sum& s, int x, int y) { s.put<double>(world.continent(x, y)); });
		field("relief", [&](Sum& s, int x, int y) { s.put<double>(world.relief(x, y)); });
		field("climate", [&](Sum& s, int x, int y) { byte(s, world.climateAt(x, y)); });
		field("base", [&](Sum& s, int x, int y) { byte(s, world.baseBiome(x, y)); });
		field("landheight", [&](Sum& s, int x, int y) { s.put<double>(world.landHeight(x, y)); });
		field("height", [&](Sum& s, int x, int y) { s.put<double>(world.height(x, y)); });
		field("biome", [&](Sum& s, int x, int y) { byte(s, world.biome(x, y)); });
		field("ocean", [&](Sum& s, int x, int y) { byte(s, world.ocean(x, y)); });
	}

	std::string Pair(const worldgen::Cell2& c) {
		return std::to_string(c.first) + "," + std::to_string(c.second);
	}

	std::string Pairs(const std::vector<worldgen::Cell2>& cells) {
		auto words = std::vector<std::string>{};
		for (const auto& c : cells) {
			words.push_back(Pair(c));
		}
		return Join(words, " ");
	}

	void InfiniteVillages(Out& out, std::int64_t seed, worldgen::Infinite& world) {
		const auto [si, sj] = world.start();
		out.push_back(Line("start", seed, si, sj));
		for (auto j = sj - 3; j <= sj + 3; j++) {
			for (auto i = si - 3; i <= si + 3; i++) {
				if (!world.site(i, j)) {
					out.push_back(Line("site", seed, i, j, "none"));
					continue;
				}
				const auto& cv = *world.village(i, j);
				out.push_back(Line("village", seed, i, j, Village(cv.v), cv.first ? 1 : 0, Hex(cv.v.name), Shape(cv.v), Distances(cv.nearBiome), cv.near.size()));
			}
		}
		for (auto j = sj - 2; j <= sj + 2; j++) {
			for (auto i = si - 2; i <= si + 2; i++) {
				out.push_back(Line("links", seed, i, j, Pairs(world.links(i, j))));
			}
		}
		for (const auto& [a, b] : world.roads(si - 1, sj - 1, si + 1, sj + 1)) {
			const auto* path = world.roadPath(a, b);
			if (path == nullptr) {
				out.push_back(Line("road", seed, a.first, a.second, b.first, b.second, "none"));
				continue;
			}
			out.push_back(Line("road", seed, a.first, a.second, b.first, b.second, path->size(), Path(*path), Cells(*world.road(a, b))));
		}
	}

	worldgen::Cell2 StartRegion(worldgen::Infinite& world) {
		const auto [i, j] = world.start();
		const auto center = world.village(i, j)->v.center;
		return worldgen::RegionOf(center.first, center.second);
	}

	void InfiniteTerrain(Out& out, std::int64_t seed, worldgen::Infinite& world) {
		const auto [rx, ry] = StartRegion(world);
		const auto x0 = rx * worldgen::Region;
		const auto y0 = ry * worldgen::Region;
		auto cells = std::vector<worldgen::Cell>{};
		for (auto j = 0; j < worldgen::Region; j += 3) {
			for (auto i = 0; i < worldgen::Region; i += 3) {
				cells.push_back(world.classify(x0 + i, y0 + j));
			}
		}
		out.push_back(Line("classify", seed, rx, ry, Grounds(cells)));
		const auto area = world.area(x0, y0, x0 + worldgen::Region, y0 + worldgen::Region);
		out.push_back(Line("terrain", seed, rx, ry, Grounds(area.terrain)));
		out.push_back(Line("stairs", seed, rx, ry, area.stairs.size(), Cells(area.stairs), area.unreached));
	}

	void InfiniteWorld(Out& out, std::int64_t seed) {
		auto world = worldgen::Infinite{ seed };
		InfiniteClimate(out, seed, world);
		InfiniteVillages(out, seed, world);
		if (seed == 7) {
			InfiniteTerrain(out, seed, world);
		}
	}

	// The files of the world of a region, summed up
	void WriteFiles(Out& out, const std::string& head, const worldgen::World& world, const worldgen::Cell2& at) {
		const auto folder = OwnFolder{ "region" };
		auto images = worldgen::TileImages{ TheAtlas(), world.tiles() };
		const auto corr = worldgen::ReadPng("Resources/Chipsets/corr.png");
		for (const auto& [cx, cy] : world.chunks()) {
			worldgen::WriteRegionChunk(world, images, corr, TheSpawns(), "Resources/Chipsets/tile_scripts", folder.path.string(), "./World/", cx, cy);
		}
		worldgen::WriteRegionRooms(world, images, corr, "Resources/Chipsets/tile_scripts", folder.path.string(), "./World/",
			"chipset_rooms_" + std::to_string(at.first) + "_" + std::to_string(at.second));
		Files(out, head, folder.path);
	}

	// A region written whole : its window, its plan, its world and its files
	void Region(Out& out, std::int64_t seed, const worldgen::Cell2& at) {
		const auto [rx, ry] = at;
		auto infinite = worldgen::Infinite{ seed };
		const auto region = worldgen::RegionBuilder{ infinite, rx, ry };
		const auto& plan = region.plan();
		const auto& terrain = region.terrain();
		const auto& o = region.options();
		const auto w = Window{ o.x0, o.y0, o.width, o.height };
		const auto pre = Line(seed, rx, ry);
		out.push_back(Line("rwindow", pre, w.x0, w.y0, w.width, w.height, terrain.x0(), terrain.y0(), terrain.width()));
		auto cells = std::vector<worldgen::Cell>{};
		for (auto y = terrain.y0(); y < terrain.y0() + terrain.height(); y++) {
			for (auto x = terrain.x0(); x < terrain.x0() + terrain.width(); x++) {
				cells.push_back(terrain.cell(x, y));
			}
		}
		out.push_back(Line("rterrain", pre, Grounds(cells)));
		out.push_back(Line("rvillages", pre, region.villageCells().size(), Pairs(region.villageCells())));
		out.push_back(Line("rroutes", pre, Cells(terrain.routes()), terrain.routePaths().size()));
		for (const auto& route : terrain.routePaths()) {
			out.push_back(Line("rroute", pre, route.from, route.to, route.path.size(), Path(route.path)));
		}
		out.push_back(Line("rnearroute", pre, Distances(terrain.nearRoute())));
		out.push_back(Line("rnearvillage", pre, Distances(plan.nearVillage())));
		for (const auto& p : terrain.pois()) {
			out.push_back(Line("rpoi", pre, p.kind, p.x, p.y, p.w, p.h, Path(p.spur), static_cast<int>(p.biome)));
		}
		auto weights = Sum{}, mixes = Sum{};
		for (auto y = w.y0; y < w.y0 + w.height; y++) {
			for (auto x = w.x0; x < w.x0 + w.width; x++) {
				for (auto b = std::size_t{ 0 }; b < plan.kinds(); b++) {
					weights.put<double>(plan.weight(x, y, static_cast<worldgen::Kind>(b)));
				}
				for (const auto& corner : worldgen::BlockMix(plan, x, y)) {
					mixes.corner(corner);
				}
			}
		}
		out.push_back(Line("rweights", pre, weights.str()));
		out.push_back(Line("rmixes", pre, mixes.str()));
		auto biomes = std::string{}, sea = std::string{};
		auto zones = std::vector<std::string>{};
		for (const auto& [cx, cy] : o.chunks) {
			biomes += std::to_string(static_cast<int>(plan.chunkBiome(cx, cy)));
			zones.push_back(std::to_string(plan.zoneLevel(cx, cy)));
			sea += plan.seaChunk(cx, cy) ? "1" : "0";
		}
		out.push_back(Line("rchunks", pre, biomes));
		out.push_back(Line("rzones", pre, Join(zones, ",")));
		out.push_back(Line("rsea", pre, region.reefs(), sea));

		const auto world = region.build(TheShapes(), Templates());
		auto lairs = std::vector<std::string>{};
		for (const auto& lair : world->lairs()) {
			lairs.push_back(lair.grade + "," + std::to_string(lair.kind) + "," + std::to_string(lair.pick) + "," + std::to_string(lair.x) + "," + std::to_string(lair.y));
		}
		out.push_back(Line("rlair", pre, Join(lairs, " ")));
		// (The tiles of a region named by their keys)
		const auto name = [&world](worldgen::TileId tile) { return world->tiles().sortName(tile); };
		auto keys = std::vector<std::string>{};
		for (auto t = 0; t < static_cast<int>(world->tiles().size()); t++) {
			keys.push_back(name(t));
		}
		out.push_back(Line("rtiles", pre, keys.size(), Of(Join(keys, "\n"))));
		for (const auto& [text, layer] : LayerNames) {
			out.push_back(Line("rlayer", pre, text, Grid(Layer(*world, w, layer), w.width, name)));
		}
		Contents(out, "r", pre, *world, w, o.chunks);
		for (const auto& room : world->rooms()) {
			out.push_back(Line("rroom", pre, room.name, RoomSums(room, name)));
		}

		WriteFiles(out, "rfile " + pre, *world, at);
	}
}

std::vector<std::string> goldens::Finite() {
	auto out = Out{};
	Noise(out);
	Spawns(out);
	FiniteWorld(out, 7);
	FiniteWorld(out, 42);
	return out;
}

std::vector<std::string> goldens::Infinite() {
	auto out = Out{};
	InfiniteWorld(out, 7);
	// The regions written whole : the start, below it (the coast and the sea), the boss of the square of the start
	auto world = worldgen::Infinite{ 7 };
	const auto start = StartRegion(world);
	const auto boss = worldgen::BossRegionOf(worldgen::FloorDiv(start.first, worldgen::LairBoss), worldgen::FloorDiv(start.second, worldgen::LairBoss), 7);
	for (const auto& at : { start, worldgen::Cell2{ start.first, start.second + 1 }, boss }) {
		Region(out, 7, at);
	}
	InfiniteWorld(out, 42);
	return out;
}

std::vector<std::string> goldens::StartRegionFiles(const std::int64_t seed, const int margin) {
	auto infinite = worldgen::Infinite{ seed };
	const auto at = StartRegion(infinite);
	// (The world of a region reads the plan of its builder)
	const auto region = worldgen::RegionBuilder{ infinite, at.first, at.second, margin };
	const auto world = region.build(TheShapes(), Templates());
	auto out = Out{};
	WriteFiles(out, "file", *world, at);
	return out;
}
