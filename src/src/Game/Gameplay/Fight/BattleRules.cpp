#include "Game/__internalConfig/LoggerConfig.h"
#include "BattleRules.h"
#include <algorithm>
#include "Scripting/ScriptVM.h"
#include "Scripting/Values.h"

using ska::scripting::List;
using ska::scripting::Value;

namespace {
	constexpr auto BrushFile = "./Data/World/brush.miniska";
	constexpr auto TestPlayersFile = "./Data/Battle/players.miniska";
	constexpr auto HabitsFile = "./Data/Battle/habits.miniska";
}

BattleRules::BattleRules(ska::scripting::ScriptVM& vm, std::string rulesFile, std::string aiFile, std::string statusFile, std::string stagesFile, std::string encountersFile, std::string skillsFile, std::string rewardsFile, std::string linesFile, std::string bondFile, std::string clashFile, std::string dashFile, std::string textsFile, std::string itemsFile) :
	m_vm(vm),
	m_rulesFile(std::move(rulesFile)),
	m_aiFile(std::move(aiFile)),
	m_statusFile(std::move(statusFile)),
	m_stagesFile(std::move(stagesFile)),
	m_encountersFile(std::move(encountersFile)),
	m_skillsFile(std::move(skillsFile)),
	m_rewardsFile(std::move(rewardsFile)),
	m_linesFile(std::move(linesFile)),
	m_bondFile(std::move(bondFile)),
	m_clashFile(std::move(clashFile)),
	m_dashFile(std::move(dashFile)),
	m_textsFile(std::move(textsFile)),
	m_itemsFile(std::move(itemsFile)) {
}

void BattleRules::report(const std::string& file, const std::string& function, const char* error) {
	if (m_reported.insert(file + function).second) {
		// (The game checks look for these words : tools/sadlib.py)
		SLOG_STATIC(ska::LogLevel::Error, BattleRules) << "Battle rule \"" << function << "\" (" << file << ") : " << error << " : a default value is used";
	}
}

template <class Returned>
Returned BattleRules::ask(const std::string& file, const std::string& function, std::vector<ska::NodeValue> arguments, Returned fallback) {
	return m_vm.callOr<Returned>(file, function, std::move(arguments), std::move(fallback), [&](const char* error) { report(file, function, error); });
}

ska::Integer BattleRules::call(const std::string& file, const std::string& function, std::vector<ska::NodeValue> arguments, ska::Integer fallback) {
	return ask<ska::Integer>(file, function, std::move(arguments), fallback);
}

std::string BattleRules::callString(const std::string& file, const std::string& function, std::vector<ska::NodeValue> arguments, std::string fallback) {
	return ask<std::string>(file, function, std::move(arguments), std::move(fallback));
}

bool BattleRules::callBool(const std::string& file, const std::string& function, std::vector<ska::NodeValue> arguments, bool fallback) {
	return ask<bool>(file, function, std::move(arguments), fallback);
}

int BattleRules::stat(int base, int level) {
	return static_cast<int>(call(m_rulesFile, "stat", { Value(base), Value(level) }, std::max(1, base)));
}

int BattleRules::maxHp(int baseHp, int level) {
	return std::max(1, static_cast<int>(call(m_rulesFile, "maxHp", { Value(baseHp), Value(level) }, baseHp + level)));
}

int BattleRules::level(int experience, int experienceNeeded) {
	return std::max(1, static_cast<int>(call(m_rulesFile, "level", { Value(experience), Value(experienceNeeded) }, 1)));
}

int BattleRules::levelExperience(int level, int experienceNeeded) {
	return std::max(0, static_cast<int>(call(m_rulesFile, "levelExperience", { Value(level), Value(experienceNeeded) }, 0)));
}

int BattleRules::experience(int dropped, int level, int own) {
	return std::max(0, static_cast<int>(call(m_rulesFile, "experience", { Value(dropped), Value(level), Value(own) }, 0)));
}

int BattleRules::wildLevel(int level, int distance, int roll) {
	return std::clamp(static_cast<int>(call(m_encountersFile, "wildLevel", { Value(level), Value(distance),
		Value(roll) }, level)), 1, 100);
}

int BattleRules::harder(int done) {
	return std::clamp(static_cast<int>(call(m_encountersFile, "harder", { Value(done) }, 0)), 0, 50);
}

