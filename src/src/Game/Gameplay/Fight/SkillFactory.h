#pragma once
#include "../World/WorldState.h"


class SkillDescriptor;

namespace ska {
	class IniReader;
}

class SkillsHolderComponent;

class SkillFactory {
public:
	static constexpr auto BasicAttack = "./Data/Skills/charge.ini";

	SkillFactory(WorldState& ws, unsigned int level);
	// Its skills : "moveset" (their indexes in its data : a chromis of the team), else those of its level
	void loadSkills(const ska::IniReader& reader, const ska::EntityId m_creatureId, SkillsHolderComponent& shc, const std::vector<int>* moveset = nullptr) const;
	~SkillFactory() = default;
	// A skill from its file (Data/Skills/<name>.ini), its range in pixels from the size of a block (an arena turned : Battle.arena)
	static void Load(SkillDescriptor& sd, const std::string& skillPath, unsigned int blockSize);

private:
	void createSkill(SkillDescriptor& sd, const std::string& skillPath) const;

	WorldState& m_worldState;
	unsigned int m_level;
};
