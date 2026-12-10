#pragma once
#include <regex>
#include <string>
#include <vector>

// The names of a save that carry a land : by its key (Data/World/lands.miniska KEYS, the valley's last), never by its number, so that a
// save stays the same whatever packs are installed (the design "lands as packs"). A save from before names them by number : read once
// through Old (its variables.ini, its carnet.ini without their [Lands]), then written with the keys. The names of the world (its files,
// its landmarks : w_poste_<n>, w_croquis_<id>, the characters of its chunks) stay numbered : the world is frozen, its numbers with it.
// Plain C++ (tests/lands/LandNamesTest.cpp, ctest -R sad_land_names).
namespace landnames {
	// keys : the land of each number (the factions, then the valley) ; a number out of them stays as it is
	inline std::string Old(const std::string& name, const bool claim, const std::vector<std::string>& keys) {
		const auto key = [&keys](const std::string& number, const int shift) -> const std::string* {
			const auto n = std::stoll(number) - shift;
			return n >= 0 && n < static_cast<long long>(keys.size()) ? &keys[static_cast<std::size_t>(n)] : nullptr;
		};
		auto m = std::smatch{};
		if (!claim) {
			// The small dungeons done (petit_<land>_<which>), the variables of a Croquis of a land (croquis<1 + land>_...), the strokes of an Etude's faction
			static const auto petit = std::regex{ "petit_([0-9]+)_([0-9]+)" };
			static const auto croquis = std::regex{ "croquis([0-9]+)_(.+)" };
			static const auto traits = std::regex{ "traits_([0-9]+)" };
			if (std::regex_match(name, m, petit)) {
				const auto* k = key(m[1], 0);
				return k == nullptr ? name : "petit_" + *k + "_" + m[2].str();
			}
			if (std::regex_match(name, m, croquis)) {
				const auto* k = key(m[1], 1);
				return k == nullptr ? name : "croquis_" + *k + "_" + m[2].str();
			}
			if (std::regex_match(name, m, traits)) {
				const auto* k = key(m[1], 0);
				return k == nullptr ? name : "traits_" + *k;
			}
			return name;
		}
		// A masterpiece done or opened, a dab of a camp or of a castle, an outpost's crate, a mastery, the canvas of the start ; a rank ; the
		// marks of a faction ; a Croquis of a land finished, its note ; the note of a camp
		static const auto plain = std::regex{ "(chef_ouvert|chef|palette_chateau|palette|poste|maitrise|depart_choix)_([0-9]+)" };
		static const auto rank = std::regex{ "(rang|rep)_([0-9]+)_(.*)" };
		static const auto croquis = std::regex{ "(croquis_terre|note_croquis)_([0-9]+)" };
		static const auto camp = std::regex{ "note_campement_([0-9]+)_(.*)" };
		if (std::regex_match(name, m, plain)) {
			const auto* k = key(m[2], 0);
			return k == nullptr ? name : m[1].str() + "_" + *k;
		}
		if (std::regex_match(name, m, rank)) {
			const auto* k = key(m[2], 0);
			return k == nullptr ? name : m[1].str() + "_" + *k + "_" + m[3].str();
		}
		if (std::regex_match(name, m, croquis)) {
			// (croquis_terre_1, note_croquis_1 : the Croquis 1 + land ; note_croquis_0, the first one, has no land)
			const auto* k = key(m[2], 1);
			return k == nullptr ? name : m[1].str() + "_" + *k;
		}
		if (std::regex_match(name, m, camp)) {
			const auto* k = key(m[1], 0);
			return k == nullptr ? name : "note_campement_" + *k + "_" + m[2].str();
		}
		return name;
	}

	// The keys of a save, as written in its [Lands] ("a b c")
	inline std::string Join(const std::vector<std::string>& keys) {
		auto out = std::string{};
		for (const auto& k : keys) {
			out += (out.empty() ? "" : " ") + k;
		}
		return out;
	}
}
