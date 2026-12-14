#include "Tomes.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include "Base/IO/Assets.h"
#include "Base/IO/Readers/IniReader.h"
#include "SavePaths.h"

namespace fs = std::filesystem;

namespace {
	std::string Trimmed(const std::string& text) {
		const auto first = text.find_first_not_of(" \t\r\n");
		if (first == std::string::npos) {
			return {};
		}
		return text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
	}

	std::vector<std::string> Split(const std::string& text, const char by) {
		auto out = std::vector<std::string>{};
		auto in = std::istringstream{ text };
		for (auto part = std::string{}; std::getline(in, part, by);) {
			part = Trimmed(part);
			if (!part.empty()) {
				out.push_back(part);
			}
		}
		return out;
	}

	std::string Joined(const std::vector<std::string>& parts, const std::string& by) {
		auto text = std::string{};
		for (const auto& part : parts) {
			text += (text.empty() ? "" : by) + part;
		}
		return text;
	}

	std::string Trainer(const std::string& save) {
		return SaveDirectory() + save + "/trainer.ini";
	}

	std::string Get(const ska::IniReader& reader, const std::string& key) {
		return reader.exists(key) ? reader.get<std::string>(key) : std::string{};
	}

	// (A file or a folder of the save into the page : moved, not copied)
	void Move(const fs::path& from, const fs::path& to) {
		if (fs::exists(from)) {
			fs::create_directories(to.parent_path());
			fs::rename(from, to);
		}
	}

	// The files of a folder named <number>.ini, by their number
	std::map<int, fs::path> Numbered(const fs::path& folder) {
		auto out = std::map<int, fs::path>{};
		auto error = std::error_code{};
		for (const auto& entry : fs::directory_iterator{ folder, error }) {
			const auto stem = entry.path().stem().string();
			if (entry.path().extension() == ".ini" && !stem.empty() && std::all_of(stem.begin(), stem.end(), [](const char c) { return c >= '0' && c <= '9'; })) {
				out[std::stoi(stem)] = entry.path();
			}
		}
		return out;
	}
}

tomes::Rules tomes::Read(const std::string& text) {
	auto rules = Rules{};
	auto in = std::istringstream{ text };
	auto section = std::string{};
	for (auto line = std::string{}; std::getline(in, line);) {
		line = Trimmed(line.substr(0, line.find(';')));
		if (line.empty() || line[0] == '#') {
			continue;
		}
		if (line[0] == '[') {
			section = Trimmed(line.substr(1, line.find(']') - 1));
			continue;
		}
		const auto equal = line.find('=');
		if (equal == std::string::npos) {
			continue;
		}
		const auto key = section + " " + Trimmed(line.substr(0, equal));
		const auto value = Trimmed(line.substr(equal + 1));
		try {
			if (key == "Bond slots") {
				rules.slots = std::max(1, std::stoi(value));
			} else if (key == "Bond every") {
				rules.every = std::max(1, std::stoi(value));
			} else if (key == "Sketch steps") {
				rules.sketch = std::max(0, std::stoi(value));
			} else if (key == "Pick remember") {
				rules.remember = std::max(0, std::stoi(value));
			} else if (key == "Crossing stays") {
				rules.stays.clear();
				for (const auto& id : Split(value, ',')) {
					rules.stays.push_back(std::stoi(id));
				}
			} else if (key == "Crossing claims") {
				rules.claims = Split(value, ',');
			}
		} catch (const std::exception&) {
			// (A value that is not a number : the default)
		}
	}
	return rules;
}

const tomes::Rules& tomes::Current() {
	static const auto rules = Read(ska::Assets::read("Data/Tomes/tomes.ini").value_or(std::string{}));
	return rules;
}

bool tomes::Crosses(const std::string& claim, const std::vector<std::string>& claims) {
	return std::any_of(claims.begin(), claims.end(), [&claim](const std::string& pattern) {
		if (pattern.size() > 1 && pattern.back() == '*') {
			return claim.compare(0, pattern.size() - 1, pattern, 0, pattern.size() - 1) == 0;
		}
		if (pattern.size() > 1 && pattern.front() == '*') {
			const auto suffix = pattern.substr(1);
			return claim.size() >= suffix.size() && claim.compare(claim.size() - suffix.size(), suffix.size(), suffix) == 0;
		}
		return claim == pattern;
	});
}

