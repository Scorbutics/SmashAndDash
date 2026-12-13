#include "Lands.h"
#include <algorithm>
#include <set>
#include <mutex>
#include <sstream>
#include "Base/IO/Assets.h"

namespace {
	borders::LandSetup& Current() {
		static auto setup = borders::LandSetup{};
		return setup;
	}
	int& AllTintsOf() {
		static auto tints = 15;
		return tints;
	}
}

std::pair<borders::PeakKind, std::string> borders::ParsePeakKind(const std::string& name) {
	auto kind = PeakKind{};
	kind.name = name;
	// (A pack's kind : no ice cave unless it says so)
	kind.cave = false;
	const auto path = "./Data/World/peaks/" + name + ".ini";
	if (name.empty() || name.find_first_of("/. ") != std::string::npos || !ska::Assets::exists(path)) {
		return { kind, "no kind of peak " + name + " (" + path + ")" };
	}
	auto in = ska::Assets::stream(path);
	auto line = std::string{};
	auto wrong = std::string{};
	const auto textures = std::array<const char*, 4>{ "texture_band", "texture_opened", "texture_stream", "texture_bed" };
	const auto colours = std::array<const char*, 5>{ "colour_edge", "colour_edge_light", "colour_glow", "colour_bank", "colour_bank_light" };
	while (std::getline(in, line)) {
		while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) {
			line.pop_back();
		}
		const auto equal = line.find('=');
		if (line.empty() || line[0] == '#' || line[0] == ';' || equal == std::string::npos) {
			continue;
		}
		const auto key = line.substr(0, equal);
		const auto text = line.substr(equal + 1);
		const auto number = std::atof(text.c_str());
		const auto whole = static_cast<int>(number);
		auto known = true;
		if (key == "snow") { kind.snow = whole != 0; }
		else if (key == "cave") { kind.cave = whole != 0; }
		else if (key == "ring") { kind.radius = whole; }
		else if (key == "ring_least") { kind.least = whole; }
		else if (key == "ring_width") { kind.width = whole; }
		else if (key == "ring_wave") { kind.wave = number; }
		else if (key == "stream") { kind.stream = whole; }
		else if (key == "stream_opens") { kind.opens = whole; }
		else if (key == "stream_season") { kind.season = whole; }
		else if (key == "pit") { kind.pit = number; }
		else if (key == "pit_rim") { kind.rim = number; }
		else if (key == "pit_reach") { kind.pitReach = whole; }
		else { known = false; }
		for (std::size_t k = 0; k < textures.size(); k++) {
			if (key == textures[k]) {
				kind.textures[k] = text;
				known = true;
			}
		}
		for (std::size_t k = 0; k < colours.size(); k++) {
			if (key == colours[k]) {
				auto rgb = std::istringstream{ text };
				int r = -1, g = -1, b = -1;
				rgb >> r >> g >> b;
				if (r < 0 || g < 0 || b < 0 || r > 255 || g > 255 || b > 255) {
					wrong += " " + key + " : \"r g b\" ;";
				}
				kind.colours[k] = { static_cast<std::uint8_t>(r), static_cast<std::uint8_t>(g), static_cast<std::uint8_t>(b) };
				known = true;
			}
		}
		if (!known) {
			wrong += " no key " + key + " ;";
		}
	}
	if (kind.radius < 0 || (kind.ring() && (kind.least <= 0 || kind.least > kind.radius || kind.width < 1 || kind.wave < 0. || kind.wave >= 1.))) {
		wrong += " ring : a radius, ring_least 1 to it, ring_width 1 at least, ring_wave 0 to 1 ;";
	}
	if (kind.stream < 0 || kind.season < 0 || kind.season > 3 || kind.opens < 0 || (kind.stream > 0 && !kind.ring())) {
		wrong += " stream : a length (a ring around), stream_season 0 to 3, stream_opens 0 at least ;";
	}
	if (kind.pit < 0. || kind.rim < 0. || (kind.pit > 0. && (!kind.ring() || kind.pitReach < kind.pit + kind.rim))) {
		wrong += " pit : a radius (a ring around), pit_rim 0 at least, pit_reach past both ;";
	}
	if (kind.ring()) {
		for (std::size_t k = 0; k < textures.size(); k++) {
			if (kind.textures[k].empty() || !ska::Assets::exists("./" + kind.textures[k])) {
				wrong += std::string{ " " } + textures[k] + " : a picture (" + kind.textures[k] + ") ;";
			}
		}
	}
	// (Its script : Levels/peaks/<kind>.miniska)
	kind.script = "Levels/peaks/" + name + ".miniska";
	if (!ska::Assets::exists("./" + kind.script)) {
		wrong += " no script " + kind.script + " ;";
	}
	return { kind, wrong.empty() ? std::string{} : path + " :" + wrong };
}

