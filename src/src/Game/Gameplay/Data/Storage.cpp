#include "Game/__internalConfig/LoggerConfig.h"
#include <algorithm>
#include "Base/IO/Readers/IniReader.h"
#include "Storage.h"
#include "../Fight/BattleRules.h"
#include "../Fight/Moveset.h"
#include "../World/WorldState.h"

TeamSheet LoadTeamSheet(WorldState& worldState, const Team& team, const int index) {
	auto& rules = worldState.getBattleRules();
	const auto creature = team.member(index);
	if (!creature.has_value()) {
		return TeamSheet{};
	}
	const auto moves = creature->skills;
	const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(creature->id) + ".ini" };
	auto member = TeamSheet{};
	member.index = index;
	member.id = creature->id;
	member.name = data.exists("Description name") ? data.get<std::string>("Description name") : "?";
	member.type1 = data.exists("Description type1") ? data.get<std::string>("Description type1") : "";
	member.type2 = data.exists("Description type2") ? data.get<std::string>("Description type2") : "";
	const auto needed = data.exists("Experience level_1_exp_needed") ? data.get<int>("Experience level_1_exp_needed") : 0;
	member.level = rules.level(creature->experience, needed);
	member.maxHp = std::max(1, rules.maxHp(data.exists("BaseStats hp") ? data.get<int>("BaseStats hp") : 10, member.level));
	member.hp = std::clamp(creature->hp, 0, member.maxHp);
	const auto start = rules.levelExperience(member.level, needed);
	const auto next = rules.levelExperience(member.level + 1, needed);
	member.experience = next > start ? std::clamp(static_cast<float>(creature->experience - start) / static_cast<float>(next - start), 0.F, 1.F) : 0.F;
	const auto learnable = LearnableSkills(data);
	for (const auto skill : moves) {
		const auto found = std::find_if(learnable.begin(), learnable.end(), [skill](const LearnableSkill& s) { return s.index == skill; });
		if (found == learnable.end()) {
			continue;
		}
		member.skills.push_back(found->name);
		auto reader = ska::IniReader{};
		member.skillTypes.push_back(reader.load(found->file) && reader.exists("Description type") ? reader.get<std::string>("Description type") : "");
	}
	return member;
}

bool Storage::deposit(int teamIndex) {
	return m_team.spares(teamIndex) && m_team.give(teamIndex, m_box);
}

bool Storage::withdraw(int boxIndex) {
	return m_box.give(boxIndex, m_team);
}

bool Storage::canExchange(int teamIndex, int boxIndex) const {
	const auto in = m_box.member(boxIndex);
	return in.has_value() && (in->hp > 0 || m_team.spares(teamIndex));
}

bool Storage::exchange(int teamIndex, int boxIndex) {
	return canExchange(teamIndex, boxIndex) && m_team.exchange(teamIndex, m_box, boxIndex);
}

bool Storage::release(bool fromBox, int index) {
	return fromBox ? m_box.remove(index) : m_team.spares(index) && m_team.remove(index);
}