int tomes::Slots(const Rules& rules, const int number) {
	return rules.slots + std::max(0, number - 1) / std::max(1, rules.every);
}

int tomes::Number(const std::string& save) {
	const auto reader = ska::IniReader{ Trainer(save) };
	return reader.exists("Tome number") ? std::max(1, reader.get<int>("Tome number")) : 1;
}

std::vector<std::vector<std::string>> tomes::Played(const std::string& save) {
	const auto reader = ska::IniReader{ Trainer(save) };
	auto out = std::vector<std::vector<std::string>>{};
	for (const auto& tome : Split(Get(reader, "Tome played"), ';')) {
		out.push_back(Split(tome, ','));
	}
	return out;
}

bool tomes::Ask(const std::string& save, const std::vector<int>& bonded, const int baseline) {
	if (!fs::exists(Trainer(save)) || bonded.empty()) {
		return false;
	}
	auto reader = ska::IniReader{ Trainer(save) };
	auto list = std::vector<std::string>{};
	for (const auto index : bonded) {
		list.push_back(std::to_string(index));
	}
	reader.set("Tome turn", true);
	reader.set("Tome bonded", Joined(list, ","));
	reader.set("Tome baseline", std::max(0, baseline));
	reader.save(Trainer(save));
	return true;
}

bool tomes::Asked(const std::string& save) {
	if (!fs::exists(Trainer(save))) {
		return false;
	}
	const auto reader = ska::IniReader{ Trainer(save) };
	return reader.exists("Tome turn") && reader.get<bool>("Tome turn");
}