namespace {
	std::mutex& FactionLock() {
		static auto lock = std::mutex{};
		return lock;
	}
	std::optional<std::array<std::optional<borders::FactionKind>, borders::BaseTower + 1>>& FactionsRead() {
		static auto read = std::optional<std::array<std::optional<borders::FactionKind>, borders::BaseTower + 1>>{};
		return read;
	}

	std::vector<std::string> Split(const std::string& text, const char by) {
		auto out = std::vector<std::string>{};
		auto in = std::istringstream{ text };
		for (auto part = std::string{}; std::getline(in, part, by);) {
			const auto first = part.find_first_not_of(' ');
			const auto last = part.find_last_not_of(' ');
			if (first != std::string::npos) {
				out.push_back(part.substr(first, last - first + 1));
			}
		}
		return out;
	}

	std::vector<int> Numbers(const std::string& text) {
		auto out = std::vector<int>{};
		auto in = std::istringstream{ text };
		for (auto n = 0; in >> n;) {
			out.push_back(n);
		}
		return out;
	}

	std::array<std::optional<borders::FactionKind>, borders::BaseTower + 1> ReadFactions(std::vector<std::string>& errors) {
		auto out = std::array<std::optional<borders::FactionKind>, borders::BaseTower + 1>{};
		const auto folder = std::string{ "./Data/World/factions" };
		for (const auto& file : ska::Assets::list(folder)) {
			if (file.size() <= 4 || file.compare(file.size() - 4, 4, ".ini") != 0) {
				continue;
			}
			const auto path = folder + "/" + file;
			auto kind = borders::FactionKind{};
			kind.key = file.substr(0, file.size() - 4);
			auto in = ska::Assets::stream(path);
			auto wrong = std::string{};
			for (auto line = std::string{}; std::getline(in, line);) {
				while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) {
					line.pop_back();
				}
				const auto equal = line.find('=');
				if (line.empty() || line[0] == '#' || line[0] == ';' || equal == std::string::npos) {
					continue;
				}
				const auto key = line.substr(0, equal);
				const auto value = line.substr(equal + 1);
				kind.values.emplace_back(key, value);
				if (key == "number") { kind.number = std::atoi(value.c_str()); }
				else if (key == "masterpiece") { kind.masterpiece = value; }
				else if (key == "small") {
					const auto parts = Split(value, ',');
					if (parts.size() != 2) {
						wrong += " small : two abilities ;";
					} else {
						kind.small = { parts[0], parts[1] };
					}
				}
				else if (key == "styles") { kind.styles = Split(value, ','); }
				else if (key == "key_small") { kind.keySmall = value; }
				else if (key == "key_big") { kind.keyBig = value; }
				else if (key == "traps") { kind.traps = std::atoi(value.c_str()); }
				else if (key == "deep") { kind.deep = value == "true"; }
				else if (key == "boat") { kind.boat = std::atoi(value.c_str()); }
				else if (key == "cave") { kind.cave = value == "true"; }
				else if (key == "croquis") { kind.croquis.push_back(value); }
				else if (key == "croquis_bridges") { kind.croquisBridges = value; }
				else if (key == "croquis_easels" || key == "croquis_pots") {
					for (const auto& part : Split(value, ',')) {
						const auto n = Numbers(part);
						if (key == "croquis_easels" && n.size() == 2) {
							kind.croquisEasels.emplace_back(n[0], n[1]);
						} else if (key == "croquis_pots" && n.size() == 3) {
							kind.croquisPots.push_back({ n[0], n[1], n[2] });
						} else {
							wrong += " " + key + " : \"" + part + "\" ;";
						}
					}
				}
				else if (key == "croquis_canvas") {
					const auto n = Numbers(value);
					if (n.size() == 2) {
						kind.croquisCanvas = { n[0], n[1] };
					} else {
						wrong += " croquis_canvas : x y ;";
					}
				}
				else if (key == "croquis_strokes") { kind.croquisStrokes = std::atoi(value.c_str()); }
				else if (key == "steps") {
					kind.steps = value;
					if (value != "wood" && value != "stone") {
						wrong += " steps : wood or stone ;";
					}
				}
				else if (key == "stony") { kind.stony = value == "true"; }
				else if (key == "fire") { kind.fire = static_cast<float>(std::clamp(std::atoi(value.c_str()), 0, 100)) / 100.F; }
				else if (key.rfind("backdrop_", 0) == 0) {
					kind.backdrop.emplace_back(key.substr(9), Split(value, ','));
				}
				// (Another key : the scripts' (Map.faction), its name lower case words joined by "_")
				else if (key.empty() || key.find_first_not_of("abcdefghijklmnopqrstuvwxyz_0123456789") != std::string::npos) {
					wrong += " \"" + key + "\" is not a key ;";
				}
			}
			if (kind.number < 0 || kind.number > borders::BaseTower || kind.masterpiece.empty() || kind.styles.size() != 6) {
				wrong += " number 0 to " + std::to_string(borders::BaseTower) + ", masterpiece, six styles ;";
			}
			if (!kind.croquis.empty() && (kind.croquisBridges.size() != kind.croquisEasels.size())) {
				wrong += " croquis : an easel a bridge ;";
			}
			if (wrong.empty() && out[static_cast<std::size_t>(kind.number)]) {
				wrong += " its number is " + out[static_cast<std::size_t>(kind.number)]->key + "'s too ;";
			}
			if (!wrong.empty()) {
				errors.push_back(path + " :" + wrong);
				continue;
			}
			out[static_cast<std::size_t>(kind.number)] = kind;
		}
		return out;
	}
}

