#include <filesystem>
#include <vector>
#include <iterator>
#include "Game/__internalConfig/LoggerConfig.h"
#include "Game/Gameplay/Data/SavePaths.h"
#include "Team.h"
#include <fstream>
#include "Base/IO/Readers/IniReader.h"
#include "Base/IO/Files/FileUtils.h"
#include "../Fight/BattleRules.h"
#include <algorithm>

Team::Team(std::string saveName) :
	m_directory(SaveDirectory() + std::move(saveName) + "/Team/") {
}

Team Team::Box(const std::string& saveName) {
	auto box = Team{ saveName };
	box.m_directory = SaveDirectory() + saveName + "/Box/";
	box.m_max = BoxSize;
	return box;
}

std::string Team::read(int index) const {
	auto in = std::ifstream{ file(index), std::ios::binary };
	return std::string{ std::istreambuf_iterator<char>{ in }, std::istreambuf_iterator<char>{} };
}

void Team::write(int index, const std::string& content) const {
	// (Beside, then in its place : a game stopped meanwhile loses no Pokemon)
	ska::FileUtils::createDirectory(m_directory);
	const auto path = file(index);
	{
		auto out = std::ofstream{ path + ".new", std::ios::binary | std::ios::trunc };
		out << content;
	}
	auto error = std::error_code{};
	std::filesystem::rename(path + ".new", path, error);
}

bool Team::give(int index, Team& other) {
	const auto to = other.size();
	if (!member(index).has_value() || to >= other.m_max) {
		return false;
	}
	other.write(to, read(index));
	return other.member(to).has_value() && remove(index);
}

bool Team::exchange(int index, Team& other, int otherIndex) {
	if (!member(index).has_value() || !other.member(otherIndex).has_value()) {
		return false;
	}
	const auto mine = read(index);
	write(index, other.read(otherIndex));
	other.write(otherIndex, mine);
	return true;
}

bool Team::remove(int index) {
	const auto count = size();
	if (index < 0 || index >= count) {
		return false;
	}
	for (auto i = index; i + 1 < count; i++) {
		write(i, read(i + 1));
	}
	auto error = std::error_code{};
	return std::filesystem::remove(file(count - 1), error);
}

bool Team::spares(int index) const {
	for (auto i = 0; i < size(); i++) {
		const auto pokemon = member(i);
		if (i != index && pokemon.has_value() && pokemon->hp > 0) {
			return true;
		}
	}
	return false;
}

std::string Team::file(int index) const {
	return m_directory + std::to_string(index) + ".ini";
}

int Team::size() const {
	auto index = 0;
	while (index < m_max && std::ifstream{ file(index) }.good()) {
		index++;
	}
	return index;
}

std::optional<TeamMember> Team::member(int index) const {
	if (index < 0 || index >= m_max || !std::ifstream{ file(index) }.good()) {
		return {};
	}
	const auto reader = ska::IniReader{ file(index) };
	if (!reader.exists("Data id")) {
		return {};
	}
	auto member = TeamMember{};
	member.id = reader.get<int>("Data id");
	member.experience = reader.exists("Data experience") ? reader.get<int>("Data experience") : 0;
	member.hp = reader.exists("Stats hp") ? reader.get<int>("Stats hp") : 0;
	for (auto slot = 0; reader.exists("Skills " + std::to_string(slot)); slot++) {
		member.skills.push_back(reader.get<int>("Skills " + std::to_string(slot)));
	}
	return member;
}

void Team::setMember(int index, const TeamMember& member) {
	// A new member : its file does not exist yet (the reader of a missing file throws)
	auto reader = std::ifstream{ file(index) }.good() ? ska::IniReader{ file(index) } : ska::IniReader{};
	reader.set("Data id", member.id);
	reader.set("Data experience", member.experience);
	reader.set("Stats hp", member.hp < 0 ? 0 : member.hp);
	for (auto slot = std::size_t{ 0 }; slot < member.skills.size(); slot++) {
		reader.set("Skills " + std::to_string(slot), member.skills[slot]);
	}
	// (The slots it has not any more : they would come back as the skills of another species, or as one it knows already)
	for (auto slot = member.skills.size(); reader.exists("Skills " + std::to_string(slot)); slot++) {
		reader.set("Skills " + std::to_string(slot), -1);
	}
	reader.save(file(index));
}

std::optional<int> Team::add(const TeamMember& member) {
	const auto index = size();
	if (index >= m_max) {
		return {};
	}
	ska::FileUtils::createDirectory(m_directory);
	setMember(index, member);
	return index;
}

bool Team::move(int from, int to) {
	const auto count = size();
	if (from < 0 || to < 0 || from >= count || to >= count) {
		return false;
	}
	if (from == to) {
		return true;
	}
	// The files as they are (every field of a Pokemon goes with it)
	auto files = std::vector<std::string>{};
	for (auto index = 0; index < count; index++) {
		auto in = std::ifstream{ file(index), std::ios::binary };
		files.emplace_back(std::istreambuf_iterator<char>{ in }, std::istreambuf_iterator<char>{});
	}
	auto moved = std::move(files[static_cast<std::size_t>(from)]);
	files.erase(files.begin() + from);
	files.insert(files.begin() + to, std::move(moved));
	for (auto index = 0; index < count; index++) {
		auto out = std::ofstream{ file(index), std::ios::binary | std::ios::trunc };
		out << files[static_cast<std::size_t>(index)];
	}
	return true;
}

std::optional<int> Team::firstAble() const {
	for (auto index = 0; index < size(); index++) {
		const auto pokemon = member(index);
		if (pokemon.has_value() && pokemon->hp > 0) {
			return index;
		}
	}
	return {};
}

int HealTeamMember(const std::string& saveName, int index, int amount, BattleRules& rules) {
	return HealTeamMember(saveName, index, rules, [amount](int, int) { return amount; });
}

int HealTeamMember(const std::string& saveName, int index, BattleRules& rules, const std::function<int(int, int)>& amount) {
	auto team = Team{ saveName };
	auto pokemon = team.member(index);
	if (!pokemon.has_value()) {
		return 0;
	}
	const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(pokemon->id) + ".ini" };
	const auto needed = data.exists("Experience level_1_exp_needed") ? data.get<int>("Experience level_1_exp_needed") : 0;
	const auto baseHp = data.exists("BaseStats hp") ? data.get<int>("BaseStats hp") : 10;
	const auto maxHp = rules.maxHp(baseHp, rules.level(pokemon->experience, needed));
	const auto before = std::max(0, pokemon->hp);
	// Not hurt (hit points saved above the maximum by an old version are kept)
	if (before >= maxHp) {
		return 0;
	}
	const auto given = amount(before, maxHp);
	if (given <= 0) {
		return 0;
	}
	pokemon->hp = std::min(maxHp, before + given);
	team.setMember(index, *pokemon);
	return std::max(0, pokemon->hp - before);
}
