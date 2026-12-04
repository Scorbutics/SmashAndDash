#include "Game/__internalConfig/LoggerConfig.h"
#include "BattleRules.h"
#include <algorithm>
#include "Scripting/ScriptVM.h"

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

ska::Integer BattleRules::call(const std::string& file, const std::string& function, std::vector<ska::NodeValue> arguments, ska::Integer fallback) {
	try {
		return m_vm.call<ska::Integer>(file, function, std::move(arguments));
	} catch (std::exception& e) {
		if (m_reported.insert(file + function).second) {
			SLOG_STATIC(ska::LogLevel::Error, BattleRules) << "Battle rule \"" << function << "\" (" << file << ") : " << e.what() << " : a default value is used";
		}
		return fallback;
	}
}

std::string BattleRules::callString(const std::string& file, const std::string& function, std::vector<ska::NodeValue> arguments, std::string fallback) {
	try {
		return m_vm.call<std::string>(file, function, std::move(arguments));
	} catch (std::exception& e) {
		if (m_reported.insert(file + function).second) {
			SLOG_STATIC(ska::LogLevel::Error, BattleRules) << "Battle rule \"" << function << "\" (" << file << ") : " << e.what() << " : a default value is used";
		}
		return fallback;
	}
}

int BattleRules::stat(int base, int level) {
	return static_cast<int>(call(m_rulesFile, "stat", { ska::NodeValue{ static_cast<ska::Integer>(base) }, ska::NodeValue{ static_cast<ska::Integer>(level) } },
		base * level / 50 + 5));
}

int BattleRules::maxHp(int baseHp, int level) {
	return std::max(1, static_cast<int>(call(m_rulesFile, "maxHp", { ska::NodeValue{ static_cast<ska::Integer>(baseHp) }, ska::NodeValue{ static_cast<ska::Integer>(level) } },
		baseHp * level / 50 + level + 10)));
}

int BattleRules::level(int experience, int experienceNeeded) {
	// (The fallback : the curve of Data/Battle/rules.miniska)
	auto fallback = ska::Integer{ 1 };
	while (experienceNeeded > 0 && fallback < 100) {
		const auto steps = fallback;
		if (static_cast<ska::Integer>(experienceNeeded) * steps * steps * steps / 8 > experience) {
			break;
		}
		fallback++;
	}
	return std::max(1, static_cast<int>(call(m_rulesFile, "level", { ska::NodeValue{ static_cast<ska::Integer>(experience) }, ska::NodeValue{ static_cast<ska::Integer>(experienceNeeded) } },
		fallback)));
}

int BattleRules::levelExperience(int level, int experienceNeeded) {
	return std::max(0, static_cast<int>(call(m_rulesFile, "levelExperience", { ska::NodeValue{ static_cast<ska::Integer>(level) }, ska::NodeValue{ static_cast<ska::Integer>(experienceNeeded) } },
		static_cast<ska::Integer>(std::max(0, experienceNeeded)) * std::max(0, level - 1) * std::max(0, level - 1) * std::max(0, level - 1) / 8)));
}

int BattleRules::experience(int dropped, int level, int own) {
	const auto numerator = ska::Integer{ 2 } * level + 10;
	const auto denominator = std::max(ska::Integer{ 1 }, static_cast<ska::Integer>(level) + own + 10);
	const auto fallback = std::max(ska::Integer{ 1 }, ska::Integer{ 4 } * dropped * level * numerator * numerator / (denominator * denominator));
	return std::max(0, static_cast<int>(call(m_rulesFile, "experience", { ska::NodeValue{ static_cast<ska::Integer>(dropped) }, ska::NodeValue{ static_cast<ska::Integer>(level) },
		ska::NodeValue{ static_cast<ska::Integer>(own) } }, fallback)));
}

int BattleRules::wildLevel(int level, int distance, int roll) {
	return std::clamp(static_cast<int>(call(m_encountersFile, "wildLevel", { ska::NodeValue{ static_cast<ska::Integer>(level) }, ska::NodeValue{ static_cast<ska::Integer>(distance) },
		ska::NodeValue{ static_cast<ska::Integer>(roll) } }, level)), 1, 100);
}

int BattleRules::damage(int power, int attack, int defense, int level, int effectiveness, bool stab) {
	const auto fallback = power <= 0 || effectiveness <= 0 ? 0 : std::max(1, power * effectiveness / 100);
	return std::max(0, static_cast<int>(call(m_rulesFile, "damage", { ska::NodeValue{ static_cast<ska::Integer>(power) }, ska::NodeValue{ static_cast<ska::Integer>(attack) },
		ska::NodeValue{ static_cast<ska::Integer>(defense) }, ska::NodeValue{ static_cast<ska::Integer>(level) }, ska::NodeValue{ static_cast<ska::Integer>(effectiveness) }, ska::NodeValue{ stab } }, fallback)));
}

