// The tile room : a map with every tile of the generator (its objects, trees, buildings, grounds, cliffs, water, the
// furniture of the rooms), placed by the code of the generator (worldgen::World), to walk around them in the game : what
// blocks, what is drawn over the characters. See tools/tile-room.
//
// It checks that it shows every kind of tile of the atlas (Resources/Worldgen/tiles.txt) : a new kind of tile not placed
// here fails it (place it in layOut). And the depth of the tiles (the property "base" of the chipsets : the game draws a
// standing tile sorted with the characters at the base line of its object) : each tile of the top layer over a walkable
// block stands over the blocking base of its object ; no tile of the top layer is flat ; an object that blocks the way
// (on the middle layer, out of the water) is not flat.
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>
#include "Game/Gameplay/World/Generation/Chipset.h"
#include "Game/Gameplay/World/Generation/Files.h"
#include "Game/Gameplay/World/Generation/Layers.h"
#include "Game/Gameplay/World/Generation/Noise.h"

namespace {
	constexpr int W = 52;
	constexpr int H = 54;
	constexpr std::int64_t Seed = 7;
	// The cells of a block under a character standing on it (ska CollisionProfile::StandCells : the middle of its lower half)
	constexpr int StandCells = (1 << 9) | (1 << 10) | (1 << 13) | (1 << 14);

	// The interior : every piece of furniture of the room templates (Resources/Worldgen/rooms/README.md)
	const std::vector<std::string> Furniture{ "############",
		"=W==F==W====",
		"S..K...P...B",
		"...........B",
		"..cTTc.CCCCC",
		".RRRR.HCCCCC",
		"............",
		".....EE....." };

	std::ifstream Open(const std::string& path) {
		auto file = std::ifstream{ path };
		if (!file) {
			throw std::runtime_error{ "tile room : cannot read " + path + " (run from the root of the repository)" };
		}
		return file;
	}

	// The kinds a tile (its key) shows : the first word of the key, the families of structures ; an animated tile : its name
	void Kinds(const std::string& key, std::set<std::string>& out) {
		if (key.empty() || key[0] != '(') {
			out.insert(key);
			return;
		}
		auto words = std::vector<std::string>{};
		for (auto from = key.find('\''); from != std::string::npos && words.size() < 2;) {
			const auto to = key.find('\'', from + 1);
			words.push_back(key.substr(from + 1, to - from - 1));
			from = key.find('\'', to + 1);
		}
		out.insert(words[0]);
		if (words[0] == "stamp") {
			out.insert("stamp " + words[1].substr(0, words[1].find('_')));
		} else if (words[0] == "tree") {
			out.insert("tree " + words[1]);
		} else if (words[0] == "room furniture") {
			out.insert("furniture " + words[1]);
		}
	}

	std::string Quoted(const std::string& text) { return "'" + text + "'"; }
}

namespace worldgen {
	// A flat meadow (no climate, no villages) : the generator places the exhibits on it
	class TileRoom {
	public:
		struct Exhibit {
			std::string name;
			int x, y; // where to stand to see it : a free block in front of it
		};

		TileRoom() : m_plan(Meadow()), m_terrain(m_plan, 0, 0, W, H) {
			m_terrain.m_terrain.assign(W * H, Cell{ Ground::Grass, 0 });
			auto file = Open("Resources/Worldgen/shapes.txt");
			m_shapes = Shapes::Parse(file);
			m_world = std::unique_ptr<World>(new World(m_terrain, m_shapes, World::Bare{}));
			layOut();
		}

		const std::vector<Exhibit>& exhibits() const { return m_exhibits; }
		const World& world() const { return *m_world; }

		// The tiles over the characters with no blocking base under them (3 blocks down)
		std::vector<Block> floatingTops() const {
			auto out = std::vector<Block>{};
			for (auto y = 0; y < H; y++) {
				for (auto x = 0; x < W; x++) {
					auto based = !m_world->walk(x, y + 1) && y + 1 < H || !m_world->walk(x, y + 2) && y + 2 < H || !m_world->walk(x, y + 3) && y + 3 < H;
					// (a lintel over a passage : an arch, its legs blocking on each side)
					for (auto d = 1; d <= 3 && !based && y + d < H; d++) {
						based = x > 0 && x + 1 < W && !m_world->walk(x - 1, y + d) && !m_world->walk(x + 1, y + d);
					}
					if (m_world->tile(Layer::Top, x, y) != NoTile && m_world->walk(x, y) && !based) {
						out.push_back({ x, y });
					}
				}
			}
			return out;
		}

