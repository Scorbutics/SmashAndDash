#include "Game/__internalConfig/LoggerConfig.h"
#include "Game/Gameplay/Data/SavePaths.h"
#include "Carnet.h"
#include <algorithm>
#include <sstream>
#include "Base/IO/Readers/IniReader.h"
#include "Base/IO/Assets.h"
#include "SaveRenames.h"
#include "LandNames.h"
#include "Game/Gameplay/World/Borders/Lands.h"

void Carnet::load(const std::string& saveName) {
	m_saveName = saveName;
	m_entries.clear();
	m_claimed.clear();
	// (A new save, a save from before the Carnet : none yet)
	auto reader = ska::IniReader{};
	if (!reader.load(SaveDirectory() + saveName + "/carnet.ini")) {
		return;
	}
	// (The species of the packs played : Data/Monsters/<id>.ini ; the others stay in the file, Carnet::save writes over it)
	for (const auto& file : ska::Assets::list("./Data/Monsters")) {
		const auto name = file.substr(file.find_last_of('/') + 1);
		if (name.size() < 5 || name.compare(name.size() - 4, 4, ".ini") != 0 || name.find_first_not_of("0123456789") != name.size() - 4) {
			continue;
		}
		const auto id = std::stoi(name.substr(0, name.size() - 4));
		const auto key = std::to_string(id);
		if (!reader.exists("Species " + key)) {
			continue;
		}
		auto entry = Entry{};
		entry.stage = static_cast<Stage>(std::clamp(reader.get<int>("Species " + key), 0, 3));
		const auto note = [&reader, &key](const std::string& name) { return reader.exists("Notes " + key + "_" + name) ? reader.get<int>("Notes " + key + "_" + name) : 0; };
		entry.zone = note("zone");
		entry.level = note("level");
		entry.fought = note("fought");
		entry.caught = note("caught");
		m_entries[id] = entry;
	}
	// (A Carnet from before the keys of the lands : its claims named by the numbers of the lands, Gameplay/Data/LandNames.h)
	const auto numbered = !reader.exists("Lands keys");
	const auto keys = borders::SaveKeys();
	if (reader.exists("Rewards list")) {
		auto list = std::istringstream{ reader.get<std::string>("Rewards list") };
		for (auto reward = std::string{}; std::getline(list, reward, ';');) {
			const auto renamed = saverenames::Claim(reward);
			m_claimed.insert(numbered ? landnames::Old(renamed, true, keys) : renamed);
		}
	}
}

void Carnet::save() const {
	if (m_saveName.empty()) {
		return;
	}
	const auto path = SaveDirectory() + m_saveName + "/carnet.ini";
	auto reader = ska::IniReader{};
	reader.load(path);
	for (const auto& [id, entry] : m_entries) {
		const auto key = std::to_string(id);
		reader.set("Species " + key, static_cast<int>(entry.stage));
		reader.set("Notes " + key + "_zone", entry.zone);
		reader.set("Notes " + key + "_level", entry.level);
		reader.set("Notes " + key + "_fought", entry.fought);
		reader.set("Notes " + key + "_caught", entry.caught);
	}
	if (!m_claimed.empty()) {
		auto list = std::string{};
		for (const auto& reward : m_claimed) {
			list += (list.empty() ? "" : ";") + reward;
		}
		reader.set("Rewards list", list);
	}
	reader.set("Lands keys", landnames::Join(borders::SaveKeys()));
	reader.save(path);
}

std::vector<std::string> Carnet::claims(const std::string& prefix) const {
	auto result = std::vector<std::string>{};
	for (auto it = m_claimed.lower_bound(prefix); it != m_claimed.end() && it->compare(0, prefix.size(), prefix) == 0; ++it) {
		result.push_back(it->substr(prefix.size()));
	}
	return result;
}

bool Carnet::claim(const std::string& reward) {
	if (!m_claimed.insert(reward).second) {
		return false;
	}
	save();
	return true;
}

bool Carnet::mark(const int species, const Stage stage, const int zone, const int level) {
	if (species <= 0 || stage == Stage::Unknown) {
		return false;
	}
	auto& entry = m_entries[species];
	const auto changed = static_cast<int>(stage) > static_cast<int>(entry.stage);
	auto noted = false;
	if (entry.zone == 0 && zone > 0) {
		entry.zone = zone;
		noted = true;
	}
	if (level > entry.level) {
		entry.level = level;
		noted = true;
	}
	if (changed) {
		entry.stage = stage;
		SLOG(ska::LogLevel::Info) << "Carnet : the species " << species << " is " << (stage == Stage::Seen ? "seen" : stage == Stage::Fought ? "fought" : "caught");
	}
	if (changed || noted) {
		save();
	}
	return changed;
}

void Carnet::fought(const int species, const int level) {
	if (species <= 0) {
		return;
	}
	auto& entry = m_entries[species];
	entry.fought++;
	entry.level = std::max(entry.level, level);
	save();
}

void Carnet::caught(const int species) {
	if (species <= 0) {
		return;
	}
	m_entries[species].caught++;
	save();
}

Carnet::Stage Carnet::stage(const int species) const {
	const auto found = m_entries.find(species);
	return found == m_entries.end() ? Stage::Unknown : found->second.stage;
}

Carnet::Entry Carnet::entry(const int species) const {
	const auto found = m_entries.find(species);
	return found == m_entries.end() ? Entry{} : found->second;
}

int Carnet::count(const Stage atLeast) const {
	return static_cast<int>(std::count_if(m_entries.begin(), m_entries.end(), [atLeast](const auto& e) { return static_cast<int>(e.second.stage) >= static_cast<int>(atLeast); }));
}

std::vector<int> Carnet::species() const {
	auto result = std::vector<int>{};
	for (const auto& [id, entry] : m_entries) {
		if (entry.stage != Stage::Unknown) {
			result.push_back(id);
		}
	}
	return result;
}
