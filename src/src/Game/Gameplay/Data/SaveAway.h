#pragma once
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>
#include "Base/IO/Assets.h"

// The chromis of a save whose species the packs played do not have (a save of the Kanto pack played on the base alone : its species
// 1 to 151) : set aside when the save is read, in <save>/Away/ (<n>_<Team or Box>.ini, n in the order they left), the others of the team
// and of the box closing ranks ; the save played again with a pack that has them, they come back where they were (the team, else the box
// when the team is full ; the other one when theirs is). Nothing is lost, and nothing reads a species it does not know. Plain C++.
namespace saveaway {
	// The species of a member (its [Data] id), -1 : none
	inline int SpeciesOf(const std::string& text) {
		auto inData = false;
		auto start = std::size_t{ 0 };
		while (start < text.size()) {
			auto end = text.find('\n', start);
			auto line = text.substr(start, end == std::string::npos ? std::string::npos : end - start);
			start = end == std::string::npos ? text.size() : end + 1;
			if (!line.empty() && line.back() == '\r') {
				line.pop_back();
			}
			if (!line.empty() && line.front() == '[') {
				inData = line == "[Data]";
			} else if (inData && line.compare(0, 3, "id=") == 0) {
				try {
					return std::stoi(line.substr(3));
				} catch (...) {
					return -1;
				}
			}
		}
		return -1;
	}

	struct Folder {
		std::string name;
		int max;
	};

	struct Moves {
		int away = 0;
		int back = 0;
	};

	// "known" : a species the packs played have (the game : Data/Monsters/<id>.ini)
	inline Moves Settle(const std::string& save, const std::function<bool(int)>& known, const std::vector<Folder>& folders) {
		namespace fs = std::filesystem;
		auto moves = Moves{};
		auto error = std::error_code{};
		const auto away = save + "/Away/";
		const auto file = [&](const Folder& f, int index) { return save + "/" + f.name + "/" + std::to_string(index) + ".ini"; };
		const auto size = [&](const Folder& f) {
			auto n = 0;
			while (n < f.max && ska::Assets::exists(file(f, n))) {
				n++;
			}
			return n;
		};
		const auto species = [](const std::string& path) { return SpeciesOf(ska::Assets::read(path).value_or(std::string{})); };
		// Those away, in the order they left : "<n>_<folder>.ini"
		auto aside = std::vector<std::pair<int, std::string>>{};
		if (fs::is_directory(away, error)) {
			for (const auto& entry : fs::directory_iterator(away, error)) {
				const auto name = entry.path().filename().string();
				const auto cut = name.find('_');
				if (cut == std::string::npos || name.size() < 5 || name.compare(name.size() - 4, 4, ".ini") != 0) {
					continue;
				}
				try {
					aside.emplace_back(std::stoi(name.substr(0, cut)), name);
				} catch (...) {
				}
			}
		}
		std::sort(aside.begin(), aside.end());
		auto next = aside.empty() ? 0 : aside.back().first + 1;
		// Set aside : the members of an unknown species, the others closing ranks
		for (const auto& f : folders) {
			const auto count = size(f);
			auto kept = 0;
			for (auto i = 0; i < count; i++) {
				const auto from = file(f, i);
				if (known(species(from))) {
					if (kept != i) {
						fs::rename(from, file(f, kept), error);
					}
					kept++;
					continue;
				}
				fs::create_directories(away, error);
				char number[16];
				std::snprintf(number, sizeof(number), "%06d", next++);
				fs::rename(from, away + number + "_" + f.name + ".ini", error);
				moves.away++;
			}
		}
		// Back : those away whose species is known again, where they were (else the other folder), while there is room
		for (const auto& [n, name] : aside) {
			const auto path = away + name;
			if (!known(species(path))) {
				continue;
			}
			const auto from = name.substr(name.find('_') + 1, name.size() - name.find('_') - 5);
			auto order = folders;
			std::stable_sort(order.begin(), order.end(), [&](const Folder& a, const Folder& b) { return a.name == from && b.name != from; });
			for (const auto& f : order) {
				const auto at = size(f);
				if (at < f.max) {
					fs::create_directories(save + "/" + f.name, error);
					fs::rename(path, file(f, at), error);
					moves.back++;
					break;
				}
			}
		}
		if (fs::is_directory(away, error) && fs::is_empty(away, error)) {
			fs::remove(away, error);
		}
		return moves;
	}
}