		// The tiles that should stand but are flat : on the top layer, or blocking on the middle layer out of the water
		std::vector<std::string> flatObjects(const TileImages& images) const {
			auto out = std::vector<std::string>{};
			for (auto y = 0; y < H; y++) {
				for (auto x = 0; x < W; x++) {
					for (const auto layer : { Layer::Middle, Layer::Top }) {
						const auto tile = m_world->tile(layer, x, y);
						const auto blocking = layer == Layer::Middle && !m_world->walk(x, y) && m_terrain.ground(x, y) != Ground::Water;
						if (tile != NoTile && (layer == Layer::Top || blocking) && images.base(tile) < 0) {
							out.push_back("(" + std::to_string(x) + ", " + std::to_string(y) + ") " + images.key(tile));
						}
					}
				}
			}
			return out;
		}

		// The kinds of tiles shown
		std::set<std::string> kinds(const TileImages& images) const {
			auto out = std::set<std::string>{};
			for (const auto layer : { Layer::Base, Layer::Middle, Layer::Top }) {
				for (auto y = 0; y < H; y++) {
					for (auto x = 0; x < W; x++) {
						if (const auto tile = m_world->tile(layer, x, y); tile != NoTile) {
							Kinds(images.key(tile), out);
						}
					}
				}
			}
			return out;
		}

		// The blocks where the walls of the game (rows : "." free, "#" a wall or a character) are not what the generator
		// wants (the water aside : free for the physics, its surf script stops the walk)
		std::vector<std::string> wallMismatches(const TileImages& images, const std::vector<std::string>& rows, std::optional<Block> player) const {
			auto out = std::vector<std::string>{};
			for (auto y = 0; y < H && y < static_cast<int>(rows.size()); y++) {
				for (auto x = 0; x < W && x < static_cast<int>(rows[y].size()); x++) {
					const auto free = rows[y][x] == '.';
					if (m_terrain.ground(x, y) == Ground::Water || stoodOn(images, x, y) == free || (player && *player == Block{ x, y })) {
						continue;
					}
					const auto near = std::min_element(m_exhibits.begin(), m_exhibits.end(), [x, y](const Exhibit& a, const Exhibit& b) {
						return std::abs(a.x - x) + std::abs(a.y - y) < std::abs(b.x - x) + std::abs(b.y - y);
					});
					out.push_back("(" + std::to_string(x) + ", " + std::to_string(y) + ") " + (free ? "free" : "a wall") + " in the game, "
						+ (m_world->walk(x, y) ? "walkable" : "blocked") + " for the generator (near : " + near->name + ")");
				}
			}
			return out;
		}

	private:
		static WorldPlan Meadow() {
			auto plan = WorldPlan{ Seed };
			plan.m_width = W;
			plan.m_height = H;
			plan.m_weights.assign(W * H * BiomeCount, 0.0);
			for (auto i = 0; i < W * H; i++) {
				plan.m_weights[static_cast<std::size_t>(i * BiomeCount + static_cast<int>(Biome::Meadow))] = 1.0;
			}
			plan.m_corners.assign((W + 1) * (H + 1), PureMix(Biome::Meadow)[0]);
			// (In a village everywhere : no flowers here and there, only the exhibits)
			for (auto y = 0; y < H; y++) {
				for (auto x = 0; x < W; x++) {
					plan.m_nearVillage[{ x, y }] = 0;
				}
			}
			return plan;
		}

		// A character can stand on the block : walkable for the generator, or the solid parts of its tiles (their collision
		// masks, the layers of the walls of the game : the ground and the middle) leave free the cells under it
		bool stoodOn(const TileImages& images, int x, int y) const {
			if (m_world->walk(x, y)) {
				return true;
			}
			auto solid = 0;
			for (const auto layer : { Layer::Base, Layer::Middle }) {
				if (const auto tile = m_world->tile(layer, x, y); tile != NoTile) {
					solid |= images.mask(tile);
				}
			}
			return (solid & StandCells) == 0;
		}

		void show(const std::string& name, int x, int y) { m_exhibits.push_back({ name, x, y }); }
		void set(Layer layer, int x, int y, TileId tile) { m_world->set(layer, x, y, tile); }
		TileId cell(const std::string& key, bool walkable) { return m_world->m_tiles.cell(key, walkable); }
		TileId cell(std::initializer_list<std::string> words, bool walkable) {
			auto key = std::string{ "(" };
			for (const auto& word : words) {
				key += (key.size() > 1 ? ", " : "") + word;
			}
			return cell(key + (words.size() == 1 ? ",)" : ")"), walkable);
		}
		void object(int x, int y, TileId tile) { m_world->putObject(Layer::Middle, x, y, tile, 0.4); }
		static TileId At(Animated animated, int offset = 0) { return AnimatedTile(static_cast<Animated>(static_cast<int>(animated) + offset)); }