int BattleRules::damage(int power, int attack, int defense, int level, int effectiveness, bool stab) {
	const auto fallback = power <= 0 || effectiveness <= 0 ? 0 : std::max(1, power * effectiveness / 100);
	return std::max(0, static_cast<int>(call(m_rulesFile, "damage", { Value(power), Value(attack),
		Value(defense), Value(level), Value(effectiveness), Value(stab) }, fallback)));
}

int BattleRules::wildDamage(int damage) {
	return std::max(0, static_cast<int>(call(m_rulesFile, "wildDamage", { Value(damage) }, damage)));
}

int BattleRules::captureChance(int rate, int hp, int maxHp, const std::string& status) {
	return std::clamp(static_cast<int>(call(m_rulesFile, "captureChance", { Value(rate), Value(hp), Value(maxHp), Value(status) }, 0)), 0, 100);
}

int BattleRules::effectiveness(const std::string& skillType, const std::string& type1, const std::string& type2) {
	return std::max(0, static_cast<int>(call(m_rulesFile, "effectiveness", { Value(skillType), Value(type1), Value(type2) }, 100)));
}

bool BattleRules::dodge(int monster, int startupLeft, int hp, int maxHp) {
	return callBool(m_aiFile, "dodge", { Value(monster), Value(startupLeft),
		Value(hp), Value(maxHp), Value(m_difficulty) }, false);
}

bool BattleRules::testDodges(const std::string& player, int shown, int left, int reaction) {
	return callBool(TestPlayersFile, "dodges", { Value(player), Value(shown), Value(left), Value(reaction) }, false);
}

int BattleRules::testAttacks(const std::string& player, const std::vector<bool>& ready, const std::vector<int>& powers, const std::vector<int>& startups, int window, int idle, bool resting, bool baiting) {
	const auto skill = call(TestPlayersFile, "attacks", { Value(player), List(ready), List(powers), List(startups), Value(window), Value(idle), Value(resting), Value(baiting) }, -1);
	return skill >= 0 && skill < static_cast<ska::Integer>(ready.size()) ? static_cast<int>(skill) : -1;
}

int BattleRules::testMoves(const std::string& player, int distance, int reach, int window, int idle, bool around, const std::string& habit, bool resting) {
	return static_cast<int>(std::clamp(call(TestPlayersFile, "moves", { Value(player), Value(distance), Value(reach), Value(window), Value(idle), Value(around), Value(habit), Value(resting) }, 0), ska::Integer{ 0 }, ska::Integer{ 4 }));
}

SwitchRules BattleRules::switchRules() {
	const auto rule = [this](const char* name, unsigned int fallback) {
		return static_cast<unsigned int>(std::clamp(call("./Data/Battle/switch.miniska", name, {}, static_cast<ska::Integer>(fallback)), ska::Integer{ 0 }, ska::Integer{ 100000 }));
	};
	auto switching = SwitchRules{};
	switching.cooldown = rule("cooldown", switching.cooldown);
	switching.choice = std::max(500U, rule("choice", switching.choice));
	switching.appear = rule("appear", switching.appear);
	return switching;
}

std::string BattleRules::habit(int attack, int defense, int setups) {
	return callString(m_clashFile, "habit", { Value(attack), Value(defense), Value(setups) }, "fierce");
}

bool BattleRules::habitFollows(const std::string& grade, int roll) {
	return callBool(HabitsFile, "follows", { Value(grade), Value(roll) }, false);
}

unsigned int BattleRules::habitQuick(const std::string& habit, int inRow) {
	return static_cast<unsigned int>(std::clamp(call(HabitsFile, "quick", { Value(habit), Value(inRow) }, 0), ska::Integer{ 0 }, ska::Integer{ 5000 }));
}

unsigned int BattleRules::habitRest(const std::string& habit, int inRow) {
	return static_cast<unsigned int>(std::clamp(call(HabitsFile, "rest", { Value(habit), Value(inRow) }, 0), ska::Integer{ 0 }, ska::Integer{ 10000 }));
}

bool BattleRules::habitSetsUp(const std::string& habit, int distance, int since) {
	return callBool(HabitsFile, "setsUp", { Value(habit), Value(distance), Value(since) }, false);
}

int BattleRules::habitDodges(const std::string& habit, bool hurt, int since) {
	return static_cast<int>(std::clamp(call(HabitsFile, "dodges", { Value(habit), Value(hurt), Value(since) }, -1), ska::Integer{ -1 }, ska::Integer{ 1 }));
}

