#include "Lands.h"
#include <algorithm>
#include <set>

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
	if (n < MinLands || n > MaxLands) {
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
	if (sized(setup.around, "AROUND")) {
		auto sorted = setup.around;
		std::sort(sorted.begin(), sorted.end());
		for (auto k = 0; k < n; k++) {
			if (sorted[static_cast<std::size_t>(k)] != k) {
				errors.push_back("AROUND : each land once (0 to " + std::to_string(n - 1) + ")");
				break;
			}
		}
	}
	if (sized(setup.like, "LIKE")) {
		for (const auto l : setup.like) {
			if (l < 0 || l >= BaseLands) {
				errors.push_back("LIKE : a base faction is 0 to 3, not " + std::to_string(l));
			}
		}
	}
	if (setup.sea < -1 || setup.sea >= n) {
		errors.push_back("SEA : a land or -1, not " + std::to_string(setup.sea));
	}
	if (setup.home < 0 || setup.home >= n) {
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
	if (l.rotations < 1 || l.valleyWave < 0. || l.outerWave < 0. || l.rayWave < 0. || l.valleyLeast < 0 || l.ringLeast < 0) {
		errors.push_back("ROTATIONS at least 1, the waves and the least sizes not below 0");
	}
	auto keys = std::set<std::string>{ "valley", "beyond", "paper" };
	for (const auto& key : setup.keys) {
		if (key.empty() || !keys.insert(key).second) {
			errors.push_back("KEYS : \"" + key + "\" twice, empty or a word of the game (valley, beyond, paper)");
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