		void layOut() {
			auto& terrain = m_terrain.m_terrain;
			const auto ground = [&terrain](int x0, int x1, int y0, int y1, Ground g, int level) {
				for (auto y = y0; y < y1; y++) {
					for (auto x = x0; x < x1; x++) {
						terrain[static_cast<std::size_t>(y * W + x)] = Cell{ g, level };
					}
				}
			};
			// The grounds : a terrace with stairs, a pond, sand, a path, paving
			ground(3, 15, 36, 42, Ground::Grass, 1);
			ground(18, 25, 37, 42, Ground::Water, 0);
			ground(28, 33, 37, 41, Ground::Sand, 0);
			ground(36, 46, 37, 39, Ground::Path, 0);
			ground(36, 46, 40, 42, Ground::Pave, 0);
			for (auto x = 5; x < 14; x++) {
				if (m_terrain.stairOk(x, 41)) {
					m_terrain.m_stairs.insert({ x, 41 });
					break;
				}
			}
			m_world->build();
			show("terrace (cliffs, stairs)", 8, 44);
			show("pond (banks)", 21, 43);
			show("sand", 30, 42);
			show("path, paving", 40, 43);
			for (const auto& [x, y] : { Block{ 19, 38 }, Block{ 23, 40 } }) {
				set(Layer::Middle, x, y, cell({ Quoted("lily") }, false));
			}
			// The sea of the infinite world : a reef, deep water
			set(Layer::Middle, 20, 39, cell({ Quoted("reef") }, false));
			for (auto v = 0; v < 3; v++) {
				set(Layer::Middle, 21 + v, 38, cell({ Quoted("deep"), std::to_string(v) }, true));
			}

			// The objects of the villages and of the places, two blocks apart
			auto x = 3;
			m_world->putLamp(x, 4);
			show("lamp", x, 5);
			const auto put = [&](const std::string& name, TileId tile) {
				x += 3;
				object(x, 4, tile);
				show(name, x, 5);
			};
			const std::vector<std::string> colours{ "roofr", "flower", "roofb", "orange" };
			put("bench", cell({ Quoted("bench") }, false));
			put("bin", cell({ Quoted("bin") }, false));
			put("mailbox", cell({ Quoted("mailbox") }, false));
			for (const auto& colour : colours) {
				put("flowerpot " + colour, cell({ Quoted("flowerpot"), Quoted(colour) }, false));
			}
			for (const auto* name : { "barrel", "bush", "well", "boulder", "log seat", "sign" }) {
				put(name, cell({ Quoted(name) }, false));
			}
			put("campfire", At(Animated::Campfire));
			for (auto c = 0; c < 2; c++) {
				for (auto r = 0; r < 2; r++) {
					object(3 + c, 8 + r, At(Animated::Fountain00, c * 2 + r));
					set(Layer::Middle, 8 + c, 8 + r, cell({ Quoted("emblem"), std::to_string(c), std::to_string(r) }, true));
				}
			}
			show("fountain", 3, 10);
			show("emblem", 8, 10);
			for (auto i = 0; i < 4; i++) {
				set(Layer::Middle, 12 + 2 * i, 9, At(Animated::FlowerbedRoofr, i));
			}
			show("flowerbeds", 14, 10);
			for (auto i = 0; i < 3; i++) {
				for (auto j = 0; j < 2; j++) {
					set(Layer::Middle, 22 + i, 8 + j, At(Animated::Tall));
				}
			}
			show("tall grass", 23, 10);
			set(Layer::Base, 27, 9, At(Animated::Flower));
			set(Layer::Base, 29, 9, At(Animated::Butterfly));
			show("flowers, butterfly", 28, 10);
			// A vegetable garden (World::decorate) : fenced on three sides
			for (auto i = 0; i < 6; i++) {
				const auto kind = i == 0 ? Quoted("tl") : i == 5 ? Quoted("tr") : std::string{ "None" };
				set(Layer::Middle, 32 + i, 8, cell({ Quoted("fence"), kind }, false));
				m_world->setWalk(32 + i, 8, false);
			}
			for (const auto i : { 0, 5 }) {
				set(Layer::Middle, 32 + i, 9, cell({ Quoted("fence"), Quoted("v") }, false));
				m_world->setWalk(32 + i, 9, false);
			}
			for (auto i = 1; i < 5; i++) {
				set(Layer::Middle, 32 + i, 9, cell({ Quoted("crops") }, true));
			}
			show("garden (fences, crops)", 34, 10);

			// The trees, a column of free blocks between them
			x = 3;
			for (const auto& [style, width] : { std::pair<std::string, int>{ "round", 3 }, { "pine", 2 }, { "snowpine", 2 }, { "cactus", 2 } }) {
				if (!m_world->treeAt(x, 16, style)) {
					throw std::runtime_error{ "tile room : no room for the tree " + style };
				}
				show("tree " + style, x, 18);
				x += width + 3;
			}

			// The structures : the buildings of each roof (the meadow), the healing centre, the tents, the pillars
			x = 3;
			const auto stamp = [&](const std::string& name, std::optional<std::pair<int, int>> door) {
				const auto& shape = m_shapes.stamps.at(name);
				m_world->stamp(name, x, 23, door);
				show(name, x + (door ? door->first : 0), 23 + shape.h);
				x += shape.w + 1;
				if (x > W - 2) {
					throw std::runtime_error{ "tile room : the map is too narrow for the structures" };
				}
			};
			for (const auto* roof : { "roofr", "roofb", "roofg", "roofo" }) {
				stamp(std::string{ "house_" } + roof + "_meadow", std::pair<int, int>{ 2, 3 });
			}
			stamp("center_meadow", std::pair<int, int>{ 2, 4 });
			for (const auto* colour : { "roofo", "roofg", "roofb", "roofr" }) {
				stamp(std::string{ "tent_" } + colour, std::nullopt);
			}
			stamp("pillar_False", std::nullopt);
			stamp("pillar_True", std::nullopt);

			// The remains of the Marées (the hooks of the regions : World::placeRemains) and the pavings of the cities (City.h), by their
			// corners : whole, the lattice, the medallion, a corner worn
			x = 3;
			for (const auto* name : { "remain_arch", "remain_shrine", "remain_basin", "remain_column_False", "remain_column_True" }) {
				const auto& shape = m_shapes.stamps.at(name);
				m_world->stamp(name, x, 30, std::nullopt);
				show(name, x, 30 + shape.h);
				x += shape.w + 1;
			}
			for (const auto* paving : { "ancient", "mosaic", "slab", "cobble", "pebble" }) {
				auto i = 0;
				for (const auto* corners : { "1111", "1111b", "m", "0111" }) {
					set(Layer::Base, x + i, 31, cell({ Quoted(paving), Quoted(corners) }, true));
					i++;
				}
				show(std::string{ "paving " } + paving, x, 32);
				x += 5;
				if (x > W - 5) {
					throw std::runtime_error{ "tile room : the map is too narrow for the pavings" };
				}
			}

			// The furniture of the rooms, on their floor and walls
			const auto room = m_world->buildRoom("house", Furniture, 1);
			constexpr auto ox = 20, oy = 45;
			const auto width = static_cast<int>(Furniture[0].size());
			for (auto y = 0; y < static_cast<int>(Furniture.size()); y++) {
				for (auto i = 0; i < width; i++) {
					const auto at = static_cast<std::size_t>(y * width + i);
					set(Layer::Base, ox + i, oy + y, room.base[at]);
					set(Layer::Middle, ox + i, oy + y, room.middle[at]);
					m_world->setWalk(ox + i, oy + y, room.walk[at]);
				}
			}
			show("room furniture", ox + 6, oy + 6);
		}