ReadingRules BattleRules::readingRules() {
	const auto rule = [this](const char* name, unsigned int fallback) {
		return static_cast<unsigned int>(std::clamp(call("./Data/Battle/reading.miniska", name, {}, static_cast<ska::Integer>(fallback)), ska::Integer{ 0 }, ska::Integer{ 5000 }));
	};
	auto reading = ReadingRules{};
	reading.whiff = rule("whiff", reading.whiff);
	reading.counterDamage = std::max(100, static_cast<int>(rule("counterDamage", static_cast<unsigned int>(reading.counterDamage))));
	reading.counterStun = rule("counterStun", reading.counterStun);
	return reading;
}

DodgeRules BattleRules::dodgeRules() {
	const auto rule = [this](const char* name, unsigned int fallback) {
		return static_cast<unsigned int>(std::clamp(call("./Data/Battle/dodge.miniska", name, {}, static_cast<ska::Integer>(fallback)), ska::Integer{ 0 }, ska::Integer{ 100000 }));
	};
	auto dodge = DodgeRules{};
	dodge.pips = static_cast<int>(rule("pips", 2));
	dodge.refill = std::max(1U, rule("refill", dodge.refill));
	dodge.distance = rule("distance", dodge.distance);
	dodge.duration = std::max(1U, rule("duration", dodge.duration));
	dodge.invulnerable = rule("invulnerable", dodge.invulnerable);
	dodge.recovery = rule("recovery", dodge.recovery);
	dodge.cooldown = rule("cooldown", dodge.cooldown);
	dodge.warning = rule("warning", dodge.warning);
	dodge.beaten = static_cast<int>(rule("beaten", static_cast<unsigned int>(dodge.beaten)));
	return dodge;
}

unsigned int BattleRules::pause() {
	return static_cast<unsigned int>(std::max(ska::Integer{ 100 }, call(m_aiFile, "pause", { Value(m_difficulty) }, 500)));
}

int BattleRules::decide(int monster, int distanceBlocks, int hp, int maxHp, const std::vector<bool>& ready) {
	const auto firstReady = std::find(ready.begin(), ready.end(), true);
	const auto fallback = firstReady == ready.end() ? -ska::Integer{ 1 } : static_cast<ska::Integer>(firstReady - ready.begin());
	const auto decision = call(m_aiFile, "decide", { Value(monster), Value(distanceBlocks),
		Value(hp), Value(maxHp), List(ready),
		Value(m_difficulty) }, fallback);
	return decision >= 0 && decision < static_cast<ska::Integer>(ready.size()) && ready[static_cast<std::size_t>(decision)] ? static_cast<int>(decision) : -1;
}

int BattleRules::move(int monster, int distance, int reach, int hp, int maxHp) {
	const auto fallback = reach > 0 && distance > reach ? ska::Integer{ 1 } : ska::Integer{ 0 };
	const auto movement = call(m_aiFile, "move", { Value(monster), Value(distance),
		Value(reach), Value(hp), Value(maxHp),
		Value(m_difficulty) }, fallback);
	return movement >= 0 && movement <= 4 ? static_cast<int>(movement) : 0;
}

bool BattleRules::statusLands(const std::string& status, int chance, int roll, const std::string& current) {
	return callBool(m_statusFile, "lands", { Value(status), Value(chance), Value(roll), Value(current) }, false);
}

unsigned int BattleRules::statusDuration(const std::string& status, unsigned int effect) {
	return static_cast<unsigned int>(std::max(ska::Integer{ 0 }, call(m_statusFile, "duration", { Value(status), Value(effect) }, static_cast<ska::Integer>(effect))));
}

unsigned int BattleRules::statusStun(const std::string& status) {
	return static_cast<unsigned int>(std::max(ska::Integer{ 0 }, call(m_statusFile, "stun", { Value(status) }, 0)));
}

unsigned int BattleRules::statusImmunity(const std::string& status) {
	return static_cast<unsigned int>(std::max(ska::Integer{ 0 }, call(m_statusFile, "immunity", { Value(status) }, 0)));
}

unsigned int BattleRules::statusTickPeriod(const std::string& status) {
	return static_cast<unsigned int>(std::max(ska::Integer{ 0 }, call(m_statusFile, "tickPeriod", { Value(status) }, 0)));
}

