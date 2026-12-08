#pragma once
#include "BattleStage.h"
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "Runtime/Value/NodeValue.h"

namespace ska {
	namespace scripting {
		class ScriptVM;
	}
}

// The battle rules and the AI of the wild chromis are scripts (Data/Battle) : the battle (C++) asks them for values.
// When a script fails (or is missing), the error is logged once and a default value is used : the battle goes on. A default is
// not the rule (the rules are in the scripts only : never copy one here) : a plain value that lets the battle end and gives
// nothing (no damage added, no status, no experience, no capture). The game checks fail when one is used (tools/sadlib.py).
class BattleRules {
public:
	explicit BattleRules(ska::scripting::ScriptVM& vm, std::string rulesFile = "./Data/Battle/rules.miniska", std::string aiFile = "./Data/Battle/ai.miniska",
		std::string statusFile = "./Data/Battle/status.miniska", std::string stagesFile = "./Data/Battle/stages.miniska",
		std::string encountersFile = "./Data/Battle/encounters.miniska", std::string skillsFile = "./Data/Battle/skills.miniska",
		std::string rewardsFile = "./Data/Battle/rewards.miniska", std::string linesFile = "./Data/Battle/lines.miniska",
		std::string bondFile = "./Data/Battle/bond.miniska", std::string clashFile = "./Data/Battle/clash.miniska",
		std::string dashFile = "./Data/Battle/dash.miniska", std::string textsFile = "./Data/Battle/texts.miniska", std::string itemsFile = "./Data/Items/items.miniska");

	// Statistic of a chromis at a level, from its base statistic ([BaseStats] of Data/Monsters/<id>.ini)
	int stat(int base, int level);
	int maxHp(int baseHp, int level);
	// Level of a chromis from its experience ("experienceNeeded" : [Experience] level_1_exp_needed)
	int level(int experience, int experienceNeeded);
	// The experience a chromis has when it reaches a level (the start of the level : its progress bar)
	int levelExperience(int level, int experienceNeeded);
	// Experience won by defeating a chromis ("dropped" : [Experience] level_1_exp_dropped of the defeated creature, "level" : its level)
	// Experience won against a chromis of "level" by a chromis of the level "own"
	int experience(int dropped, int level, int own);
	// The level of a wild chromis on the map (Data/Battle/encounters.miniska) : "level" the one of the data of its biome,
	// "distance" in blocks from the village where the game starts (the farther, the stronger), "roll" 0 .. 99
	int wildLevel(int level, int distance, int roll);
	// The levels more of a land, "done" the masterpieces done elsewhere (Data/Battle/encounters.miniska harder)
	int harder(int done);
	// Damage of a skill hitting a chromis : "effectiveness" of its type (percents), "stab" : a type of the attacker
	int damage(int power, int attack, int defense, int level, int effectiveness, bool stab);
	// Damage of a hit given by a wild chromis (the player has one chromis against them : softer), from its damage
	int wildDamage(int damage);
	// The power of a skill by the moment (percents, rules.miniska powerPercent : [Effects] boost, chain) : "condition" the boost
	// ("hurt", "target_hurt", "fleeing", "holding", "speed") or "chain", its values
	int powerPercent(const std::string& condition, int a, int b);
	// A damage by a quantity (rules.miniska damageBy : [Effects] damage_by "level", "endeavor"), a K.O. at once (knocksOut : "ohko"), a hit sent
	// back by a stance (riposte), the force stocked (stockpileMost) and what it heals swallowed (swallowPercent)
	int damageBy(const std::string& kind, int level, int hp, int targetHp);
	bool knocksOut(int level, int targetLevel, const std::string& grade, int roll);
	int riposte(int damage);
	int stockpileMost();
	int swallowPercent(int stocked);
	// What heals ([Effects] heal_by : by the season, percents ; root : rootHeal, the hit points a second), and whether a skill that heals
	// or cures is worth using (healWorth : its hit points, a status, whether it sleeps after)
	int healBy(const std::string& kind, int season);
	int rootHeal(int maxHp);
	bool healWorth(int hp, int maxHp, bool status, bool rest, bool heals);
	// Chance (percents, 1 .. 100) to capture a wild chromis with a capture item : its capture rate, hit points, status
	// ("none", "poison"...). The battle rolls the dice
	int captureChance(int rate, int hp, int maxHp, const std::string& status);
	// Effectiveness of a skill of a type on a chromis of two types (percents : 0, 25, 50, 100, 200, 400)
	int effectiveness(const std::string& skillType, const std::string& type1, const std::string& type2);
	// The difficulty of the AI of the battle (Data/Battle/ai.miniska : 0 easy, the wild chromis ; 1 normal ; 2 hard, a trainer
	// that is a challenge) : the wild battles are easy, a script sets it before a battle (Battle.difficulty), back to easy
	// at the end of the battle
	static constexpr int Easy = 0;
	static constexpr int Hard = 2;
	void setDifficulty(int difficulty) { m_difficulty = difficulty < Easy ? Easy : (difficulty > Hard ? Hard : difficulty); }
	int difficulty() const { return m_difficulty; }
	// How long the AI waits between two decisions (milliseconds)
	unsigned int pause();
	// A chromis played by the AI dodges the attack coming ("startupLeft" : milliseconds before it goes)
	bool dodge(int monster, int startupLeft, int hp, int maxHp);
	// Skill used by a wild chromis (its index), -1 for none. "ready" : the skills it can use now
	int decide(int monster, int distanceBlocks, int hp, int maxHp, const std::vector<bool>& ready);
	// Movement of a chromis played by the AI : 0 holds, 1 approaches, 2 retreats, 3 and 4 sidestep (left, right).
	// "distance" to its opponent and "reach" of its longest ready skill (0 : none ready), in pixels
	int move(int monster, int distance, int reach, int hp, int maxHp);

