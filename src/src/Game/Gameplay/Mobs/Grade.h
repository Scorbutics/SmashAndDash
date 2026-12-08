#pragma once
#include <cstdlib>
#include <string>

// The grade of a wild chromis : ordinary, the leader of a pack, an alpha (rare, stronger), the champion of a zone (a mini
// boss in its lair), a boss (a landmark lair). The stronger the grade, the higher its level, its size and its stats, the
// richer its rewards (Data/Battle/encounters.miniska grade*, rewards.miniska). A wild chromis carries it after its
// attitude, a colon between them ("aggressive:alpha"), then its pack after an "@" ("passive:leader@1234", "passive@1234" :
// a member) : the scripts of its arrival and the records of its chunk keep them.
enum class Grade { Ordinary = 0, Leader = 1, Alpha = 2, Champion = 3, Boss = 4 };

inline const char* GradeName(Grade grade) {
	switch (grade) {
	case Grade::Leader: return "leader";
	case Grade::Alpha: return "alpha";
	case Grade::Champion: return "champion";
	case Grade::Boss: return "boss";
	default: return "ordinary";
	}
}

inline Grade GradeFromName(const std::string& name) {
	if (name == "leader") {
		return Grade::Leader;
	}
	if (name == "alpha") {
		return Grade::Alpha;
	}
	if (name == "champion") {
		return Grade::Champion;
	}
	if (name == "boss") {
		return Grade::Boss;
	}
	return Grade::Ordinary;
}

struct BearingParts {
	std::string attitude;
	Grade grade = Grade::Ordinary;
	// Its pack (0 : none)
	int pack = 0;
	// The lair it guards (Levels/lair.miniska : its name, the game variable set once it is beaten ; "" : none)
	std::string lair;
};

// "aggressive:alpha" : the attitude ("aggressive"), the grade (Alpha) ; no colon : ordinary ; "@1234" : its pack ; "#lair_<x>_<y>" : the lair it guards
inline BearingParts SplitBearing(const std::string& bearing) {
	auto parts = BearingParts{};
	auto rest = bearing;
	if (const auto hash = rest.find('#'); hash != std::string::npos) {
		parts.lair = rest.substr(hash + 1);
		rest = rest.substr(0, hash);
	}
	const auto at = rest.find('@');
	if (at != std::string::npos) {
		parts.pack = std::atoi(rest.c_str() + at + 1);
		rest = rest.substr(0, at);
	}
	const auto colon = rest.find(':');
	parts.attitude = colon == std::string::npos ? rest : rest.substr(0, colon);
	parts.grade = colon == std::string::npos ? Grade::Ordinary : GradeFromName(rest.substr(colon + 1));
	return parts;
}

inline std::string Bearing(const std::string& attitude, Grade grade, int pack = 0, const std::string& lair = {}) {
	auto out = grade == Grade::Ordinary ? attitude : attitude + ":" + GradeName(grade);
	out = pack != 0 ? out + "@" + std::to_string(pack) : out;
	return lair.empty() ? out : out + "#" + lair;
}
