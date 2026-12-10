#include "Lands.h"
#include <algorithm>
#include <set>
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
	if (sized(setup.like, "LIKE")) {
		for (const auto l : setup.like) {
			if (l < 0 || l >= BaseLands) {
				errors.push_back("LIKE : a base faction is 0 to 3, not " + std::to_string(l));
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
				errors.push_back("EDGE : \"" + setup.keys[static_cast<std::size_t>(k)] + "\" : a moat around a land of the ring needs the valley, for now");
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
					kind.season = key == "season" ? value : kind.season;
					kind.way = key == "way" ? value : kind.way;
				}
				if (kind.sheet <= 0 || kind.season < 0 || kind.season > 3 || kind.way < 2) {
					errors.push_back(path + " : sheet (a sheet of Sprites/Charsets), season 0 to 3, way 2 blocks at least");
				}
			}
		}
		setup.moats.push_back(kind);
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