	// Statuses (Data/Battle/status.miniska ; the names : "none", "poison", "burn", "paralysis", "sleep", "leech",
	// "freeze", "confusion", "bind", "flinch"). The dice are rolled by the battle : "roll" 0 .. 99
	bool statusLands(const std::string& status, int chance, int roll, const std::string& current);
	unsigned int statusDuration(const std::string& status, unsigned int effect);
	unsigned int statusStun(const std::string& status);
	// After a status, how long it cannot have it again (ex : a flinch, not chained)
	unsigned int statusImmunity(const std::string& status);
	unsigned int statusTickPeriod(const std::string& status);
	// ("sourceMaxHp" : the hit points of the one that gave it)
	int statusTickDamage(const std::string& status, int maxHp, int sourceMaxHp);
	bool statusLeech(const std::string& status);
	int statusSpeedPercent(const std::string& status);
	int statusFailOdds(const std::string& status);
	// A skill failed by its status hurts the chromis : its hit points lost (confused : it hits itself)
	int statusFailHurts(const std::string& status, int maxHp);
	int statusAttackPercent(const std::string& status, bool special);
	bool statusWakes(const std::string& status, int damage);
	// Sand in its eyes ([Effects] blind, status.miniska) : the degrees its attack turns, a blow of its own misses ("roll" 0 .. 99)
	int blindAim(int roll);
	bool blindMisses(int roll);

	// The changes of the statistics (Data/Battle/stages.miniska) : the stage after a change, how long it lasts, its factor
	int stage(int current, int change);
	unsigned int stageDuration(unsigned int effect);
	float stageMultiplier(int stage);
	// Its evasion at that stage : a hit on it misses ? (roll : 0 .. 99)
	bool evades(int stage, int roll);
	// The short name of a statistic (FighterStat : "ATQ"...), asked once by the interface
	std::string statShort(int stat);