int BattleRules::statusTickDamage(const std::string& status, int maxHp, int sourceMaxHp) {
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_statusFile, "tickDamage", { Value(status), Value(maxHp), Value(sourceMaxHp) }, 0)));
}

bool BattleRules::statusLeech(const std::string& status) {
	return callBool(m_statusFile, "leech", { Value(status) }, false);
}

int BattleRules::statusSpeedPercent(const std::string& status) {
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_statusFile, "speedPercent", { Value(status) }, 100)));
}

int BattleRules::statusFailOdds(const std::string& status) {
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_statusFile, "failOdds", { Value(status) }, 0)));
}

int BattleRules::statusFailHurts(const std::string& status, int maxHp) {
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_statusFile, "failHurts", { Value(status), Value(maxHp) }, 0)));
}

int BattleRules::blindAim(int roll) {
	return static_cast<int>(call(m_statusFile, "blindAim", { Value(roll) }, 0));
}

bool BattleRules::blindMisses(int roll) {
	return callBool(m_statusFile, "blindMisses", { Value(roll) }, false);
}

int BattleRules::powerPercent(const std::string& condition, int a, int b) {
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_rulesFile, "powerPercent", { Value(condition), Value(a), Value(b) }, 100)));
}

int BattleRules::damageBy(const std::string& kind, int level, int hp, int targetHp) {
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_rulesFile, "damageBy", { Value(kind), Value(level), Value(hp), Value(targetHp) }, 0)));
}

bool BattleRules::knocksOut(int level, int targetLevel, const std::string& grade, int roll) {
	return callBool(m_rulesFile, "knocksOut", { Value(level), Value(targetLevel), Value(grade), Value(roll) }, false);
}

int BattleRules::riposte(int damage) {
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_rulesFile, "riposte", { Value(damage) }, damage)));
}

int BattleRules::stockpileMost() {
	return static_cast<int>(std::max(ska::Integer{ 1 }, call(m_rulesFile, "stockpileMost", {}, 3)));
}

int BattleRules::swallowPercent(int stocked) {
	return static_cast<int>(std::clamp(call(m_rulesFile, "swallowPercent", { Value(stocked) }, ska::Integer{ 25 }), ska::Integer{ 0 }, ska::Integer{ 100 }));
}

int BattleRules::healBy(const std::string& kind, int season) {
	return static_cast<int>(std::clamp(call(m_rulesFile, "healBy", { Value(kind), Value(season) }, ska::Integer{ 50 }), ska::Integer{ 0 }, ska::Integer{ 100 }));
}

int BattleRules::rootHeal(int maxHp) {
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_rulesFile, "rootHeal", { Value(maxHp) }, std::max(1, maxHp / 16))));
}

bool BattleRules::healWorth(int hp, int maxHp, bool status, bool rest, bool heals) {
	return callBool(m_rulesFile, "healWorth", { Value(hp), Value(maxHp), Value(status), Value(rest), Value(heals) }, hp * 2 < maxHp || status);
}

int BattleRules::scatteredCoins(int level) {
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_rewardsFile, "scattered", { Value(level) }, 0)));
}

int BattleRules::snatch(const std::string& grade, int roll) {
	return static_cast<int>(std::max(ska::Integer{ -1 }, call(m_rewardsFile, "snatch", { Value(grade), Value(roll) }, -1)));
}

int BattleRules::statusAttackPercent(const std::string& status, bool special) {
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_statusFile, "attackPercent", { Value(status), Value(special) }, 100)));
}

bool BattleRules::statusWakes(const std::string& status, int damage) {
	return callBool(m_statusFile, "wakes", { Value(status), Value(damage) }, true);
}

int BattleRules::stage(int current, int change) {
	return static_cast<int>(call(m_stagesFile, "stage", { Value(current), Value(change) }, current));
}

unsigned int BattleRules::stageDuration(unsigned int effect) {
	return static_cast<unsigned int>(std::max(ska::Integer{ 0 }, call(m_stagesFile, "duration", { Value(effect) }, static_cast<ska::Integer>(effect))));
}

bool BattleRules::evades(int stage, int roll) {
	return stage > 0 && callBool(m_stagesFile, "evades", { Value(stage), Value(roll) }, false);
}

std::string BattleRules::statShort(int stat) {
	return callString(m_textsFile, "statShort", { Value(stat) }, "");
}