int BattleRules::wildDamage(int damage) {
	const auto fallback = damage <= 0 ? 0 : std::max(1, damage * 3 / 4);
	return std::max(0, static_cast<int>(call(m_rulesFile, "wildDamage", { ska::NodeValue{ static_cast<ska::Integer>(damage) } }, fallback)));
}

int BattleRules::captureChance(int rate, int hp, int maxHp, const std::string& status) {
	const auto max = std::max(1, maxHp);
	const auto fallback = std::clamp((3 * max - 2 * std::clamp(hp, 0, max)) * std::clamp(rate, 1, 255) * 100 / (3 * max * 255), 1, 100);
	return std::clamp(static_cast<int>(call(m_rulesFile, "captureChance", { ska::NodeValue{ static_cast<ska::Integer>(rate) }, ska::NodeValue{ static_cast<ska::Integer>(hp) },
		ska::NodeValue{ static_cast<ska::Integer>(maxHp) }, ska::NodeValue{ std::make_shared<std::string>(status) } }, fallback)), 0, 100);
}

int BattleRules::effectiveness(const std::string& skillType, const std::string& type1, const std::string& type2) {
	return std::max(0, static_cast<int>(call(m_rulesFile, "effectiveness", { ska::NodeValue{ std::make_shared<std::string>(skillType) }, ska::NodeValue{ std::make_shared<std::string>(type1) }, ska::NodeValue{ std::make_shared<std::string>(type2) } }, 100)));
}

bool BattleRules::dodge(int monster, int startupLeft, int hp, int maxHp) {
	return callBool(m_aiFile, "dodge", { ska::NodeValue{ static_cast<ska::Integer>(monster) }, ska::NodeValue{ static_cast<ska::Integer>(startupLeft) },
		ska::NodeValue{ static_cast<ska::Integer>(hp) }, ska::NodeValue{ static_cast<ska::Integer>(maxHp) }, ska::NodeValue{ static_cast<ska::Integer>(m_difficulty) } }, false);
}

namespace {
	constexpr auto TestPlayersFile = "./Data/Battle/players.miniska";

	ska::NodeValue Word(const std::string& value) { return ska::NodeValue{ std::make_shared<std::string>(value) }; }
	ska::NodeValue Number(int value) { return ska::NodeValue{ static_cast<ska::Integer>(value) }; }

	template <class T, class V>
	ska::NodeValue List(const std::vector<T>& values) {
		auto list = std::make_shared<ska::NodeValueArrayRaw>();
		for (const auto value : values) {
			list->push_back(ska::NodeValue{ static_cast<V>(value) });
		}
		return ska::NodeValue{ ska::NodeValueArray{ std::move(list) } };
	}
}

bool BattleRules::testDodges(const std::string& player, int shown, int left, int reaction) {
	return callBool(TestPlayersFile, "dodges", { Word(player), Number(shown), Number(left), Number(reaction) }, false);
}

int BattleRules::testAttacks(const std::string& player, const std::vector<bool>& ready, const std::vector<int>& powers, const std::vector<int>& startups, int window, int idle, bool resting, bool baiting) {
	const auto skill = call(TestPlayersFile, "attacks", { Word(player), List<bool, bool>(ready), List<int, ska::Integer>(powers), List<int, ska::Integer>(startups), Number(window), Number(idle), ska::NodeValue{ resting }, ska::NodeValue{ baiting } }, -1);
	return skill >= 0 && skill < static_cast<ska::Integer>(ready.size()) ? static_cast<int>(skill) : -1;
}