const std::array<std::optional<borders::FactionKind>, borders::BaseTower + 1>& borders::FactionKinds() {
	const auto lock = std::lock_guard<std::mutex>{ FactionLock() };
	auto& read = FactionsRead();
	if (!read) {
		auto errors = std::vector<std::string>{};
		read = ReadFactions(errors);
	}
	return *read;
}

std::vector<std::string> borders::ReadFactionKinds() {
	auto errors = std::vector<std::string>{};
	auto kinds = ReadFactions(errors);
	const auto lock = std::lock_guard<std::mutex>{ FactionLock() };
	FactionsRead() = std::move(kinds);
	return errors;
}

const borders::LandSetup& borders::Lands() {
	return Current();
}

int borders::AllTints() {
	return AllTintsOf();
}

std::vector<std::string> borders::SetLandSetup(LandSetup setup) {
	auto errors = std::vector<std::string>{};
	const auto n = static_cast<int>(setup.keys.size());
	// (None : the valley alone, a sandbox ; no ring, no island)
	const auto sandbox = n == 0 && !setup.valley.empty() && setup.around.empty() && setup.layout.isles.empty();
	if ((n < MinLands && !sandbox) || n > MaxLands) {
		errors.push_back("KEYS : " + std::to_string(MinLands) + " to " + std::to_string(MaxLands) + " lands, not " + std::to_string(n));
	}
	const auto sized = [&](const std::vector<int>& values, const char* name) {
		if (static_cast<int>(values.size()) != n) {
			errors.push_back(std::string{ name } + " : one a land (" + std::to_string(n) + "), not " + std::to_string(values.size()));
			return false;
		}
		return true;
	};
	if (sized(setup.seasons, "SEASONS")) {
		for (const auto s : setup.seasons) {
			if (s < 0 || s > 3) {
				errors.push_back("SEASONS : a season is 0 to 3, not " + std::to_string(s));
			}
		}
	}
	{
		auto sorted = setup.around;
		sorted.insert(sorted.end(), setup.outer.begin(), setup.outer.end());
		for (const auto& isle : setup.layout.isles) {
			sorted.push_back(isle.land);
			if (isle.coast != BeyondNumber && std::find(setup.around.begin(), setup.around.end(), isle.coast) == setup.around.end()) {
				errors.push_back("ISLANDS : the coast of an island is a land of the ring (AROUND) or the Beyond, not " + std::to_string(isle.coast));
			}
		}
		// (A land gone, nowhere but in a ring of the plan : placed as it was)
		for (const auto land : setup.blank) {
			if (std::find(sorted.begin(), sorted.end(), land) == sorted.end()) {
				sorted.push_back(land);
			}
		}
		std::sort(sorted.begin(), sorted.end());
		auto once = static_cast<int>(sorted.size()) == n;
		for (auto k = 0; once && k < n; k++) {
			once = sorted[static_cast<std::size_t>(k)] == k;
		}
		if (!once) {
			errors.push_back("AROUND, the ISLANDS of the layout and the outer rings : each land once (0 to " + std::to_string(n - 1) + ")");
		}
		if (setup.around.empty() && !sandbox) {
			errors.push_back("AROUND : the ring has a land at least (none : the valley alone, no island)");
		}
	}
	// (The base factions as they are laid now : Data/World/factions)
	for (const auto& error : ReadFactionKinds()) {
		errors.push_back(error);
	}
	if (sized(setup.like, "LIKE")) {
		for (const auto l : setup.like) {
			if (l < 0 || l >= BaseLands || FactionKindOf(l) == nullptr) {
				errors.push_back("LIKE : a base faction in play (Data/World/factions : its number, 0 to 3), not " + std::to_string(l));
			}
		}
	}
	// The edges : the paper or a moat, never both (an island : a moat ; a land of the ring : either, its moat in place of the paper of its lines)
	if (!setup.edges.empty() && sized(std::vector<int>(setup.edges.size()), "EDGE")) {
		for (auto k = 0; k < n; k++) {
			const auto& edge = setup.edges[static_cast<std::size_t>(k)];
			const auto isle = std::any_of(setup.layout.isles.begin(), setup.layout.isles.end(), [k](const LayoutSetup::Isle& i) { return i.land == k; });
			const auto moat = edge == "moat" || (edge.rfind("moat ", 0) == 0 && edge.size() > 5 && edge.find(' ', 5) == std::string::npos);
			if (edge != "paper" && !moat) {
				errors.push_back("EDGE : \"paper\", \"moat\" or \"moat <kind>\", not \"" + edge + "\"");
			} else if (isle && !moat) {
				errors.push_back("EDGE : \"" + setup.keys[static_cast<std::size_t>(k)] + "\" is an island : its edge is its moat");
			} else if (!isle && moat && setup.layout.center < 0) {
				// (A moat around a land of the ring needs the valley, for now : without one, its edge is the paper)
				setup.edges[static_cast<std::size_t>(k)] = "paper";
			}
		}
	}
	// The kinds of the moats (Data/World/moats/<kind>.ini : sheet, season, way ; the water built in)
	setup.moats.clear();
	for (auto k = std::size_t{ 0 }; k < setup.edges.size(); k++) {
		auto kind = MoatKind{};
		const auto& edge = setup.edges[k];
		if (edge.rfind("moat ", 0) == 0 && edge != "moat water") {
			kind.name = edge.substr(5);
			const auto path = "./Data/World/moats/" + kind.name + ".ini";
			if (!ska::Assets::exists(path)) {
				errors.push_back("EDGE : \"" + edge + "\" : no kind of moat " + kind.name + " (" + path + ")");
			} else {
				auto in = ska::Assets::stream(path);
				auto line = std::string{};
				kind.season = -1;
				while (std::getline(in, line)) {
					const auto equal = line.find('=');
					if (line.empty() || line[0] == '#' || line[0] == ';' || equal == std::string::npos) {
						continue;
					}
					const auto key = line.substr(0, equal);
					const auto value = std::atoi(line.c_str() + equal + 1);
					kind.sheet = key == "sheet" ? value : kind.sheet;
					kind.way = key == "way" ? value : kind.way;
					// (look=paper : its band bare paper)
					if (key == "look") {
						auto look = std::string{};
						std::istringstream{ line.substr(equal + 1) } >> look;
						kind.paper = look == "paper";
					}
					// (season=<s> or a list, a season each ford : "0, 2, 3")
					if (key == "season") {
						auto seasons = std::istringstream{ line.substr(equal + 1) };
						kind.seasons.clear();
						for (auto word = std::string{}; std::getline(seasons, word, ',');) {
							if (word.find_first_not_of(" \t\r") != std::string::npos) {
								kind.seasons.push_back(std::atoi(word.c_str()));
							}
						}
						kind.season = kind.seasons.empty() ? -1 : kind.seasons.front();
					}
				}
				const auto badSeason = kind.seasons.empty() || std::any_of(kind.seasons.begin(), kind.seasons.end(), [](const int s) { return s < 0 || s > 3; });
				if ((kind.sheet <= 0 && !kind.paper) || badSeason || kind.way < 2) {
					errors.push_back(path + " : sheet (a sheet of Sprites/Charsets) or look=paper, season 0 to 3 (or a list of them), way 2 blocks at least");
				}
			}
		}
		setup.moats.push_back(kind);
	}
	// The kinds of the peaks (Data/World/peaks/<kind>.ini ; the snow built in ; a kind no pack in play brings : the snow, as a land whose pack
	// is not there is played all the same : tests/packs_check.py checks that each kind named is brought by a pack)
	setup.peakKinds.clear();
	for (const auto& peak : setup.peaks) {
		auto kind = PeakKind{};
		if (peak != "snow" && ska::Assets::exists("./Data/World/peaks/" + peak + ".ini")) {
			const auto parsed = ParsePeakKind(peak);
			if (!parsed.second.empty()) {
				errors.push_back("PEAK : \"" + peak + "\" : " + parsed.second);
			}
			kind = parsed.first;
		}
		setup.peakKinds.push_back(kind);
	}
	// (Two moats of the ring side by side : whose is the water between them ; not yet)
	if (!setup.edges.empty() && setup.around.size() > 1) {
		const auto moatAround = [&](const std::size_t i) {
			const auto land = static_cast<std::size_t>(setup.around[i % setup.around.size()]);
			return land < setup.edges.size() && setup.edges[land] != "paper";
		};
		for (auto i = std::size_t{ 0 }; i < setup.around.size(); i++) {
			if (moatAround(i) && moatAround(i + 1) && (setup.around.size() > 2 || i == 0)) {
				errors.push_back("EDGE : two lands of the ring side by side with a moat each, not yet");
			}
		}
	}
	if (setup.sea < -1 || setup.sea >= n) {
		errors.push_back("SEA : a land or -1, not " + std::to_string(setup.sea));
	}
	// (The valley, when there is one : the start and the disc around it ; none : the start in a land of the ring, the disc its own)
	if (!setup.valley.empty() && (setup.start != ValleyNumber || setup.layout.center != ValleyNumber)) {
		errors.push_back("the valley (a land with FACTION false) is the START and the CENTER, for now");
	}
	if (setup.valley.empty() && (setup.layout.center != -1 || std::find(setup.around.begin(), setup.around.end(), setup.start) == setup.around.end())) {
		errors.push_back("without a valley : no CENTER, the START a land of the ring (AROUND)");
	}
	if ((setup.home < 0 || setup.home >= n) && !(sandbox && setup.home == -1)) {
		errors.push_back("HOME : a land, not " + std::to_string(setup.home));
	}
	const auto& l = setup.layout;
	const auto positive = [&](const std::vector<int>& values, const char* name) {
		if (values.empty()) {
			errors.push_back(std::string{ name } + " : at least one radius");
		}
		for (const auto v : values) {
			if (v <= 0) {
				errors.push_back(std::string{ name } + " : a radius is more than 0, not " + std::to_string(v));
			}
		}
	};
	positive(l.valleys, "VALLEY");
	positive(l.outers, "RING");
	if (!l.valleys.empty() && !l.outers.empty()
		&& *std::min_element(l.outers.begin(), l.outers.end()) - *std::max_element(l.valleys.begin(), l.valleys.end()) < l.ringLeast) {
		errors.push_back("RING : each outer radius at least RING_LEAST (" + std::to_string(l.ringLeast) + ") past each radius of the VALLEY");
	}
	if (!l.isles.empty() && (l.isleRadii.empty() || l.moat < 4 || l.ford < 0 || l.ford * 2 > l.moat * 4 || l.dip < l.moat)) {
		errors.push_back("ISLAND_RADII : at least one ; MOAT at least 4 ; FORD from 0 ; DIP at least the MOAT");
	}
	if (l.rotations < 1 || l.valleyWave < 0. || l.outerWave < 0. || l.rayWave < 0. || l.valleyLeast < 0 || l.ringLeast < 0) {
		errors.push_back("ROTATIONS at least 1, the waves and the least sizes not below 0");
	}
	auto keys = std::set<std::string>{ "valley", "beyond", "paper" };
	auto all = setup.keys;
	if (!setup.valley.empty()) {
		all.push_back(setup.valley);
	}
	for (const auto& key : all) {
		if (key.empty() || !keys.insert(key).second) {
			errors.push_back("KEYS : \"" + key + "\" twice, empty or a word of the game (valley, beyond, paper)");
		}
		// (A key names the land in the saves, in the notes split on "_" : no "_", not a number)
		if (key.find_first_of("_ ;=") != std::string::npos || key.find_first_not_of("0123456789") == std::string::npos) {
			errors.push_back("KEYS : \"" + key + "\" has no \"_\", no space, and is not a number");
		}
	}
	if (errors.empty()) {
		auto tints = 0;
		for (const auto s : setup.seasons) {
			tints |= 1 << s;
		}
		AllTintsOf() = tints;
		Current() = std::move(setup);
	}
	return errors;
}