float BattleRules::stageMultiplier(int stage) {
	// numerator / denominator : the same float as the formula of before ((2 + stage) / 2, 2 / (2 - stage))
	const auto numerator = call(m_stagesFile, "numerator", { Value(stage) }, 1);
	const auto denominator = call(m_stagesFile, "denominator", { Value(stage) }, 1);
	return denominator <= 0 ? 1.F : static_cast<float>(numerator) / static_cast<float>(denominator);
}

std::string BattleRules::attitude(int monster, int level, int teamLevel, int roll, int place) {
	return callString(m_encountersFile, "attitude", { Value(monster), Value(level),
		Value(teamLevel), Value(roll), Value(place) }, "passive");
}

std::string BattleRules::grade(int monster, int level, int roll, int place) {
	return callString(m_encountersFile, "grade", { Value(monster), Value(level),
		Value(roll), Value(place) }, "ordinary");
}

int BattleRules::gradeLevel(const std::string& grade) {
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_encountersFile, "gradeLevel", { Value(grade) }, ska::Integer{ 0 })));
}

int BattleRules::gradeScale(const std::string& grade) {
	return static_cast<int>(std::clamp(call(m_encountersFile, "gradeScale", { Value(grade) }, ska::Integer{ 100 }), ska::Integer{ 50 }, ska::Integer{ 300 }));
}

int BattleRules::gradeStats(const std::string& grade) {
	return static_cast<int>(std::clamp(call(m_encountersFile, "gradeStats", { Value(grade) }, ska::Integer{ 100 }), ska::Integer{ 50 }, ska::Integer{ 500 }));
}

int BattleRules::gradeExperience(const std::string& grade) {
	return static_cast<int>(std::clamp(call(m_rewardsFile, "gradeExperience", { Value(grade) }, ska::Integer{ 100 }), ska::Integer{ 0 }, ska::Integer{ 5000 }));
}

std::string BattleRules::zoneName(int level) {
	return callString(m_encountersFile, "zoneName", { Value(level) }, "");
}

int BattleRules::commonness(int captureRate) {
	return std::max(1, static_cast<int>(call(m_encountersFile, "commonness", { Value(captureRate) }, 1000)));
}

int BattleRules::habitat(int biome, const std::string& type1, const std::string& type2, int rate, int from, int level, bool shore) {
	return std::max(0, static_cast<int>(call(m_encountersFile, "habitat", { Value(biome), Value(type1),
		Value(type2), Value(rate),
		Value(from), Value(level), Value(shore) }, 0)));
}

int BattleRules::castSize(int level, bool water) {
	return std::max(1, static_cast<int>(call(m_encountersFile, "castSize", { Value(level), Value(water) }, 5)));
}

std::string BattleRules::arrivalOfType(const std::string& type1, const std::string& type2, bool sea) {
	return callString(m_encountersFile, "arrivalOfType", { Value(type1), Value(type2),
		Value(sea) }, "walk");
}

int BattleRules::seasonal(int monster, int season, int roll) {
	return static_cast<int>(call(m_encountersFile, "seasonal", { Value(monster), Value(season),
		Value(roll) }, monster));
}

std::string BattleRules::arrival(int monster) {
	return callString(m_encountersFile, "arrival", { Value(monster) }, "walk");
}

bool BattleRules::canFlee(const bool dungeon, const bool trainer, const bool asked) {
	return callBool(m_encountersFile, "flee", { Value(dungeon), Value(trainer), Value(asked) }, asked);
}

int BattleRules::villageMargin() {
	return static_cast<int>(call(m_encountersFile, "villageMargin", {}, ska::Integer{ VillageMargin }));
}

int BattleRules::groupOdds() {
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_encountersFile, "groupOdds", {}, ska::Integer{ 0 })));
}

int BattleRules::pack(int monster, int zone, int teamLevel, int roll, int roll2) {
	return static_cast<int>(std::clamp(call(m_encountersFile, "pack", { Value(monster), Value(zone),
		Value(teamLevel), Value(roll), Value(roll2) }, ska::Integer{ 0 }), ska::Integer{ 0 }, ska::Integer{ 5 }));
}

int BattleRules::sight(const int gap, const int place) {
	return static_cast<int>(std::clamp(call(m_encountersFile, "sight", { Value(gap), Value(place) }, ska::Integer{ 5 }), ska::Integer{ 1 }, ska::Integer{ 14 }));
}