int BattleRules::testMoves(const std::string& player, int distance, int reach, int window, int idle, bool around, const std::string& habit, bool resting) {
	return static_cast<int>(std::clamp(call(TestPlayersFile, "moves", { Word(player), Number(distance), Number(reach), Number(window), Number(idle), ska::NodeValue{ around }, Word(habit), ska::NodeValue{ resting } }, 0), ska::Integer{ 0 }, ska::Integer{ 4 }));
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

namespace {
	constexpr auto HabitsFile = "./Data/Battle/habits.miniska";
	ska::NodeValue HabitName(const std::string& value) { return ska::NodeValue{ std::make_shared<std::string>(value) }; }
}

std::string BattleRules::habit(int attack, int defense, int setups) {
	return callString(m_clashFile, "habit", { ska::NodeValue{ static_cast<ska::Integer>(attack) }, ska::NodeValue{ static_cast<ska::Integer>(defense) }, ska::NodeValue{ static_cast<ska::Integer>(setups) } }, "fierce");
}

bool BattleRules::habitFollows(const std::string& grade, int roll) {
	return callBool(HabitsFile, "follows", { HabitName(grade), ska::NodeValue{ static_cast<ska::Integer>(roll) } }, false);
}

unsigned int BattleRules::habitQuick(const std::string& habit, int inRow) {
	return static_cast<unsigned int>(std::clamp(call(HabitsFile, "quick", { HabitName(habit), ska::NodeValue{ static_cast<ska::Integer>(inRow) } }, 0), ska::Integer{ 0 }, ska::Integer{ 5000 }));
}

unsigned int BattleRules::habitRest(const std::string& habit, int inRow) {
	return static_cast<unsigned int>(std::clamp(call(HabitsFile, "rest", { HabitName(habit), ska::NodeValue{ static_cast<ska::Integer>(inRow) } }, 0), ska::Integer{ 0 }, ska::Integer{ 10000 }));
}

bool BattleRules::habitSetsUp(const std::string& habit, int distance, int since) {
	return callBool(HabitsFile, "setsUp", { HabitName(habit), ska::NodeValue{ static_cast<ska::Integer>(distance) }, ska::NodeValue{ static_cast<ska::Integer>(since) } }, false);
}

int BattleRules::habitDodges(const std::string& habit, bool hurt, int since) {
	return static_cast<int>(std::clamp(call(HabitsFile, "dodges", { HabitName(habit), ska::NodeValue{ hurt }, ska::NodeValue{ static_cast<ska::Integer>(since) } }, -1), ska::Integer{ -1 }, ska::Integer{ 1 }));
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
	const auto fallback = m_difficulty == Easy ? ska::Integer{ 700 } : (m_difficulty == Hard ? ska::Integer{ 300 } : ska::Integer{ 450 });
	return static_cast<unsigned int>(std::max(ska::Integer{ 100 }, call(m_aiFile, "pause", { ska::NodeValue{ static_cast<ska::Integer>(m_difficulty) } }, fallback)));
}

bool BattleRules::callBool(const std::string& file, const std::string& function, std::vector<ska::NodeValue> arguments, bool fallback) {
	try {
		return m_vm.call<bool>(file, function, std::move(arguments));
	} catch (std::exception& e) {
		if (m_reported.insert(file + function).second) {
			SLOG_STATIC(ska::LogLevel::Error, BattleRules) << "Battle rule \"" << function << "\" (" << file << ") : " << e.what() << " : a default value is used";
		}
		return fallback;
	}
}

int BattleRules::decide(int monster, int distanceBlocks, int hp, int maxHp, const std::vector<bool>& ready) {
	auto readyValues = std::make_shared<ska::NodeValueArrayRaw>();
	for (const auto skillReady : ready) {
		readyValues->push_back(ska::NodeValue{ static_cast<bool>(skillReady) });
	}
	const auto firstReady = std::find(ready.begin(), ready.end(), true);
	const auto fallback = firstReady == ready.end() ? -ska::Integer{ 1 } : static_cast<ska::Integer>(firstReady - ready.begin());
	const auto decision = call(m_aiFile, "decide", { ska::NodeValue{ static_cast<ska::Integer>(monster) }, ska::NodeValue{ static_cast<ska::Integer>(distanceBlocks) },
		ska::NodeValue{ static_cast<ska::Integer>(hp) }, ska::NodeValue{ static_cast<ska::Integer>(maxHp) }, ska::NodeValue{ ska::NodeValueArray{ std::move(readyValues) } },
		ska::NodeValue{ static_cast<ska::Integer>(m_difficulty) } }, fallback);
	return decision >= 0 && decision < static_cast<ska::Integer>(ready.size()) && ready[static_cast<std::size_t>(decision)] ? static_cast<int>(decision) : -1;
}

int BattleRules::move(int monster, int distance, int reach, int hp, int maxHp) {
	const auto fallback = reach > 0 && distance > reach ? ska::Integer{ 1 } : ska::Integer{ 0 };
	const auto movement = call(m_aiFile, "move", { ska::NodeValue{ static_cast<ska::Integer>(monster) }, ska::NodeValue{ static_cast<ska::Integer>(distance) },
		ska::NodeValue{ static_cast<ska::Integer>(reach) }, ska::NodeValue{ static_cast<ska::Integer>(hp) }, ska::NodeValue{ static_cast<ska::Integer>(maxHp) },
		ska::NodeValue{ static_cast<ska::Integer>(m_difficulty) } }, fallback);
	return movement >= 0 && movement <= 4 ? static_cast<int>(movement) : 0;
}

namespace {
	ska::NodeValue Text(const std::string& text) {
		return ska::NodeValue{ std::make_shared<std::string>(text) };
	}
}

bool BattleRules::statusLands(const std::string& status, int chance, int roll, const std::string& current) {
	const auto fallback = !status.empty() && status != "guard" && roll < chance && (status == "flinch" || current == "none");
	return callBool(m_statusFile, "lands", { Text(status), ska::NodeValue{ static_cast<ska::Integer>(chance) }, ska::NodeValue{ static_cast<ska::Integer>(roll) }, Text(current) }, fallback);
}

unsigned int BattleRules::statusDuration(const std::string& status, unsigned int effect) {
	const auto fallback = status == "sleep" ? std::min(effect, 3500u) : effect;
	return static_cast<unsigned int>(std::max(ska::Integer{ 0 }, call(m_statusFile, "duration", { Text(status), ska::NodeValue{ static_cast<ska::Integer>(effect) } }, static_cast<ska::Integer>(fallback))));
}

unsigned int BattleRules::statusStun(const std::string& status) {
	const auto fallback = status == "flinch" ? ska::Integer{ 450 } : (status == "paralysis" ? ska::Integer{ 500 } : ska::Integer{ 0 });
	return static_cast<unsigned int>(std::max(ska::Integer{ 0 }, call(m_statusFile, "stun", { Text(status) }, fallback)));
}

unsigned int BattleRules::statusImmunity(const std::string& status) {
	const auto fallback = status == "flinch" ? ska::Integer{ 2500 } : ska::Integer{ 0 };
	return static_cast<unsigned int>(std::max(ska::Integer{ 0 }, call(m_statusFile, "immunity", { Text(status) }, fallback)));
}

unsigned int BattleRules::statusTickPeriod(const std::string& status) {
	const auto fallback = status == "poison" || status == "burn" || status == "leech" ? ska::Integer{ 1000 } : ska::Integer{ 0 };
	return static_cast<unsigned int>(std::max(ska::Integer{ 0 }, call(m_statusFile, "tickPeriod", { Text(status) }, fallback)));
}

int BattleRules::statusTickDamage(const std::string& status, int maxHp, int sourceMaxHp) {
	const auto fallback = status == "poison" || status == "burn" || status == "leech" ? std::max(1, std::min(maxHp, sourceMaxHp) / 16) : 0;
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_statusFile, "tickDamage", { Text(status), ska::NodeValue{ static_cast<ska::Integer>(maxHp) }, ska::NodeValue{ static_cast<ska::Integer>(sourceMaxHp) } }, fallback)));
}