	// The encounters (Data/Battle/encounters.miniska) : the attitude of a wild chromis on the map ("aggressive" : it
	// charges the player in sight, "fearful" : it runs away, "passive" : it wanders ; "teamLevel" : the level of the first
	// Chromis of the team able to fight, "roll" 0 .. 99), the size of the dice of a group, the companions
	// ("place" : where it appears, WorldState::Place : 0 the valley, 1 a land, 2 the Beyond, 3 a Blank island)
	std::string attitude(int monster, int level, int teamLevel, int roll, int place = 1);
	// How it arrives on the map : "fly", "hideout" (Data/Battle/arrivals.miniska places it) or "walk"
	std::string arrival(int monster);
	// How often a species is met (1000 : the most common), from its capture rate
	int commonness(int captureRate);
	// The weight of a species in a place, where it comes from by its types (Data/Battle/encounters.miniska)
	int habitat(int biome, const std::string& type1, const std::string& type2, int rate, int from, int level, bool shore);
	int castSize(int level, bool water);
	std::string arrivalOfType(const std::string& type1, const std::string& type2, bool sea);
	// The species a season (Map.season, -1 none) brings in its place, sometimes
	int seasonal(int monster, int season, int roll);
	// The name of a zone from its level (shown when the player comes into a zone of another name)
	std::string zoneName(int level);
	// The grades (Mobs/Grade.h, Data/Battle/encounters.miniska) : the grade of a wild chromis appearing alone ("roll" 0 ..
	// 999), the levels a grade adds, its size and its stats (percent) ; the experience it gives (percent,
	// rewards.miniska)
	std::string grade(int monster, int level, int roll, int place = 1);
	int gradeLevel(const std::string& grade);
	int gradeScale(const std::string& grade);
	int gradeStats(const std::string& grade);
	int gradeExperience(const std::string& grade);
	// 1 time in "groupOdds" a hidden group joins the battle (0 : never)
	int groupOdds();
	// The margin around a village where no wild chromis appears nor walks (blocks)
	int villageMargin();
	static constexpr int VillageMargin = 4;
	// The player can flee this battle : in a dungeon, against a trainer ("asked" : what its script allows)
	bool canFlee(bool dungeon, bool trainer, bool asked);
	// A pack : how many of them (0 : alone) ; "zone" the level of the zone, the rolls 0 .. 99
	// A pack : its size (0 : alone) ; "teamLevel" : the zone above the team, more often
	int pack(int monster, int zone, int teamLevel, int roll, int roll2);
	// How far an aggressive wild chromis sees the player (blocks), "gap" : its level minus the team's
	int sight(int gap, int place = 1);
	// Running is loud : how much farther (percents) a running trainer is seen, its team "gap" levels below the zone (encounters heard)
	int heard(int gap);
	// How long the player stays out of the arena to flee (ms), "gap" : the level of the wild chromis minus its chromis's
	unsigned int fleeTime(int gap);
	int groupSize();
	int levelSpread();
	int companionLevel(int level, int offset);
	// The skills a chromis knows (Data/Battle/skills.miniska) : the indexes of its skills in its data ("levels" : the level
	// each is learned at), "slots" at most
	std::vector<int> knownSkills(const std::vector<int>& levels, int level, int slots);

	// The rewards of a battle (Data/Battle/rewards.miniska) : the experience won by a chromis of the player (its level "own"),
	// for the wild chromis K.O. ("dropped" : the experience of their data, their "levels", "shares" : how many chromis of the
	// player share each, 0 : not this one)
	int rewardExperience(const std::vector<int>& dropped, const std::vector<int>& levels, const std::vector<int>& shares, int own, bool won, bool fled);
	// The coins a hit of Jackpot scatters (the level of the chromis of the player) ; the item Implore takes from a wild chromis of
	// a grade (an item of Data/Items, -1 : nothing ; "roll" 0 .. 99)
	int scatteredCoins(int level);
	int snatch(const std::string& grade, int roll);

