#pragma once
#include <string>
#include <vector>
#include "Team.h"

class WorldState;

// A chromis of the team or of the PC, as a screen shows it
struct TeamSheet {
	int index = 0;
	int id = 0;
	std::string name;
	int level = 1;
	int hp = 0;
	int maxHp = 1;
	float experience = 0.F;
	std::string type1;
	std::string type2;
	std::vector<std::string> skills;
	std::vector<std::string> skillTypes;
};
// (The battle rules : between two steps of the scripts)
TeamSheet LoadTeamSheet(WorldState& worldState, const Team& team, int index);

// The PC : the team and the chromis kept out of it, whoever asks (the scripts, the menu). Nothing here leaves the team without
// a chromis able to fight : false, nothing is done
class Storage {
public:
	explicit Storage(const std::string& saveName) : m_team(saveName), m_box(Team::Box(saveName)) {}

	const Team& team() const { return m_team; }
	const Team& box() const { return m_box; }
	bool deposit(int teamIndex);
	bool withdraw(int boxIndex);
	// Exchanging them leaves the team able to fight
	bool canExchange(int teamIndex, int boxIndex) const;
	bool exchange(int teamIndex, int boxIndex);
	bool release(bool fromBox, int index);

private:
	Team m_team;
	Team m_box;
};
