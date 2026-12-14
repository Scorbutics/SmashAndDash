#pragma once
#include <functional>
#include <optional>
#include <string>
#include <vector>

// A chromis of the team of the player, saved in Data/Saves/<save>/Team/<index>.ini
struct TeamMember {
	int id = 0;
	int experience = 0;
	// Hit points left
	int hp = 0;
	// Its moveset : the skills it knows (their index in its data, [Skills] of Data/Monsters/<id>.ini), saved once chosen
	// (empty : not saved yet, the skills of its level : Moveset)
	std::vector<int> skills;
};

class BattleRules;

// Gives hit points to a chromis of the team, up to its hit points at its level (battle rules) : the hit points given
int HealTeamMember(const std::string& saveName, int index, int amount, BattleRules& rules);
// The same, the hit points given asked for what it has and what it can have
int HealTeamMember(const std::string& saveName, int index, BattleRules& rules, const std::function<int(int hp, int maxHp)>& amount);

// The team of the player : the files of the save are the reference (up to 6 creature)
class Team {
public:
	static constexpr int MaxSize = 6;

	// The chromis kept in the PC of the healing centres (<save>/Box/), the same way
	static constexpr int BoxSize = 180;
	static Team Box(const std::string& saveName);

	explicit Team(std::string saveName);

	int size() const;
	std::optional<TeamMember> member(int index) const;
	void setMember(int index, const TeamMember& member);
	// Adds a chromis at the end of the team : its index, or nothing when the team is full
	std::optional<int> add(const TeamMember& member);
	// Moves the chromis at "from" to "to" (the others follow : 0 1 2 3, move(3, 1) : 0 3 1 2). False : out of the team
	bool move(int from, int to);
	// Its chromis goes at the end of the other one (every field with it). False : none there, no room
	bool give(int index, Team& other);
	// Its chromis takes the place of one of the other, and the reverse
	bool exchange(int index, Team& other, int otherIndex);
	// Gone for good, the next ones move up
	bool remove(int index);
	// Without this one, the team still has a chromis able to fight
	bool spares(int index) const;
	// First chromis able to fight (hit points left)
	std::optional<int> firstAble() const;
	// The file of a chromis (its other fields : the sketch of the Tomes, Tomes.h)
	std::string path(int index) const { return file(index); }

private:
	std::string file(int index) const;
	std::string read(int index) const;
	void write(int index, const std::string& content) const;
	std::string m_directory;
	int m_max = MaxSize;
};
