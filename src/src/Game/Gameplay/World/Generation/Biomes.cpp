#include <algorithm>
#include <memory>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include "Base/IO/Assets.h"
#include "Biomes.h"

namespace {
	std::string Trim(const std::string& text) {
		const auto first = text.find_first_not_of(" \t\r");
		if (first == std::string::npos) {
			return "";
		}
		return text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
	}

	std::vector<std::string> List(const std::string& text) {
		auto out = std::vector<std::string>{};
		auto in = std::istringstream{ text };
		auto part = std::string{};
		while (std::getline(in, part, ',')) {
			if (!Trim(part).empty()) {
				out.push_back(Trim(part));
			}
		}
		return out;
	}

	double Number(const std::string& text) {
		auto used = std::size_t{ 0 };
		const auto value = std::stod(text, &used);
		if (used != text.size()) {
			throw std::invalid_argument{ "\"" + text + "\" is not a number" };
		}
		return value;
	}

	// "t>0.78 h<=0.5" : the box of a climate
	void Climate(worldgen::BiomeKind& kind, const std::string& text) {
		auto in = std::istringstream{ text };
		auto part = std::string{};
		while (in >> part) {
			if (part == "never") {
				kind.never = true;
				continue;
			}
			const auto above = part.find('>');
			const auto atMost = part.find("<=");
			if (part.size() < 3 || (part[0] != 't' && part[0] != 'h') || (above != 1 && atMost != 1)) {
				throw std::invalid_argument{ "\"" + part + "\" : t>, t<=, h>, h<= a number, or never" };
			}
			const auto value = Number(part.substr(above == 1 ? 2 : 3));
			auto& bound = part[0] == 't' ? (above == 1 ? kind.tAbove : kind.tAtMost) : (above == 1 ? kind.hAbove : kind.hAtMost);
			bound = value;
		}
	}

	worldgen::Biome Look(const std::string& name) {
		for (auto b = 0; b < worldgen::BiomeCount; b++) {
			if (name == worldgen::BiomeName(static_cast<worldgen::Biome>(b))) {
				return static_cast<worldgen::Biome>(b);
			}
		}
		throw std::invalid_argument{ "\"" + name + "\" is not a drawn biome (meadow, autumn, snow, desert)" };
	}

	void Set(worldgen::BiomeKind& kind, const std::string& key, const std::string& value) {
		if (key == "look") {
			kind.look = Look(value);
		} else if (key == "tiles") {
			kind.tiles = value;
		} else if (key == "order") {
			kind.order = static_cast<int>(Number(value));
		} else if (key == "climate") {
			Climate(kind, value);
		} else if (key == "lift") {
			kind.lift = Number(value);
		} else if (key == "zone") {
			kind.zone = Number(value);
		} else if (key == "forest") {
			kind.nature.forest = Number(value);
		} else if (key == "grove") {
			kind.nature.grove = Number(value);
		} else if (key == "lone") {
			kind.nature.lone = Number(value);
		} else if (key == "tall") {
			kind.nature.tall = Number(value);
		} else if (key == "boulder") {
			kind.nature.boulder = Number(value);
		} else if (key == "tree") {
			kind.tree = value;
		} else if (key == "roofs") {
			kind.roofs = List(value);
		} else if (key == "words") {
			kind.words = List(value);
		} else if (key == "line") {
			kind.line = value;
		} else if (key == "barrels") {
			kind.barrels = value == "1";
		} else if (key == "start") {
			kind.start = value == "1";
		} else {
			throw std::invalid_argument{ "unknown key \"" + key + "\"" };
		}
	}

	std::mutex& Lock() {
		static auto lock = std::mutex{};
		return lock;
	}
	std::string& Path() {
		static auto path = std::string{ "./Data/World/biomes.ini" };
		return path;
	}
	std::unique_ptr<worldgen::Biomes>& Loaded() {
		static auto loaded = std::unique_ptr<worldgen::Biomes>{};
		return loaded;
	}
}