int BattleRules::heard(const int gap) {
	return static_cast<int>(std::clamp(call(m_encountersFile, "heard", { Value(gap) }, ska::Integer{ 100 }), ska::Integer{ 100 }, ska::Integer{ 300 }));
}

unsigned int BattleRules::fleeTime(const int gap) {
	return static_cast<unsigned int>(std::clamp(call(m_encountersFile, "fleeTime", { Value(gap) }, ska::Integer{ 1000 }), ska::Integer{ 300 }, ska::Integer{ 10000 }));
}

int BattleRules::groupSize() {
	return static_cast<int>(std::max(ska::Integer{ 0 }, std::min(ska::Integer{ 3 }, call(m_encountersFile, "groupSize", {}, ska::Integer{ 1 }))));
}

int BattleRules::levelSpread() {
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_encountersFile, "levelSpread", {}, ska::Integer{ 0 })));
}

int BattleRules::companionLevel(int level, int offset) {
	return static_cast<int>(std::max(ska::Integer{ 1 }, call(m_encountersFile, "companionLevel", { Value(level), Value(offset) },
		static_cast<ska::Integer>(level))));
}

std::vector<int> BattleRules::knownSkills(const std::vector<int>& levels, int level, int slots) {
	// The default : the first skills of its data it has the level for (the first one at least : it can fight)
	auto fallback = std::vector<int>{};
	for (auto i = 0; i < static_cast<int>(levels.size()) && static_cast<int>(fallback.size()) < slots; i++) {
		if (i == 0 || levels[static_cast<std::size_t>(i)] <= level) {
			fallback.push_back(i);
		}
	}
	const auto count = call(m_skillsFile, "knownCount", { List(levels), Value(level), Value(slots) }, -ska::Integer{ 1 });
	if (count < 0) {
		return fallback;
	}
	auto known = std::vector<int>{};
	for (auto k = ska::Integer{ 0 }; k < std::min(count, static_cast<ska::Integer>(slots)); k++) {
		const auto index = call(m_skillsFile, "known", { List(levels), Value(level), Value(slots), Value(k) }, -ska::Integer{ 1 });
		if (index < 0 || index >= static_cast<ska::Integer>(levels.size())) {
			return fallback;
		}
		known.push_back(static_cast<int>(index));
	}
	return known;
}

int BattleRules::rewardExperience(const std::vector<int>& dropped, const std::vector<int>& levels, const std::vector<int>& shares, int own, bool won, bool fled) {
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_rewardsFile, "experience", { List(dropped), List(levels), List(shares), Value(own), Value(won),
		Value(fled) }, ska::Integer{ 0 })));
}

std::string BattleRules::line(const std::string& event, const std::string& creature, const std::string& detail, int roll, int pick) {
	return callString(m_linesFile, "line", { Value(event), Value(creature), Value(detail), Value(roll), Value(pick) }, "");
}

unsigned int BattleRules::linePause(const std::string& event) {
	return static_cast<unsigned int>(std::max(ska::Integer{ 0 }, call(m_linesFile, "pause", { Value(event) }, ska::Integer{ 2800 })));
}

int BattleRules::bondGain(const std::string& event) {
	return static_cast<int>(std::clamp(call(m_bondFile, "gain", { Value(event) }, 0), ska::Integer{ 0 }, ska::Integer{ 100 }));
}

unsigned int BattleRules::bondCallTime() {
	return static_cast<unsigned int>(std::clamp(call(m_bondFile, "callTime", {}, ska::Integer{ 2000 }), ska::Integer{ 500 }, ska::Integer{ 10000 }));
}

bool BattleRules::bondHolds(bool stunned, int health) {
	return callBool(m_bondFile, "holds", { Value(stunned), Value(health) }, false);
}

int BattleRules::bondPower(bool perfect) {
	return static_cast<int>(std::max(ska::Integer{ 100 }, call(m_bondFile, "power", { Value(perfect) }, 100)));
}

bool BattleRules::clashCollides(const std::string& grade) {
	return callBool(m_clashFile, "collides", { Value(grade) }, false);
}

bool BattleRules::clashAnswers(const std::string& grade, int roll) {
	return callBool(m_clashFile, "answers", { Value(grade), Value(roll) }, false);
}

