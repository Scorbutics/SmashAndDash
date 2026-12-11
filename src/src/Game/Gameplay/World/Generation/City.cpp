#include <algorithm>
#include <mutex>
#include <stdexcept>
#include <utility>
#include "Biomes.h"
#include "City.h"
#include "Hooks.h"
#include "Villages.h"

namespace {
	using worldgen::CityCell;

	constexpr std::pair<CityCell, const char*> Names[] = {
		{ CityCell::Out, "out" }, { CityCell::Garden, "garden" }, { CityCell::Street, "street" }, { CityCell::Plaza, "plaza" },
		{ CityCell::Stairs, "stairs" }, { CityCell::Wall, "wall" }, { CityCell::Building, "building" }, { CityCell::Hedge, "hedge" },
	};

	struct Planner {
		std::mutex mutex;
		worldgen::CityPlanner planner;
		std::vector<std::string> errors;
	};
	Planner& ThePlanner() {
		static auto planner = Planner{};
		return planner;
	}
}

worldgen::CityCell worldgen::CityCellNamed(const std::string& name) {
	for (const auto& [cell, text] : Names) {
		if (name == text) {
			return cell;
		}
	}
	throw std::invalid_argument{ "\"" + name + "\" is not a block of a city (garden, street, plaza, stairs, wall, building, hedge, out)" };
}

const char* worldgen::CityCellName(CityCell cell) {
	for (const auto& [c, text] : Names) {
		if (c == cell) {
			return text;
		}
	}
	return "out";
}

std::string worldgen::CityScript(const std::string& city) {
	return "Data/World/cities/" + city + ".miniska";
}

const std::string& worldgen::CityPlan::pavingAt(int x, int y) const {
	static const auto none = std::string{};
	if (!inside(x, y)) {
		return none;
	}
	const auto p = paving[index(x, y)];
	return p == 255 ? none : pavings[p];
}

std::string worldgen::CheckCity(const CityPlan& p) {
	const auto at = [](int x, int y) { return "(" + std::to_string(x) + ", " + std::to_string(y) + ")"; };
	if (p.width < 3 || p.height < 3 || p.width > CityMost || p.height > CityMost) {
		return "its size " + std::to_string(p.width) + " x " + std::to_string(p.height) + " (3 to " + std::to_string(CityMost) + " a side)";
	}
	for (const auto& paving : p.pavings) {
		if (!PavingDrawn(paving)) {
			return "no paving " + paving + " drawn (ancient, mosaic, slab, cobble, pebble)";
		}
	}
	const auto& structures = BiomeKinds().structures();
	for (const auto& b : p.buildings) {
		const auto who = "its building " + b.structure + " at " + at(b.x0 - p.x0, b.y0 - p.y0);
		for (auto y = b.y0; y < b.y0 + b.h; y++) {
			for (auto x = b.x0; x < b.x0 + b.w; x++) {
				if (p.cell(x, y) != CityCell::Building) {
					return who + " : out of the city, or over another";
				}
			}
		}
		const auto dx = b.x0 + b.door, dy = b.y0 + b.h;
		if (!p.walked(dx, dy)) {
			return who + " : its door has no street below it " + at(dx - p.x0, dy - p.y0);
		}
	}
	for (const auto& piece : p.pieces) {
		const auto& st = structures.at(piece.structure);
		for (auto y = piece.y0; y < piece.y0 + st.h; y++) {
			for (auto x = piece.x0; x < piece.x0 + st.w; x++) {
				if (p.cell(x, y) != CityCell::Building) {
					return "its piece " + piece.structure + " at " + at(piece.x0 - p.x0, piece.y0 - p.y0) + " : out of the city, or over another";
				}
			}
		}
	}
	for (const auto& [x, y] : p.stairs) {
		if (p.cell(x, y) != CityCell::Stairs || p.level(x, y) != p.level(x, y + 1) + 1 || !p.walked(x, y - 1) || !p.walked(x, y + 1)) {
			return "its stair at " + at(x - p.x0, y - p.y0) + " : a block stairs, a level above the block below it, walked on above and below";
		}
	}
	for (auto y = p.y0; y < p.y0 + p.height; y++) {
		for (auto x = p.x0; x < p.x0 + p.width; x++) {
			if (p.cell(x, y) == CityCell::Stairs && std::find(p.stairs.begin(), p.stairs.end(), std::pair<int, int>{ x, y }) == p.stairs.end()) {
				return "a block stairs at " + at(x - p.x0, y - p.y0) + " that is no stair (City.stairs)";
			}
		}
	}
	if (p.gate.second != p.y0 + p.height || !p.walked(p.gate.first, p.gate.second - 1)) {
		return "its gate " + at(p.gate.first - p.x0, p.gate.second - p.y0) + " : the block below its south edge, under a block walked on";
	}
	if (p.level(p.gate.first, p.gate.second - 1) != 0) {
		return "its gate : on the level 0 (the land around)";
	}
	return {};
}

void worldgen::SetCityPlanner(CityPlanner planner) {
	auto& p = ThePlanner();
	const auto lock = std::lock_guard{ p.mutex };
	p.planner = std::move(planner);
}

std::shared_ptr<const worldgen::CityPlan> worldgen::PlanCity(const CitySite& site) {
	auto& p = ThePlanner();
	const auto lock = std::lock_guard{ p.mutex };
	if (!p.planner) {
		return nullptr;
	}
	auto error = std::string{};
	auto plan = p.planner(site, error);
	if (plan != nullptr) {
		error = CheckCity(*plan);
	}
	if (!error.empty()) {
		p.errors.push_back("the city " + site.city + " at " + std::to_string(site.x) + " " + std::to_string(site.y) + " (" + CityScript(site.city) + ") : " + error);
		return nullptr;
	}
	return plan;
}

std::vector<std::string> worldgen::CityErrors() {
	auto& p = ThePlanner();
	const auto lock = std::lock_guard{ p.mutex };
	return std::exchange(p.errors, {});
}