bool BattleRules::statusLeech(const std::string& status) {
	return callBool(m_statusFile, "leech", { Text(status) }, status == "leech");
}

int BattleRules::statusSpeedPercent(const std::string& status) {
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_statusFile, "speedPercent", { Text(status) }, status == "paralysis" ? ska::Integer{ 60 } : ska::Integer{ 100 })));
}

int BattleRules::statusFailOdds(const std::string& status) {
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_statusFile, "failOdds", { Text(status) }, status == "paralysis" ? ska::Integer{ 4 } : ska::Integer{ 0 })));
}

int BattleRules::statusAttackPercent(const std::string& status, bool special) {
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_statusFile, "attackPercent", { Text(status), ska::NodeValue{ special } }, status == "burn" && !special ? ska::Integer{ 50 } : ska::Integer{ 100 })));
}

bool BattleRules::statusWakes(const std::string& status, int damage) {
	return callBool(m_statusFile, "wakes", { Text(status), ska::NodeValue{ static_cast<ska::Integer>(damage) } }, status == "sleep" && damage > 0);
}

int BattleRules::stage(int current, int change) {
	return static_cast<int>(call(m_stagesFile, "stage", { ska::NodeValue{ static_cast<ska::Integer>(current) }, ska::NodeValue{ static_cast<ska::Integer>(change) } },
		std::max(-3, std::min(3, current + change))));
}

unsigned int BattleRules::stageDuration(unsigned int effect) {
	return static_cast<unsigned int>(std::max(ska::Integer{ 0 }, call(m_stagesFile, "duration", { ska::NodeValue{ static_cast<ska::Integer>(effect) } }, static_cast<ska::Integer>(effect))));
}