int BattleRules::clashTurning(const std::string& grade) {
	return static_cast<int>(std::clamp(call(m_clashFile, "turning", { Value(grade) }, 0), ska::Integer{ 0 }, ska::Integer{ 100 }));
}

int BattleRules::dashAngle(int roll) {
	return static_cast<int>(std::clamp(call(m_dashFile, "angle", { Value(roll) }, 0), -ska::Integer{ 180 }, ska::Integer{ 180 }));
}

unsigned int BattleRules::dashDelay(int roll, unsigned int window) {
	return static_cast<unsigned int>(std::clamp(call(m_dashFile, "delay", { Value(roll), Value(window) }, 0), ska::Integer{ 0 }, static_cast<ska::Integer>(window)));
}

bool BattleRules::opening(int age) {
	return callBool(m_clashFile, "opening", { Value(age) }, false);
}

unsigned int BattleRules::turnCooldown() {
	return static_cast<unsigned int>(std::max(ska::Integer{ 0 }, call(m_clashFile, "cooldown", {}, 0)));
}

unsigned int BattleRules::closeWait(const unsigned int cooldown) {
	return static_cast<unsigned int>(std::max(ska::Integer{ 0 }, call(m_rulesFile, "closeWait", { Value(cooldown) }, 0)));
}

std::string BattleRules::mark(const std::string& event, int value) {
	return callString(m_textsFile, "mark", { Value(event), Value(value) }, "");
}

std::string BattleRules::statusMark(const std::string& status) {
	return callString(m_textsFile, "status", { Value(status) }, "");
}

std::string BattleRules::statMark(int stat, bool up) {
	return callString(m_textsFile, "statMark", { Value(stat), Value(up) }, "");
}

std::string BattleRules::statChangeMessage(const std::string& name, int stat, int change, bool changed) {
	return callString(m_textsFile, "statChange", { Value(name), Value(stat), Value(change), Value(changed) }, "");
}

std::string BattleRules::statusMessage(const std::string& name, const std::string& status) {
	return callString(m_textsFile, "statusGiven", { Value(name), Value(status) }, "");
}

std::string BattleRules::flinchMessage(const std::string& name) {
	return callString(m_textsFile, "flinched", { Value(name) }, "");
}

std::string BattleRules::guardMessage(const std::string& name) {
	return callString(m_textsFile, "guards", { Value(name) }, "");
}

std::string BattleRules::banner(const std::string& event) {
	return callString(m_textsFile, "banner", { Value(event) }, "");
}

std::string BattleRules::bondVerdict(bool perfect) {
	return callString(m_textsFile, "verdict", { Value(perfect) }, "");
}

const std::string& BattleRules::itemKind(int item) {
	static const auto None = std::string{};
	auto found = m_itemKinds.find(item);
	if (found == m_itemKinds.end()) {
		try {
			// (Only what the script says is kept : asked again after a failure)
			found = m_itemKinds.emplace(item, m_vm.call<std::string>(m_itemsFile, "kind", { Value(item) })).first;
		} catch (std::exception& e) {
			report(m_itemsFile, "kind", e.what());
			return None;
		}
	}
	return found->second;
}

int BattleRules::itemHeal(int item, int hp, int maxHp) {
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_itemsFile, "heal", { Value(item), Value(hp), Value(maxHp) }, ska::Integer{ 0 })));
}

int BattleRules::itemMaster(int item, int monster) {
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_itemsFile, "master", { Value(item), Value(monster) }, ska::Integer{ 100 })));
}

int BattleRules::kneel(int monster, const std::string& grade) {
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_rulesFile, "kneel", { Value(monster), Value(grade) }, ska::Integer{ 0 })));
}

int BattleRules::itemCapture(int item, const std::string& type1, const std::string& type2) {
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_itemsFile, "captureBonus", { Value(item), Value(type1), Value(type2) }, ska::Integer{ 100 })));
}

void BattleRules::forget() {
	m_words.clear();
	m_values.clear();
}

const std::string& BattleRules::word(const std::string& key, const std::string& function, std::vector<ska::NodeValue> arguments) {
	auto found = m_words.find(key);
	if (found == m_words.end()) {
		found = m_words.emplace(key, callString(m_textsFile, function, std::move(arguments), "")).first;
	}
	return found->second;
}