worldgen::Biomes worldgen::Biomes::Parse(const std::string& text) {
	auto out = Biomes{};
	auto in = std::istringstream{ text };
	auto line = std::string{};
	auto number = 0;
	BiomeKind* current = nullptr;
	while (std::getline(in, line)) {
		number++;
		line = Trim(line);
		if (line.empty() || line[0] == ';' || line[0] == '#') {
			continue;
		}
		try {
			if (line.front() == '[') {
				// [Biome <name>] ; the same name again (a pack over the base) : its keys over the ones before
				const auto name = Trim(line.substr(1, line.find(']') - 1));
				if (line.back() != ']' || name.rfind("Biome ", 0) != 0 || Trim(name.substr(6)).empty()) {
					throw std::invalid_argument{ "[Biome <name>] expected" };
				}
				const auto id = Trim(name.substr(6));
				const auto found = out.find(id);
				if (found >= 0) {
					current = &out.m_kinds[static_cast<std::size_t>(found)];
				} else {
					if (out.size() >= MaxKinds) {
						throw std::invalid_argument{ "more than " + std::to_string(MaxKinds) + " biomes" };
					}
					out.m_kinds.push_back(BiomeKind{});
					current = &out.m_kinds.back();
					current->name = id;
				}
				continue;
			}
			const auto equal = line.find('=');
			if (equal == std::string::npos || current == nullptr) {
				throw std::invalid_argument{ current == nullptr ? "a key before any [Biome <name>]" : "key=value expected" };
			}
			Set(*current, Trim(line.substr(0, equal)), Trim(line.substr(equal + 1)));
		} catch (const std::exception& e) {
			throw std::runtime_error{ "biomes.ini:" + std::to_string(number) + " : " + e.what() };
		}
	}
	if (out.m_kinds.empty()) {
		throw std::runtime_error{ "biomes.ini : no biome" };
	}
	// The looks : its biome's, or one of the packs (BiomeCount on, in the order of the kinds ; two kinds may share one)
	for (auto& kind : out.m_kinds) {
		kind.drawn = static_cast<Look>(kind.look);
		if (kind.tiles.empty()) {
			continue;
		}
		auto found = std::find_if(out.m_looks.begin(), out.m_looks.end(), [&kind](const PackLook& l) { return l.name == kind.tiles; });
		if (found == out.m_looks.end()) {
			if (BiomeCount + static_cast<int>(out.m_looks.size()) >= MaxLooks) {
				throw std::runtime_error{ "biomes.ini : more than " + std::to_string(MaxLooks - BiomeCount) + " looks of their own (tiles=)" };
			}
			out.m_looks.push_back({ kind.tiles, kind.look });
			found = out.m_looks.end() - 1;
		} else if (found->like != kind.look) {
			throw std::runtime_error{ "biomes.ini : the look " + kind.tiles + " drawn as two biomes (" + kind.name + ")" };
		}
		kind.drawn = BiomeCount + static_cast<Look>(found - out.m_looks.begin());
	}
	for (auto k = 0; k < out.size(); k++) {
		if (!out.m_kinds[static_cast<std::size_t>(k)].never) {
			out.m_table.push_back(static_cast<Kind>(k));
		}
		out.m_byName.push_back(static_cast<Kind>(k));
	}
	std::stable_sort(out.m_table.begin(), out.m_table.end(), [&out](Kind a, Kind b) { return out.m_kinds[a].order < out.m_kinds[b].order; });
	std::sort(out.m_byName.begin(), out.m_byName.end(), [&out](Kind a, Kind b) { return out.m_kinds[a].name < out.m_kinds[b].name; });
	return out;
}

int worldgen::Biomes::find(const std::string& name) const {
	for (auto k = 0; k < size(); k++) {
		if (m_kinds[static_cast<std::size_t>(k)].name == name) {
			return k;
		}
	}
	return -1;
}

worldgen::Kind worldgen::Biomes::climate(const double t, const double h) const {
	for (const auto k : m_table) {
		const auto& b = m_kinds[k];
		if (t > b.tAbove && t <= b.tAtMost && h > b.hAbove && h <= b.hAtMost) {
			return k;
		}
	}
	return 0;
}

void worldgen::UseBiomes(const std::string& path) {
	const auto lock = std::lock_guard<std::mutex>{ Lock() };
	Path() = path;
	Loaded().reset();
}

const worldgen::Biomes& worldgen::BiomeKinds() {
	const auto lock = std::lock_guard<std::mutex>{ Lock() };
	if (!Loaded()) {
		const auto text = ska::Assets::read(Path());
		if (!text) {
			throw std::runtime_error{ Path() + " : cannot be read" };
		}
		Loaded() = std::make_unique<Biomes>(Biomes::Parse(*text));
	}
	return *Loaded();
}