float BattleRules::stageMultiplier(int stage) {
	// numerator / denominator : the same float as the formula of before ((2 + stage) / 2, 2 / (2 - stage))
	const auto numerator = call(m_stagesFile, "numerator", { ska::NodeValue{ static_cast<ska::Integer>(stage) } }, stage >= 0 ? ska::Integer{ 2 } + stage : ska::Integer{ 2 });
	const auto denominator = call(m_stagesFile, "denominator", { ska::NodeValue{ static_cast<ska::Integer>(stage) } }, stage >= 0 ? ska::Integer{ 2 } : ska::Integer{ 2 } - stage);
	return denominator <= 0 ? 1.F : static_cast<float>(numerator) / static_cast<float>(denominator);
}

std::string BattleRules::attitude(int monster, int level, int teamLevel, int roll, int place) {
	return callString(m_encountersFile, "attitude", { ska::NodeValue{ static_cast<ska::Integer>(monster) }, ska::NodeValue{ static_cast<ska::Integer>(level) },
		ska::NodeValue{ static_cast<ska::Integer>(teamLevel) }, ska::NodeValue{ static_cast<ska::Integer>(roll) }, ska::NodeValue{ static_cast<ska::Integer>(place) } }, "passive");
}

std::string BattleRules::grade(int monster, int level, int roll, int place) {
	return callString(m_encountersFile, "grade", { ska::NodeValue{ static_cast<ska::Integer>(monster) }, ska::NodeValue{ static_cast<ska::Integer>(level) },
		ska::NodeValue{ static_cast<ska::Integer>(roll) }, ska::NodeValue{ static_cast<ska::Integer>(place) } }, "ordinary");
}

int BattleRules::gradeLevel(const std::string& grade) {
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_encountersFile, "gradeLevel", { Text(grade) }, ska::Integer{ 0 })));
}

int BattleRules::gradeScale(const std::string& grade) {
	return static_cast<int>(std::clamp(call(m_encountersFile, "gradeScale", { Text(grade) }, ska::Integer{ 100 }), ska::Integer{ 50 }, ska::Integer{ 300 }));
}

int BattleRules::gradeStats(const std::string& grade) {
	return static_cast<int>(std::clamp(call(m_encountersFile, "gradeStats", { Text(grade) }, ska::Integer{ 100 }), ska::Integer{ 50 }, ska::Integer{ 500 }));
}

int BattleRules::gradeExperience(const std::string& grade) {
	return static_cast<int>(std::clamp(call(m_rewardsFile, "gradeExperience", { Text(grade) }, ska::Integer{ 100 }), ska::Integer{ 0 }, ska::Integer{ 5000 }));
}

std::string BattleRules::zoneName(int level) {
	return callString(m_encountersFile, "zoneName", { ska::NodeValue{ static_cast<ska::Integer>(level) } }, "");
}

int BattleRules::commonness(int captureRate) {
	return std::max(1, static_cast<int>(call(m_encountersFile, "commonness", { ska::NodeValue{ static_cast<ska::Integer>(captureRate) } }, 1000)));
}

int BattleRules::habitat(int biome, const std::string& type1, const std::string& type2, int rate, int from, int level, bool shore) {
	return std::max(0, static_cast<int>(call(m_encountersFile, "habitat", { ska::NodeValue{ static_cast<ska::Integer>(biome) }, ska::NodeValue{ std::make_shared<std::string>(type1) },
		ska::NodeValue{ std::make_shared<std::string>(type2) }, ska::NodeValue{ static_cast<ska::Integer>(rate) },
		ska::NodeValue{ static_cast<ska::Integer>(from) }, ska::NodeValue{ static_cast<ska::Integer>(level) }, ska::NodeValue{ shore } }, 0)));
}

int BattleRules::castSize(int level, bool water) {
	return std::max(1, static_cast<int>(call(m_encountersFile, "castSize", { ska::NodeValue{ static_cast<ska::Integer>(level) }, ska::NodeValue{ water } }, 5)));
}

std::string BattleRules::arrivalOfType(const std::string& type1, const std::string& type2, bool sea) {
	return callString(m_encountersFile, "arrivalOfType", { ska::NodeValue{ std::make_shared<std::string>(type1) }, ska::NodeValue{ std::make_shared<std::string>(type2) },
		ska::NodeValue{ sea } }, "walk");
}

int BattleRules::seasonal(int monster, int season, int roll) {
	return static_cast<int>(call(m_encountersFile, "seasonal", { ska::NodeValue{ static_cast<ska::Integer>(monster) }, ska::NodeValue{ static_cast<ska::Integer>(season) },
		ska::NodeValue{ static_cast<ska::Integer>(roll) } }, monster));
}