		WorldPlan m_plan;
		Terrain m_terrain;
		Shapes m_shapes;
		std::unique_ptr<World> m_world;
		std::vector<Exhibit> m_exhibits;
	};
}

namespace {
	// The rows of walls of a file : the reply of tools/agent/walls.miniska, or the rows themselves
	std::vector<std::string> WallRows(const std::string& path) {
		auto file = Open(path);
		const auto text = std::string(std::istreambuf_iterator<char>{ file }, std::istreambuf_iterator<char>{});
		auto rows = std::vector<std::string>{};
		auto row = std::string{};
		auto only = true;
		const auto end = [&]() {
			if (only && row.size() >= 10) {
				rows.push_back(row);
			}
			row.clear();
			only = true;
		};
		for (auto i = 0u; i < text.size(); i++) {
			const auto escaped = text[i] == '\\' && i + 1 < text.size() && text[i + 1] == 'n';
			if (escaped || text[i] == '\n' || text[i] == '"') {
				end();
				i += escaped ? 1 : 0;
			} else {
				only = only && (text[i] == '.' || text[i] == '#');
				row += text[i];
			}
		}
		end();
		return rows;
	}

	int Run(int argc, char** argv) {
		auto folder = std::string{}, name = std::string{ "w_tiles" }, walls = std::string{};
		auto player = std::optional<worldgen::Block>{};
		for (auto i = 1; i < argc; i++) {
			const auto arg = std::string{ argv[i] };
			if (arg == "--name" && i + 1 < argc) {
				name = argv[++i];
			} else if (arg == "--walls" && i + 1 < argc) {
				walls = argv[++i];
			} else if (arg == "--at" && i + 2 < argc) {
				player = worldgen::Block{ std::atoi(argv[i + 1]), std::atoi(argv[i + 2]) };
				i += 2;
			} else if (!arg.empty() && arg[0] != '-' && folder.empty()) {
				folder = arg;
			} else {
				std::cerr << "usage : tile-room [<World folder of a save>] [--name w_tiles] [--walls <file> [--at x y]]" << std::endl;
				return 2;
			}
		}
		const auto room = worldgen::TileRoom{};
		auto index = Open("Resources/Worldgen/tiles.txt");
		auto painted = Open("Resources/Worldgen/painted.txt");
		auto masks = Open("Resources/Worldgen/masks.txt");
		const auto atlas = worldgen::Atlas{ worldgen::ReadPng("Resources/Worldgen/tiles.png"), index, worldgen::ReadPng("Resources/Worldgen/painted.png"), painted,
			worldgen::ReadPng("Resources/Worldgen/masks.png"), masks };
		auto images = worldgen::TileImages{ atlas, room.world().tiles() };

		auto failed = false;
		auto expected = std::set<std::string>{};
		auto keys = Open("Resources/Worldgen/tiles.txt");
		for (auto line = std::string{}; std::getline(keys, line);) {
			auto from = std::size_t{ 0 };
			for (auto word = 0; word < 4 && from != std::string::npos; word++) {
				from = line.find(' ', from);
				from = from == std::string::npos ? from : from + 1;
			}
			if (from != std::string::npos && from < line.size()) {
				Kinds(line.substr(from), expected);
			}
		}
		const auto shown = room.kinds(images);
		auto missing = std::string{};
		for (const auto& kind : expected) {
			if (shown.count(kind) == 0) {
				missing += (missing.empty() ? "" : ", ") + kind;
			}
		}
		if (expected.empty() || !missing.empty()) {
			std::cout << "tile room : kinds of tiles not shown : " << missing << std::endl;
			failed = true;
		}
		for (const auto& [x, y] : room.floatingTops()) {
			std::cout << "tile room : a tile over the characters with no blocking base under it : (" << x << ", " << y << ")" << std::endl;
			failed = true;
		}
		for (const auto& flat : room.flatObjects(images)) {
			std::cout << "tile room : an object with no base (tools/worldgen tile_base : add its kind to STANDING) : " << flat << std::endl;
			failed = true;
		}
		if (!walls.empty()) {
			const auto rows = WallRows(walls);
			const auto mismatches = room.wallMismatches(images, rows, player);
			for (const auto& line : mismatches) {
				std::cout << "tile room : " << line << std::endl;
			}
			if (static_cast<int>(rows.size()) < H) {
				std::cout << "tile room : " << rows.size() << " rows of walls, the map has " << H << std::endl;
				failed = true;
			} else if (mismatches.empty()) {
				std::cout << "walls : the game blocks what the generator blocks (" << W << " x " << H << " blocks)" << std::endl;
			} else {
				failed = true;
			}
		}
		if (!folder.empty()) {
			const auto chips = std::filesystem::absolute(std::filesystem::path{ folder } / "Chipsets").generic_string();
			worldgen::WriteSingleMap(room.world(), images, worldgen::ReadPng("Resources/Chipsets/corr.png"), "Resources/Chipsets/tile_scripts", folder, chips, name);
			std::cout << name << " : " << W << " x " << H << " blocks in " << std::filesystem::absolute(folder).generic_string() << std::endl;
		}
		for (const auto& e : room.exhibits()) {
			std::cout << e.name << " : " << e.x << " " << e.y << std::endl;
		}
		return failed ? 1 : 0;
	}
}

int main(int argc, char** argv) {
	try {
		return Run(argc, argv);
	} catch (const std::exception& e) {
		std::cout << e.what() << std::endl;
		return 1;
	}
}
