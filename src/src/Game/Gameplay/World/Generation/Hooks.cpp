#include "Hooks.h"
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
	if (place.need != "free" && place.need != "open") {
		throw std::runtime_error{ hook + " : \"" + text + "\" : the need is free or open, not " + place.need };
	}
	if (place.x < 0 || place.y < 0 || place.x >= regionSize || place.y >= regionSize) {
		throw std::runtime_error{ hook + " : \"" + text + "\" : the block is in the region, 0 .. " + std::to_string(regionSize - 1) };
	}
	std::getline(in >> std::ws, place.line);
	if (place.line.find(".miniska") == std::string::npos) {
		throw std::runtime_error{ hook + " : \"" + text + "\" : no event (<script>.miniska, <arguments>)" };
	}
	return place;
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