std::string BattleRules::arrival(int monster) {
	return callString(m_encountersFile, "arrival", { ska::NodeValue{ static_cast<ska::Integer>(monster) } }, "walk");
}

bool BattleRules::canFlee(const bool dungeon, const bool trainer, const bool asked) {
	return callBool(m_encountersFile, "flee", { ska::NodeValue{ dungeon }, ska::NodeValue{ trainer }, ska::NodeValue{ asked } }, asked && !dungeon && !trainer);
}

int BattleRules::villageMargin() {
	return static_cast<int>(call(m_encountersFile, "villageMargin", {}, ska::Integer{ VillageMargin }));
}

int BattleRules::groupOdds() {
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_encountersFile, "groupOdds", {}, ska::Integer{ 0 })));
}

int BattleRules::pack(int monster, int zone, int teamLevel, int roll, int roll2) {
	return static_cast<int>(std::clamp(call(m_encountersFile, "pack", { ska::NodeValue{ static_cast<ska::Integer>(monster) }, ska::NodeValue{ static_cast<ska::Integer>(zone) },
		ska::NodeValue{ static_cast<ska::Integer>(teamLevel) }, ska::NodeValue{ static_cast<ska::Integer>(roll) }, ska::NodeValue{ static_cast<ska::Integer>(roll2) } }, ska::Integer{ 0 }), ska::Integer{ 0 }, ska::Integer{ 5 }));
}

int BattleRules::sight(const int gap, const int place) {
	return static_cast<int>(std::clamp(call(m_encountersFile, "sight", { ska::NodeValue{ static_cast<ska::Integer>(gap) }, ska::NodeValue{ static_cast<ska::Integer>(place) } }, ska::Integer{ 5 }), ska::Integer{ 1 }, ska::Integer{ 14 }));
}

int BattleRules::heard(const int gap) {
	return static_cast<int>(std::clamp(call(m_encountersFile, "heard", { ska::NodeValue{ static_cast<ska::Integer>(gap) } }, ska::Integer{ 100 }), ska::Integer{ 100 }, ska::Integer{ 300 }));
}

unsigned int BattleRules::fleeTime(const int gap) {
	return static_cast<unsigned int>(std::clamp(call(m_encountersFile, "fleeTime", { ska::NodeValue{ static_cast<ska::Integer>(gap) } }, ska::Integer{ 1000 }), ska::Integer{ 300 }, ska::Integer{ 10000 }));
}

int BattleRules::groupSize() {
	return static_cast<int>(std::max(ska::Integer{ 0 }, std::min(ska::Integer{ 3 }, call(m_encountersFile, "groupSize", {}, ska::Integer{ 1 }))));
}

int BattleRules::levelSpread() {
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_encountersFile, "levelSpread", {}, ska::Integer{ 1 })));
}

int BattleRules::companionLevel(int level, int offset) {
	return static_cast<int>(std::max(ska::Integer{ 1 }, call(m_encountersFile, "companionLevel", { ska::NodeValue{ static_cast<ska::Integer>(level) }, ska::NodeValue{ static_cast<ska::Integer>(offset) } },
		std::max(ska::Integer{ 1 }, static_cast<ska::Integer>(level + offset)))));
}

std::vector<int> BattleRules::knownSkills(const std::vector<int>& levels, int level, int slots) {
	auto levelValues = [&levels]() {
		auto values = std::make_shared<ska::NodeValueArrayRaw>();
		for (const auto value : levels) {
			values->push_back(ska::NodeValue{ static_cast<ska::Integer>(value) });
		}
		return ska::NodeValue{ ska::NodeValueArray{ std::move(values) } };
	};
	// The fallback : the last skills learned at its level (stable : the order of the data for the same level)
	auto fallback = std::vector<int>{};
	for (auto lv = 1; lv <= level; lv++) {
		for (auto i = 0u; i < levels.size(); i++) {
			if (levels[i] == lv) {
				fallback.push_back(static_cast<int>(i));
			}
		}
	}
	if (static_cast<int>(fallback.size()) > slots) {
		fallback.erase(fallback.begin(), fallback.end() - slots);
	}
	const auto count = call(m_skillsFile, "knownCount", { levelValues(), ska::NodeValue{ static_cast<ska::Integer>(level) }, ska::NodeValue{ static_cast<ska::Integer>(slots) } }, -ska::Integer{ 1 });
	if (count < 0) {
		return fallback;
	}
	auto known = std::vector<int>{};
	for (auto k = ska::Integer{ 0 }; k < std::min(count, static_cast<ska::Integer>(slots)); k++) {
		const auto index = call(m_skillsFile, "known", { levelValues(), ska::NodeValue{ static_cast<ska::Integer>(level) }, ska::NodeValue{ static_cast<ska::Integer>(slots) }, ska::NodeValue{ k } }, -ska::Integer{ 1 });
		if (index < 0 || index >= static_cast<ska::Integer>(levels.size())) {
			return fallback;
		}
		known.push_back(static_cast<int>(index));
	}
	return known;
}