	// The lines of the trainer during a battle (Data/Battle/lines.miniska) : what it says when "event" happens ("" :
	// nothing ; "roll" 0 .. 99, "pick" 0 .. 999), and how long after its last line it can say it (milliseconds)
	std::string line(const std::string& event, const std::string& creature, const std::string& detail, int roll, int pick);
	unsigned int linePause(const std::string& event);
	// The bond between the trainer and its chromis (Data/Battle/bond.miniska) : how much an event fills its gauge (0 .. 100),
	// the damage of the skill unleashed (percents), more for a perfect timing
	int bondGain(const std::string& event);
	int bondPower(bool perfect);
	// How long a call waits (ms) ; a chromis played by the AI, stunned and low, holds on rather than strikes
	unsigned int bondCallTime();
	bool bondHolds(bool stunned, int health);
	// The turns (Data/Battle/clash.miniska, their script : turn.miniska) : heavy attacks that meet make a clash ? (by the
	// grade of the opponent), a chromis of the game answers a heavy one with its own ? ; the share of its hit points at which
	// a strong one has its clash ; an attack through a dodge "age" ms after it started makes an opening, the least time
	// between two (battle ms)
	bool clashCollides(const std::string& grade);
	bool clashAnswers(const std::string& grade, int roll);
	int clashTurning(const std::string& grade);
	bool opening(int age);
	unsigned int turnCooldown();
	// After a close skill (its cooldown), how long the other close ones wait
	unsigned int closeWait(unsigned int cooldown);
	// The dash skills (Data/Battle/dash.miniska), for the dashes the keys do not aim : the angle of a dash to place itself
	// (degrees from the opponent), when the AI asks for the next one (milliseconds, within the window)
	int dashAngle(int roll);
	unsigned int dashDelay(int roll, unsigned int window);

	// The words of the battles (Data/Battle/texts.miniska ; "" : nothing is written) : over a fighter (an event, a status given,
	// a statistic changed), the messages of the effects, the banners, the verdict of the bond
	std::string mark(const std::string& event, int value = 0);
	std::string statusMark(const std::string& status);
	std::string statMark(int stat, bool up);
	std::string statChangeMessage(const std::string& name, int stat, int change, bool changed);
	std::string statusMessage(const std::string& name, const std::string& status);
	std::string flinchMessage(const std::string& name);
	std::string guardMessage(const std::string& name);
	std::string banner(const std::string& event);
	std::string bondVerdict(bool perfect);
	// The words drawn at each frame (asked once, kept until forget) : a grade after a name, the level of a health panel, a
	// Chromis to switch to, the screen of a clash, a banner
	const std::string& gradeName(const std::string& grade);
	const std::string& panelLevel(int level, bool captured, bool knockedOut);
	const std::string& choiceName(const std::string& name, int hp);
	const std::string& clashWord(const std::string& event, int value = 0);
	const std::string& keptBanner(const std::string& event);

	// A hit that hurts (rules.miniska : "strength" its damage, 12 at most) : the stun, the push back ; one that only touches ;
	// the walk of a chromis in a battle (kept)
	unsigned int hitStun(int strength);
	int knockback(int push, int strength);
	unsigned int touchStun();
	int touchPush();
	int walkSpeed(int speed);
	// The wild chromis on the map (encounters.miniska) : what a storm brings often, the species of the storms only (kept), a
	// bait, the walk to or from the trainer and the sight of a fearful one (asked ahead : WorldState::react)
	bool stormBrings(int roll);
	int stormSpecies(int level, int pick);
	bool stormOnly(int species);
	// A species of a home (behind a lock) : 10 times rarer away from it, its weight in the open land (encounters.miniska away)
	int away(int species, int weight);
	bool baited(int roll);
	int baitWeight(int rate, int weight);
	unsigned int reactStep(const std::string& attitude, bool runs);
	int flightSight();
	// The radius the brush of the trainer paints (Data/World/brush.miniska ; kept)
	int brushRadius(int place, bool big, bool first, bool weak);
	// What is kept of the rules asked often is asked again (a battle starts : a script read again is seen)
	void forget();