ska::Integer BattleRules::kept(const std::string& key, const std::string& file, const std::string& function, std::vector<ska::NodeValue> arguments, ska::Integer fallback) {
	auto found = m_values.find(key);
	if (found == m_values.end()) {
		found = m_values.emplace(key, call(file, function, std::move(arguments), fallback)).first;
	}
	return found->second;
}

const std::string& BattleRules::gradeName(const std::string& grade) {
	return word("grade " + grade, "grade", { Value(grade) });
}

const std::string& BattleRules::panelLevel(int level, bool captured, bool knockedOut) {
	return word("panel " + std::to_string(level) + (captured ? "c" : "") + (knockedOut ? "k" : ""), "panelLevel", { Value(level), Value(captured), Value(knockedOut) });
}

const std::string& BattleRules::choiceName(const std::string& name, int hp) {
	return word("choice " + name + " " + std::to_string(hp), "choice", { Value(name), Value(hp) });
}

const std::string& BattleRules::clashWord(const std::string& event, int value) {
	return word("clash " + event + " " + std::to_string(value), "clash", { Value(event), Value(value) });
}

const std::string& BattleRules::keptBanner(const std::string& event) {
	return word("banner " + event, "banner", { Value(event) });
}

unsigned int BattleRules::hitStun(int strength) {
	return static_cast<unsigned int>(std::clamp(call(m_rulesFile, "hitStun", { Value(strength) }, 0), ska::Integer{ 0 }, ska::Integer{ 5000 }));
}

int BattleRules::knockback(int push, int strength) {
	return static_cast<int>(std::clamp(call(m_rulesFile, "knockback", { Value(push), Value(strength) }, 0), ska::Integer{ 0 }, ska::Integer{ 2000 }));
}

unsigned int BattleRules::touchStun() {
	return static_cast<unsigned int>(std::clamp(call(m_rulesFile, "touchStun", {}, 0), ska::Integer{ 0 }, ska::Integer{ 5000 }));
}

int BattleRules::touchPush() {
	return static_cast<int>(std::clamp(call(m_rulesFile, "touchPush", {}, 0), ska::Integer{ 0 }, ska::Integer{ 2000 }));
}

int BattleRules::walkSpeed(int speed) {
	return static_cast<int>(std::clamp(kept("walk " + std::to_string(speed), m_rulesFile, "walkSpeed", { Value(speed) }, 170), ska::Integer{ 0 }, ska::Integer{ 1000 }));
}

bool BattleRules::stormBrings(int roll) {
	return callBool(m_encountersFile, "stormBrings", { Value(roll) }, false);
}

int BattleRules::stormSpecies(int level, int pick) {
	return static_cast<int>(call(m_encountersFile, "stormSpecies", { Value(level), Value(pick) }, 25));
}

bool BattleRules::stormOnly(int species) {
	const auto key = "storm only " + std::to_string(species);
	auto found = m_values.find(key);
	if (found == m_values.end()) {
		found = m_values.emplace(key, callBool(m_encountersFile, "stormOnly", { Value(species) }, false) ? 1 : 0).first;
	}
	return found->second != 0;
}

int BattleRules::away(int species, int weight) {
	return std::max(0, static_cast<int>(call(m_encountersFile, "away", { Value(species), Value(weight) }, weight)));
}

bool BattleRules::baited(int roll) {
	return callBool(m_encountersFile, "baited", { Value(roll) }, false);
}

int BattleRules::baitWeight(int rate, int weight) {
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_encountersFile, "baitWeight", { Value(rate), Value(weight) }, weight)));
}

unsigned int BattleRules::reactStep(const std::string& attitude, bool runs) {
	return static_cast<unsigned int>(std::clamp(call(m_encountersFile, "reactStep", { Value(attitude), Value(runs) }, 280), ska::Integer{ 50 }, ska::Integer{ 5000 }));
}

int BattleRules::flightSight() {
	return static_cast<int>(std::clamp(call(m_encountersFile, "flightSight", {}, 4), ska::Integer{ 0 }, ska::Integer{ 14 }));
}

int BattleRules::brushRadius(int place, bool big, bool first, bool weak) {
	const auto key = "brush " + std::to_string(place) + (big ? "b" : "") + (first ? "f" : "") + (weak ? "w" : "");
	return static_cast<int>(std::clamp(kept(key, BrushFile, "radius", { Value(place), Value(big), Value(first), Value(weak) }, 0), ska::Integer{ 0 }, ska::Integer{ 40 }));
}
