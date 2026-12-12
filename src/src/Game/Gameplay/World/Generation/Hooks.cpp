#include "Hooks.h"
#include <cstdlib>
#include <sstream>
#include <stdexcept>

namespace {
	worldgen::RegionHooksFactory& Factory() {
		static auto factory = worldgen::RegionHooksFactory{};
		return factory;
	}

	void ReplaceAll(std::string& text, const std::string& mark, const std::string& value) {
		for (auto at = text.find(mark); at != std::string::npos; at = text.find(mark, at + value.size())) {
			text.replace(at, mark.size(), value);
		}
	}
}

worldgen::HookPlace worldgen::ParseHookPlace(const std::string& hook, const std::string& text, const int regionSize) {
	auto in = std::istringstream{ text };
	auto place = HookPlace{};
	place.hook = hook;
	if (!(in >> place.x >> place.y >> place.need)) {
		throw std::runtime_error{ hook + " : \"" + text + "\" is not \"<x> <y> <need> <event>\"" };
	}
	if (place.need != "free" && place.need != "open" && place.need != "ruin" && place.need != "haunt" && place.need != "path") {
		throw std::runtime_error{ hook + " : \"" + text + "\" : the need is free, open, ruin, haunt or path, not " + place.need };
	}
	if (place.x < 0 || place.y < 0 || place.x >= regionSize || place.y >= regionSize) {
		throw std::runtime_error{ hook + " : \"" + text + "\" : the block is in the region, 0 .. " + std::to_string(regionSize - 1) };
	}
	if (place.need == "path") {
		const auto wrong = [&](const std::string& why) { return std::runtime_error{ hook + " : \"" + text + "\" : " + why }; };
		auto path = HookRuin{};
		path.hook = hook;
		path.x = place.x;
		path.y = place.y;
		path.path.emplace_back(place.x, place.y);
		for (auto word = std::string{}; in >> word;) {
			if (word.rfind("paving=", 0) == 0) {
				path.paving = word.substr(7);
				if (!PavingDrawn(path.paving)) {
					throw wrong("no paving " + path.paving + " (ancient, mosaic, slab, cobble, pebble)");
				}
			} else if (word.rfind("width=", 0) == 0) {
				auto value = std::istringstream{ word.substr(6) };
				if (!(value >> path.width) || !(value >> std::ws).eof() || path.width < 1. || path.width > 6.) {
					throw wrong("the width is 1 .. 6");
				}
			} else {
				auto at = std::istringstream{ word };
				auto x = 0, y = 0;
				auto comma = ' ';
				if (!(at >> x >> comma >> y) || comma != ',' || !(at >> std::ws).eof() || x < 0 || y < 0 || x >= regionSize || y >= regionSize) {
					throw wrong("\"" + word + "\" is not paving=, width= nor a point <x>,<y> of the region");
				}
				path.path.emplace_back(x, y);
			}
		}
		if (path.paving.empty() || path.width == 0. || path.path.size() < 2) {
			throw wrong("a path has its paving=, its width= and a point at least");
		}
		place.ruin = path;
		return place;
	}
	if (place.need == "ruin" || place.need == "haunt") {
		const auto wrong = [&](const std::string& why) { return std::runtime_error{ hook + " : \"" + text + "\" : " + why }; };
		// "<dx>,<dy>" within the reach of a ruin
		const auto offset = [&](const std::string& word) {
			auto at = std::istringstream{ word };
			auto dx = 0, dy = 0;
			auto comma = ' ';
			if (!(at >> dx >> comma >> dy) || comma != ',' || !(at >> std::ws).eof() || std::abs(dx) > RuinReach || std::abs(dy) > RuinReach) {
				throw wrong("\"" + word + "\" is not <dx>,<dy> within " + std::to_string(RuinReach));
			}
			return std::pair{ dx, dy };
		};
		auto ruin = HookRuin{};
		ruin.hook = hook;
		ruin.x = place.x;
		ruin.y = place.y;
		ruin.haunted = place.need == "haunt";
		for (auto word = std::string{}; in >> word;) {
			if (ruin.haunted && word.rfind("stroke=", 0) == 0) {
				ruin.stroke = word.substr(7);
			} else if (ruin.haunted && word.rfind("tiles=", 0) == 0) {
				ruin.tiles = word.substr(6);
				if (ruin.tiles.empty() || ruin.tiles.find_first_not_of("abcdefghijklmnopqrstuvwxyz_0123456789") != std::string::npos) {
					throw wrong("the tiles are a kind of the dungeons, its name in a-z, 0-9, _ (Resources/Dungeon/<kind>.png)");
				}
			} else if (ruin.haunted && word.rfind("tint=", 0) == 0) {
				auto value = std::istringstream{ word.substr(5) };
				if (!(value >> ruin.tint) || !(value >> std::ws).eof() || ruin.tint < -1 || ruin.tint > 3) {
					throw wrong("the tint is a season, 0 .. 3 (-1 : none)");
				}
			} else if (word.rfind("paving=", 0) == 0) {
				ruin.paving = word.substr(7);
				if (ruin.paving != "-" && !PavingDrawn(ruin.paving)) {
					throw wrong("no paving " + ruin.paving + " (ancient, mosaic, slab, cobble, pebble, or - : none)");
				}
			} else if (word.rfind("radius=", 0) == 0) {
				auto value = std::istringstream{ word.substr(7) };
				if (!(value >> ruin.radius) || !(value >> std::ws).eof() || ruin.radius < 0. || ruin.radius > RuinReach - 2) {
					throw wrong("the radius is 0 .. " + std::to_string(RuinReach - 2));
				}
			} else if (word.rfind("mark=", 0) == 0) {
				ruin.mark = offset(word.substr(5));
			} else if (const auto a = word.find('@'); a != std::string::npos && a > 0) {
				ruin.stamps.emplace_back(word.substr(0, a), offset(word.substr(a + 1)));
			} else {
				throw wrong("\"" + word + "\" is not paving=, radius=, mark= nor <stamp>@<dx>,<dy>");
			}
		}
		if (ruin.paving.empty() || ruin.stamps.empty()) {
			throw wrong("a ruin has its paving= and a stamp at least");
		}
		if (ruin.haunted && (ruin.stroke.empty() || ruin.stroke.find_first_of(", ") != std::string::npos)) {
			throw wrong("a haunted house has its stroke= (a mark of the Carnet, no comma)");
		}
		place.ruin = ruin;
		return place;
	}
	std::getline(in >> std::ws, place.line);
	if (place.line.find(".miniska") == std::string::npos) {
		throw std::runtime_error{ hook + " : \"" + text + "\" : no event (<script>.miniska, <arguments>)" };
	}
	return place;
}

bool worldgen::PavingDrawn(const std::string& paving) {
	// (tools/render3d scenes/ancient.js PAVINGS)
	return paving == "ancient" || paving == "mosaic" || paving == "slab" || paving == "cobble" || paving == "pebble";
}

std::string worldgen::HookEvent(const std::string& line, const int x, const int y, const int zone, const int land) {
	auto out = line;
	ReplaceAll(out, "$x", std::to_string(x));
	ReplaceAll(out, "$y", std::to_string(y));
	ReplaceAll(out, "$zone", std::to_string(zone));
	ReplaceAll(out, "$land", std::to_string(land));
	return out;
}

void worldgen::SetRegionHooks(RegionHooksFactory factory) {
	Factory() = std::move(factory);
}

std::unique_ptr<worldgen::RegionHooks> worldgen::MakeRegionHooks() {
	if (!Factory()) {
		return nullptr;
	}
	auto hooks = Factory()();
	return hooks != nullptr && !hooks->names().empty() ? std::move(hooks) : nullptr;
}

std::string& worldgen::RegionHooksFolder() {
	static auto folder = std::string{ "./Data/World/regions" };
	return folder;
}
