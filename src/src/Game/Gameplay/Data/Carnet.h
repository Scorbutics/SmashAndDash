#pragma once
#include <map>
#include <set>
#include <string>
#include <vector>

// The Carnet of the trainer : a sketchbook of the chromis met, a page a species. Its stage grows : seen (on the screen : an
// ink sketch), fought (the notes : its types, where it lives), caught (in the team once : painted). Saved in the save as it
// changes (<save>/carnet.ini : [Species] <id>=<stage>, [Notes] <id>_zone, <id>_level, <id>_fought, <id>_caught ; [Rewards] list, taken).
// The pages and their rewards are the script Data/Carnet/carnet.miniska (started at each new stage : WorldState).
class Carnet {
public:
	enum class Stage { Unknown = 0, Seen = 1, Fought = 2, Caught = 3 };
	struct Entry {
		Stage stage = Stage::Unknown;
		// Where it was seen first : the level of the zone (0 : unknown)
		int zone = 0;
		// The highest level it was met at
		int level = 0;
		// Battles against it, creature of it caught
		int fought = 0;
		int caught = 0;
	};

	void load(const std::string& saveName);

	// It reaches the stage (or a later one stays) : true when the stage is new for it
	bool mark(int species, Stage stage, int zone = 0, int level = 0);
	// A battle against it (its notes), a chromis of it caught
	void fought(int species, int level);
	void caught(int species);

	Stage stage(int species) const;
	Entry entry(int species) const;
	// The species at that stage or a later one
	int count(Stage atLeast) const;
	std::vector<int> species() const;

	// A reward of the Carnet, taken once : true the first time. Saved with the Carnet, as the bag it goes in (not a game
	// variable, saved later with the game : quitting without saving would give it again)
	bool claim(const std::string& reward);
	// What was taken that begins so, without its beginning
	const std::string& saveName() const { return m_saveName; }
	std::vector<std::string> claims(const std::string& prefix) const;
	bool claimed(const std::string& reward) const { return m_claimed.count(reward) != 0; }

private:
	void save() const;

	std::string m_saveName;
	std::map<int, Entry> m_entries;
	std::set<std::string> m_claimed;
};
