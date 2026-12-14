#pragma once
#include <cstdint>
#include <string>
#include <vector>

// The Tomes (docs/future-steps.md, SCRIPTING.md "The Tomes") : a world finished (the ending of the Beyond) becomes a page of the Carnet, and
// the trainer goes on in a new world, its packs picked by its seed among those installed. What crosses the page (the hero) is the save's : the
// chromis bonded, the bag but the items that stay with their world, the Carnet's species and the claims of the hero ; what stays (the world)
// is moved into <save>/Pages/<number>/ : its World/, its variables, its painted world, its storms, its PC and the chromis not bonded, the
// bag and the Carnet as they were, its trainer.ini. Asked by a script (Save.turnPage : the request written in trainer.ini [Tome]), then
// the game starts again in the save (Restart.h) and the page is turned before anything is read (TurnIfAsked). The rules are data :
// Data/Tomes/tomes.ini.
namespace tomes {
	struct Rules {
		// The chromis that cross : "slots" in the first Tomes, one more every "every" Tomes
		int slots = 3;
		int every = 3;
		// The items that stay with their world (their ids)
		std::vector<int> stays;
		// The claims of the Carnet that cross (the hero's) : "name", "prefix*", "*suffix" ; the others are the world's
		std::vector<std::string> claims;
		// How many Tomes back a land pack played is remembered (the pick favours the others)
		int remember = 2;
		// A chromis that crosses comes as a sketch : repainted in "steps" (a share of a region painted each : Levels/painted.miniska)
		int sketch = 6;
	};

	// Data/Tomes/tomes.ini (through ska::Assets ; a value left out : the default above)
	Rules Read(const std::string& text);
	const Rules& Current();

	// A claim of the hero : one of the patterns of "claims"
	bool Crosses(const std::string& claim, const std::vector<std::string>& claims);
	// The chromis that may cross from the Tome "number" (1 the first)
	int Slots(const Rules& rules, int number);

	// The number of the Tome of a save (1 : its first world ; trainer.ini [Tome] number)
	int Number(const std::string& save);
	// The land packs of its last Tomes, the last one first (trainer.ini [Tome] played : "a,b;c,d", a Tome each)
	std::vector<std::vector<std::string>> Played(const std::string& save);

	// The page asked to be turned : the chromis of the team that cross (their indexes), the level the new world starts from (the median of
	// theirs : the zone curve's zero). Written in trainer.ini [Tome], turned when the save is played next (TurnIfAsked)
	bool Ask(const std::string& save, const std::vector<int>& bonded, int baseline);
	// The page turned if it was asked (before the packs of the world are laid, before anything of the save is read) : true when it was.
	// "seed" : the seed of the new world, "packs" : its [World] packs (picked by the caller : packs::Pick)
	struct Next {
		std::int64_t seed = 0;
		std::string packs;
		std::vector<std::string> landPacks;
	};
	bool Asked(const std::string& save);
	bool Turn(const std::string& save, const Next& next, std::string& error);

	// A sketch (a chromis that crossed, not yet repainted : its team file's [Sketch] left, floor) fights as at a lower level : from the
	// floor (the baseline of the world it crossed to) up to its own as it is repainted, never below the lower of the two
	int SketchLevel(int level, int left, int floor, int steps);
	// The sketch of the chromis of a team file (its level if it is none)
	int SketchLevel(const std::string& teamFile, int level);

	// The level a new world's zones start from (its folder's tome.txt, written by Turn ; 0 : the first world)
	int Baseline(const std::string& worldFolder);
	// (Its file in the folder of a world)
	constexpr auto BaselineFile = "tome.txt";
}