	// The items (Data/Items/items.miniska) : what one is ("heal", "capture", "" : neither ; kept, asked each frame in a battle),
	// the hit points it gives, the chance of a vessel (percents of a capture item)
	const std::string& itemKind(int item);
	int itemHeal(int item, int hp, int maxHp);
	int itemCapture(int item, const std::string& type1, const std::string& type2);
	// What a vessel made for a species adds (percents)
	int itemMaster(int item, int monster);
	// How long it kneels before it is K.O. (ms, 0 : it does not)
	int kneel(int monster, const std::string& grade);

	// The test players (Data/Battle/players.miniska : they measure the battles, SAD_BATTLE_PLAYER) : does it dodge, the skill
	// it uses (-1 : none), how it moves
	bool testDodges(const std::string& player, int shown, int left, int reaction);
	int testAttacks(const std::string& player, const std::vector<bool>& ready, const std::vector<int>& powers, const std::vector<int>& startups, int window, int idle, bool resting, bool baiting);
	int testMoves(const std::string& player, int distance, int reach, int window, int idle, bool around, const std::string& habit, bool resting);

	// The habits of the wild chromis (clash.miniska habit ; Data/Battle/habits.miniska : followed, the next decision after an
	// attack, the breath, a setup now, a dodge : 1 yes, 0 no, -1 as usual)
	std::string habit(int attack, int defense, int setups);
	bool habitFollows(const std::string& grade, int roll);
	unsigned int habitQuick(const std::string& habit, int inRow);
	unsigned int habitRest(const std::string& habit, int inRow);
	bool habitSetsUp(const std::string& habit, int distance, int since);
	int habitDodges(const std::string& habit, bool hurt, int since);

	// What reading pays (Data/Battle/reading.miniska)
	ReadingRules readingRules();

	// Switching (Data/Battle/switch.miniska)
	SwitchRules switchRules();

	// The dodge and the souffle (Data/Battle/dodge.miniska)
	DodgeRules dodgeRules();

	static constexpr auto DefaultRulesFile = "./Data/Battle/rules.miniska";

private:
	void report(const std::string& file, const std::string& function, const char* error);
	// A script asked, "fallback" (told once) when it cannot be
	template <class Returned>
	Returned ask(const std::string& file, const std::string& function, std::vector<ska::NodeValue> arguments, Returned fallback);
	ska::Integer call(const std::string& file, const std::string& function, std::vector<ska::NodeValue> arguments, ska::Integer fallback);
	std::string callString(const std::string& file, const std::string& function, std::vector<ska::NodeValue> arguments, std::string fallback);
	bool callBool(const std::string& file, const std::string& function, std::vector<ska::NodeValue> arguments, bool fallback);

	ska::scripting::ScriptVM& m_vm;
	std::string m_rulesFile;
	std::string m_aiFile;
	std::string m_statusFile;
	std::string m_stagesFile;
	std::string m_encountersFile;
	std::string m_skillsFile;
	std::string m_rewardsFile;
	std::string m_linesFile;
	std::string m_bondFile;
	std::string m_clashFile;
	std::string m_dashFile;
	std::string m_textsFile;
	std::string m_itemsFile;
	std::unordered_map<int, std::string> m_itemKinds;
	const std::string& word(const std::string& key, const std::string& function, std::vector<ska::NodeValue> arguments);
	ska::Integer kept(const std::string& key, const std::string& file, const std::string& function, std::vector<ska::NodeValue> arguments, ska::Integer fallback);
	std::unordered_map<std::string, std::string> m_words;
	std::unordered_map<std::string, ska::Integer> m_values;
	std::unordered_set<std::string> m_reported;
	int m_difficulty = Easy;
};