int BattleRules::rewardExperience(const std::vector<int>& dropped, const std::vector<int>& levels, int own, bool won, bool fled) {
	auto values = [](const std::vector<int>& list) {
		auto array = std::make_shared<ska::NodeValueArrayRaw>();
		for (const auto value : list) {
			array->push_back(ska::NodeValue{ static_cast<ska::Integer>(value) });
		}
		return ska::NodeValue{ ska::NodeValueArray{ std::move(array) } };
	};
	// The fallback : the experience rule for each wild Pokemon K.O.
	auto fallback = ska::Integer{ 0 };
	for (auto i = 0u; i < dropped.size() && i < levels.size(); i++) {
		fallback += experience(dropped[i], levels[i], own);
	}
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_rewardsFile, "experience", { values(dropped), values(levels), ska::NodeValue{ static_cast<ska::Integer>(own) }, ska::NodeValue{ won },
		ska::NodeValue{ fled } }, fallback)));
}

std::string BattleRules::line(const std::string& event, const std::string& pokemon, const std::string& detail, int roll, int pick) {
	return callString(m_linesFile, "line", { Text(event), Text(pokemon), Text(detail), ska::NodeValue{ static_cast<ska::Integer>(roll) }, ska::NodeValue{ static_cast<ska::Integer>(pick) } }, "");
}

unsigned int BattleRules::linePause(const std::string& event) {
	return static_cast<unsigned int>(std::max(ska::Integer{ 0 }, call(m_linesFile, "pause", { Text(event) }, ska::Integer{ 2800 })));
}

int BattleRules::bondGain(const std::string& event) {
	const auto fallback = event == "super" ? ska::Integer{ 12 } : (event == "low" ? ska::Integer{ 25 } : (event == "dodge" ? ska::Integer{ 10 } : (event == "hurt" ? ska::Integer{ 9 } : (event == "hit" ? ska::Integer{ 6 } : (event == "encourage" ? ska::Integer{ 5 } : (event == "weak" ? ska::Integer{ 3 } : ska::Integer{ 0 }))))));
	return static_cast<int>(std::clamp(call(m_bondFile, "gain", { Text(event) }, fallback), ska::Integer{ 0 }, ska::Integer{ 100 }));
}

unsigned int BattleRules::bondCallTime() {
	return static_cast<unsigned int>(std::clamp(call(m_bondFile, "callTime", {}, ska::Integer{ 2000 }), ska::Integer{ 500 }, ska::Integer{ 10000 }));
}

bool BattleRules::bondHolds(bool stunned, int health) {
	return callBool(m_bondFile, "holds", { ska::NodeValue{ stunned }, ska::NodeValue{ static_cast<ska::Integer>(health) } }, false);
}

int BattleRules::bondPower(bool perfect) {
	return static_cast<int>(std::max(ska::Integer{ 100 }, call(m_bondFile, "power", { ska::NodeValue{ perfect } }, perfect ? ska::Integer{ 300 } : ska::Integer{ 200 })));
}

bool BattleRules::clashCollides(const std::string& grade) {
	return callBool(m_clashFile, "collides", { Text(grade) }, grade != "leader" && grade != "alpha");
}

bool BattleRules::clashAnswers(const std::string& grade, int roll) {
	return callBool(m_clashFile, "answers", { Text(grade), ska::NodeValue{ static_cast<ska::Integer>(roll) } }, false);
}

int BattleRules::clashTurning(const std::string& grade) {
	return static_cast<int>(std::clamp(call(m_clashFile, "turning", { Text(grade) }, grade == "ordinary" ? ska::Integer{ 0 } : ska::Integer{ 50 }), ska::Integer{ 0 }, ska::Integer{ 100 }));
}

int BattleRules::dashAngle(int roll) {
	return static_cast<int>(std::clamp(call(m_dashFile, "angle", { ska::NodeValue{ static_cast<ska::Integer>(roll) } }, roll < 50 ? -ska::Integer{ 60 } : ska::Integer{ 60 }), -ska::Integer{ 180 }, ska::Integer{ 180 }));
}

