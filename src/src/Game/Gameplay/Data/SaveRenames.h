#pragma once
#include <string>
#include <unordered_map>
#include "Base/IO/Assets.h"

// What a pack renamed since its saves were made (Data/Packs/renames.ini, the top layer that has it : the Kanto pack's, its saves made before
// the base had its own words) : [Variables] and [Claims], "old=new". A save is read through it (its variables, the claims of its Carnet), then
// written with the new names. The base has none.
namespace saverenames {
	struct Table {
		std::unordered_map<std::string, std::string> variables;
		std::unordered_map<std::string, std::string> claims;
	};

	inline Table Parse(const std::string& text) {
		auto table = Table{};
		auto* section = static_cast<std::unordered_map<std::string, std::string>*>(nullptr);
		auto start = std::size_t{ 0 };
		while (start <= text.size()) {
			auto end = text.find('\n', start);
			auto line = text.substr(start, end == std::string::npos ? std::string::npos : end - start);
			start = end == std::string::npos ? text.size() + 1 : end + 1;
			if (!line.empty() && line.back() == '\r') {
				line.pop_back();
			}
			if (line.empty() || line.front() == ';' || line.front() == '#') {
				continue;
			}
			if (line.front() == '[') {
				section = line == "[Variables]" ? &table.variables : line == "[Claims]" ? &table.claims : nullptr;
				continue;
			}
			const auto separator = line.find('=');
			if (section != nullptr && separator != std::string::npos && separator > 0) {
				(*section)[line.substr(0, separator)] = line.substr(separator + 1);
			}
		}
		return table;
	}

	// (Read once : the packs do not change while the game runs)
	inline const Table& Current() {
		static const auto table = [] {
			const auto text = ska::Assets::read("./Data/Packs/renames.ini");
			return text.has_value() ? Parse(*text) : Table{};
		}();
		return table;
	}

	inline std::string Renamed(const std::unordered_map<std::string, std::string>& names, const std::string& name) {
		const auto found = names.find(name);
		return found == names.end() ? name : found->second;
	}

	inline std::string Variable(const std::string& name) {
		return Renamed(Current().variables, name);
	}

	inline std::string Claim(const std::string& name) {
		return Renamed(Current().claims, name);
	}
}