bool tomes::Turn(const std::string& save, const Next& next, std::string& error) {
	if (!Asked(save)) {
		return false;
	}
	const auto& rules = Current();
	const auto folder = fs::path{ SaveDirectory() + save };
	auto reader = ska::IniReader{ Trainer(save) };
	const auto number = Number(save);
	const auto page = folder / "Pages" / std::to_string(number);
	try {
		if (fs::exists(page)) {
			throw std::runtime_error{ "the page " + page.string() + " is there already" };
		}
		fs::create_directories(page);
		auto bonded = std::vector<int>{};
		for (const auto& index : Split(Get(reader, "Tome bonded"), ',')) {
			bonded.push_back(std::stoi(index));
		}
		const auto baseline = reader.exists("Tome baseline") ? reader.get<int>("Tome baseline") : 0;

		// The world stays in its page : its files, its PC, the trainer and the Carnet as they were
		for (const auto* name : { "World", "variables.ini", "switches.ini", "painted.txt", "storm.txt", "Chunks.txt", "tmpscripts.data", "Box" }) {
			Move(folder / name, page / name);
		}
		for (const auto* name : { "trainer.ini", "carnet.ini" }) {
			if (fs::exists(folder / name)) {
				fs::copy_file(folder / name, page / name);
			}
		}
		// The team : the bonded cross (first, in their order), the others go to the PC of the page
		const auto team = Numbered(folder / "Team");
		auto box = Numbered(page / "Box");
		auto free = box.empty() ? 0 : box.rbegin()->first + 1;
		fs::create_directories(page / "Box");
		auto crossing = std::vector<fs::path>{};
		for (const auto& [index, file] : team) {
			if (std::find(bonded.begin(), bonded.end(), index) == bonded.end()) {
				fs::rename(file, page / "Box" / (std::to_string(free++) + ".ini"));
			}
		}
		for (const auto index : bonded) {
			if (const auto found = team.find(index); found != team.end()) {
				const auto aside = folder / "Team" / (std::to_string(index) + ".crossing");
				fs::rename(found->second, aside);
				crossing.push_back(aside);
			}
		}
		for (auto k = std::size_t{ 0 }; k < crossing.size(); k++) {
			const auto file = folder / "Team" / (std::to_string(k) + ".ini");
			fs::rename(crossing[k], file);
			auto member = ska::IniReader{ file.string() };
			// (It crosses as a sketch of itself : repainted as the new world is)
			if (rules.sketch > 0) {
				member.set("Sketch left", rules.sketch);
				member.set("Sketch floor", std::max(0, baseline));
			}
			// (Its blessing is the world's gift : left behind, a mark of ink on it, "<tome>:<land>")
			if (member.exists("Blessing land") && !member.get<std::string>("Blessing land").empty()) {
				const auto before = member.exists("Marks lands") ? member.get<std::string>("Marks lands") : std::string{};
				member.set("Marks lands", before + (before.empty() ? "" : ",") + std::to_string(number) + ":" + member.get<std::string>("Blessing land"));
				member.set("Blessing land", std::string{});
				member.set("Blessing skill", std::string{});
			}
			member.save(file.string());
		}

		// A new world's variables : those of a new game
		for (const auto* name : { "variables.ini", "switches.ini" }) {
			if (const auto text = ska::Assets::read(std::string{ "./Data/Saves/new_game/" } + name)) {
				auto out = std::ofstream{ folder / name, std::ios::binary | std::ios::trunc };
				out << *text;
			}
		}

		// The Carnet : its species and the claims of the hero ; the start of the new world opened (Levels/start.miniska : its canvases)
		if (fs::exists(folder / "carnet.ini")) {
			auto carnet = ska::IniReader{ (folder / "carnet.ini").string() };
			auto kept = std::vector<std::string>{};
			for (const auto& claim : Split(Get(carnet, "Rewards list"), ';')) {
				if (Crosses(claim, rules.claims)) {
					kept.push_back(claim);
				}
			}
			kept.emplace_back("depart_ouvert");
			carnet.set("Rewards list", Joined(kept, ";"));
			carnet.save((folder / "carnet.ini").string());
		}

		// The bag : the items of the world stay in its page
		for (auto index = 0; reader.exists("Items " + std::to_string(index) + "_id"); index++) {
			const auto key = "Items " + std::to_string(index);
			if (std::find(rules.stays.begin(), rules.stays.end(), reader.get<int>(key + "_id")) != rules.stays.end()) {
				reader.set(key + "_amount", 0);
			}
		}

		// The new world : its seed, its packs, to generate ; the lands of the old one remembered, the pick favours the others
		auto played = Split(Get(reader, "Tome played"), ';');
		played.insert(played.begin(), Get(reader, "World packs"));
		played.resize(std::min(played.size(), static_cast<std::size_t>(std::max(1, rules.remember))));
		reader.set("Tome played", Joined(played, ";"));
		reader.set("Tome number", number + 1);
		reader.set("Tome turn", false);
		reader.set("Tome bonded", std::string{});
		reader.set("World generate", true);
		reader.set("World seed", static_cast<long long>(next.seed));
		reader.set("World packs", next.packs);
		reader.set("World lands", std::string{});
		reader.save(Trainer(save));

		// Its zones start from the team that enters it
		fs::create_directories(folder / "World");
		auto out = std::ofstream{ folder / "World" / BaselineFile, std::ios::trunc };
		out << "baseline=" << baseline << "\n";
		return true;
	} catch (const std::exception& e) {
		error = e.what();
		return false;
	}
}

int tomes::Baseline(const std::string& worldFolder) {
	const auto text = ska::Assets::read((fs::path{ worldFolder } / BaselineFile).generic_string());
	if (!text) {
		return 0;
	}
	auto in = std::istringstream{ *text };
	for (auto line = std::string{}; std::getline(in, line);) {
		if (line.rfind("baseline=", 0) == 0) {
			try {
				return std::max(0, std::stoi(line.substr(9)));
			} catch (const std::exception&) {
				return 0;
			}
		}
	}
	return 0;
}

int tomes::SketchLevel(const int level, const int left, const int floor, const int steps) {
	if (left <= 0 || steps <= 0 || level <= floor) {
		return level;
	}
	const auto done = std::max(0, steps - std::min(left, steps));
	return floor + (level - floor) * done / steps;
}

int tomes::SketchLevel(const std::string& teamFile, const int level) {
	if (!ska::Assets::exists(teamFile)) {
		return level;
	}
	const auto member = ska::IniReader{ teamFile };
	if (!member.exists("Sketch left")) {
		return level;
	}
	return SketchLevel(level, member.get<int>("Sketch left"), member.exists("Sketch floor") ? member.get<int>("Sketch floor") : 0, Current().sketch);
}