unsigned int BattleRules::dashDelay(int roll, unsigned int window) {
	return static_cast<unsigned int>(std::clamp(call(m_dashFile, "delay", { ska::NodeValue{ static_cast<ska::Integer>(roll) }, ska::NodeValue{ static_cast<ska::Integer>(window) } },
		static_cast<ska::Integer>(window / 2)), ska::Integer{ 0 }, static_cast<ska::Integer>(window)));
}

bool BattleRules::opening(int age) {
	return callBool(m_clashFile, "opening", { ska::NodeValue{ static_cast<ska::Integer>(age) } }, age <= 80);
}

unsigned int BattleRules::turnCooldown() {
	return static_cast<unsigned int>(std::max(ska::Integer{ 0 }, call(m_clashFile, "cooldown", {}, ska::Integer{ 4000 })));
}

unsigned int BattleRules::closeWait(const unsigned int cooldown) {
	const auto own = static_cast<ska::Integer>(cooldown);
	return static_cast<unsigned int>(std::max(ska::Integer{ 0 }, call(m_rulesFile, "closeWait", { ska::NodeValue{ own } }, own * 3 / 4)));
}

std::string BattleRules::mark(const std::string& event, int value) {
	return callString(m_textsFile, "mark", { Text(event), ska::NodeValue{ static_cast<ska::Integer>(value) } }, "");
}

std::string BattleRules::statusMark(const std::string& status) {
	return callString(m_textsFile, "status", { Text(status) }, "");
}

std::string BattleRules::statMark(int stat, bool up) {
	return callString(m_textsFile, "statMark", { ska::NodeValue{ static_cast<ska::Integer>(stat) }, ska::NodeValue{ up } }, "");
}

std::string BattleRules::statChangeMessage(const std::string& name, int stat, int change, bool changed) {
	return callString(m_textsFile, "statChange", { Text(name), ska::NodeValue{ static_cast<ska::Integer>(stat) }, ska::NodeValue{ static_cast<ska::Integer>(change) }, ska::NodeValue{ changed } }, "");
}

std::string BattleRules::statusMessage(const std::string& name, const std::string& status) {
	return callString(m_textsFile, "statusGiven", { Text(name), Text(status) }, "");
}

std::string BattleRules::flinchMessage(const std::string& name) {
	return callString(m_textsFile, "flinched", { Text(name) }, "");
}

std::string BattleRules::guardMessage(const std::string& name) {
	return callString(m_textsFile, "guards", { Text(name) }, "");
}

std::string BattleRules::banner(const std::string& event) {
	return callString(m_textsFile, "banner", { Text(event) }, "");
}

std::string BattleRules::bondVerdict(bool perfect) {
	return callString(m_textsFile, "verdict", { ska::NodeValue{ perfect } }, "");
}

const std::string& BattleRules::itemKind(int item) {
	static const auto None = std::string{};
	auto found = m_itemKinds.find(item);
	if (found == m_itemKinds.end()) {
		try {
			// (Only what the script says is kept : asked again after a failure)
			found = m_itemKinds.emplace(item, m_vm.call<std::string>(m_itemsFile, "kind", { ska::NodeValue{ static_cast<ska::Integer>(item) } })).first;
		} catch (std::exception& e) {
			if (m_reported.insert(m_itemsFile + "kind").second) {
				SLOG_STATIC(ska::LogLevel::Error, BattleRules) << "Items : " << e.what();
			}
			return None;
		}
	}
	return found->second;
}

int BattleRules::itemHeal(int item, int hp, int maxHp) {
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_itemsFile, "heal", { ska::NodeValue{ static_cast<ska::Integer>(item) }, ska::NodeValue{ static_cast<ska::Integer>(hp) }, ska::NodeValue{ static_cast<ska::Integer>(maxHp) } }, ska::Integer{ 0 })));
}

int BattleRules::itemMaster(int item, int monster) {
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_itemsFile, "master", { ska::NodeValue{ static_cast<ska::Integer>(item) }, ska::NodeValue{ static_cast<ska::Integer>(monster) } }, ska::Integer{ 100 })));
}

int BattleRules::kneel(int monster, const std::string& grade) {
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_rulesFile, "kneel", { ska::NodeValue{ static_cast<ska::Integer>(monster) }, Text(grade) }, ska::Integer{ 0 })));
}

int BattleRules::itemBall(int item, const std::string& type1, const std::string& type2) {
	return static_cast<int>(std::max(ska::Integer{ 0 }, call(m_itemsFile, "ball", { ska::NodeValue{ static_cast<ska::Integer>(item) }, Text(type1), Text(type2) }, ska::Integer{ 100 })));
}
