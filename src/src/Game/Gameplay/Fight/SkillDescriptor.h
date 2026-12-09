#pragma once
#include <array>
#include <string>
#include "../Data/RawStatistics.h"

// The statistics changed in a battle (FighterComponent::stages ; [Effects] target_<stat>, self_<stat>) : the special ones are those of
// the special skills (BattleHit) ; the evasion, a chance that a hit on it misses (Data/Battle/stages.miniska evades)
enum FighterStat { StatAttack = 0, StatDefense = 1, StatSpeed = 2, StatSpeAttack = 3, StatSpeDefense = 4, StatEvasion = 5, StatCount = 6 };
// Their keys in the files of the skills, in that order
inline constexpr const char* StatKeys[StatCount] = { "attack", "defense", "speed", "spe_attack", "spe_defense", "evasion" };
using Stages = std::array<int, StatCount>;

// How a skill reaches : particles thrown towards the opponent, a lunge hitting in front, an area around the chromis, the
// Chromis itself, dashes of which the last one strikes ([Description] style_2 : Projectile, Contact, Area, Self, Dash)
enum class SkillKind { Projectile, Contact, Area, Self, Dash };

// The way the particles of a projectile go ([Particle] path) : straight at where it aimed ; falling from above onto the opponent
// (a lightning, icicles, stars : where it stood at the release, in the range) ; a ray (its trail at each update) ; a boomerang (it
// comes back at the end of its range, and hits on its way out and on its way back) ; bouncing on the ground (Bond de braise : drawn hopping)
enum class SkillPath { Straight, Fall, Beam, Boomerang, Bounce };

// How a dash skill goes ([Dash] style) : a rush on the ground ; a jump in an arc (leap : Pied bondissant, Piqué) ; a spin (roll : Roulade) ;
// under the ground, out of reach, then out under its opponent (burrow : Tunnel)
enum class DashStyle { Rush, Leap, Roll, Burrow };
// When a skill can be used ([Effects] when) : always ; only while its user sleeps (asleep : Ronflement, it can even then) ; only on a
// sleeping target (target_asleep : Mange-rêve) ; only as the first skill of its user in the battle (first : Bluff) ; only while its
// target prepares an attack (target_preparing : Coup Bas)
enum class SkillWhen { Always, Asleep, TargetAsleep, First, TargetPreparing };

// The picture of the earth a dash under the ground raises (Sprites/Fight : the mud)
constexpr int BurrowDustSprite = 44;

// A dash skill ([Dash]) : how many dashes (the last one strikes, the others place the chromis), their speed (pixels per
// second), the time of a dash and of the strike, the time to ask for the next one (else it goes by itself), the recovery
// after a strike that touched nothing (milliseconds)
struct DashDescriptor {
	int count = 2;
	float speed = 640.F;
	unsigned int duration = 160;
	unsigned int strikeDuration = 220;
	unsigned int window = 250;
	unsigned int missRecovery = 420;
	DashStyle style = DashStyle::Rush;
};

class SkillDescriptor {
public:

	std::string style1;
	std::string style2;
	std::string description;
	std::string name;
	std::string type;
	std::string context;
	int id = 0;

	RawStatistics<int> buffAlly;
	RawStatistics<int> buffEnemy;
	int alterAlly = 0;
	int alterEnemy = 0;

	float speed = 0;
	int particleNumber = 0;
	unsigned int cooldown = 0;
	int range = 0;
	int knockback = 0;
	int noise = 0;
	float amplitude = 0;
	SkillPath path = SkillPath::Straight;
	// Its particles one after the other on the same line, so many pixels apart ([Particle] spacing : a salvo), or fanned
	// out on so many degrees ([Particle] spread)
	int spacing = 0;
	int spread = 0;
	// Power of the skill ([Particle] damage), for the damage rule
	int power = 0;
	// Special skill ([Description] class=Speciale) : the special statistics are used
	bool special = false;
	// A contact skill (style Contact, ex : Charge) : the chromis lunges and hits what is in its range, in front of it.
	// Else the skill throws its particles (style Projectile)
	bool contact = false;
	SkillKind kind = SkillKind::Projectile;
	// A close one (a hit, a dash, a blow around it) : using one makes the others wait (BattleRules::closeWait)
	bool close() const {
		return kind == SkillKind::Contact || kind == SkillKind::Dash || (kind == SkillKind::Area && hurts());
	}
	DashDescriptor dash;
	// Effects ([Effects]) : changes of the statistics of the target and of the chromis (attack, defense, speed : -3 to 3),
	// a status given to the target ("poison", "burn", "paralysis", "sleep", "leech", "flinch") or to the chromis ("guard")
	// with a chance (percents), their duration (milliseconds), a fixed damage instead of the damage rule ; the changes of the
	// statistics with a chance of their own (stage_chance, percents : 100 by default, a hit that may lower the defense)
	Stages targetStages{};
	Stages selfStages{};
	int stageChance = 100;
	std::string status;
	int statusChance = 100;
	unsigned int effectDuration = 6000;
	int fixedDamage = 0;
	// Its damage by a quantity instead of the damage rule ([Effects] damage_by : "level" the level of its user, Projection ; "endeavor"
	// its target brought down to the hit points of its user, Effort ; "ohko" a K.O. at once by a chance, Guillotine : Data/Battle/rules.miniska
	// damageBy, knocksOut)
	std::string damageBy;
	// It hurts (a power, a fixed damage, a damage by a quantity) : else a skill of statistics, of status
	bool hurts() const { return power > 0 || fixedDamage > 0 || !damageBy.empty(); }
	// A stance so many ms ([Effects] riposte : Riposte ; Voile reflet, special) : the next hit of its class taken is sent back (rules.miniska riposte)
	unsigned int riposte = 0;
	// It stocks its force ([Effects] stockpile : Stockage, up to rules.miniska stockpileMost) ; spent by Relâche (boost=stockpile : the power)
	// and Avale ([Effects] swallow : it heals, rules.miniska swallowPercent)
	bool stockpile = false;
	bool swallow = false;
	// It heals its user ([Effects] heal : percents of its hit points, Soin, Œuf réconfortant ; heal_by : by the season of the region, "sun" Synthèse,
	// "moon" Clair de lune, rules.miniska healBy), cures its status (cure : Régénération, Aromathérapie), both then sleeps (rest : Repos, its
	// sleep the duration) ; roots it, healing it a little every second so many ms (root : Racines, rules.miniska rootHeal)
	int heal = 0;
	std::string healBy;
	bool cure = false;
	bool rest = false;
	unsigned int root = 0;
	// Its protections, so many ms ([Effects]) : a hit leaves it one hit point at least (endure : Ténacité) ; its statistics cannot be lowered
	// (mist : Brume) ; no status lands on it (safeguard : Rune gardienne). Its target blown back so many pixels (push : Hurlement) ; the
	// statistics of every fighter as they were (haze : Buée Noire) ; it leaves the battle (teleport : Téléport, BattleStage::teleported)
	unsigned int endure = 0;
	unsigned int mist = 0;
	unsigned int safeguard = 0;
	int push = 0;
	bool haze = false;
	bool teleport = false;
	// A skill that heals or cures its user : used when it is worth it (rules.miniska healWorth)
	bool mends() const { return heal > 0 || !healBy.empty() || cure || rest || root > 0; }
	// What it costs or gives back to its user ([Effects], percents) : a share of the damage dealt heals it (drain : Sève puisée) or
	// hurts it (recoil : Damoclès) ; a share of its hit points lost when it goes (cost : Explosion, 100 : it faints) or when it touches
	// nothing (miss_cost : Pied bondissant) ; it leaves its target one hit point (spare : Coup retenu) ; it goes through a guard
	// (pierce_guard : Feinte)
	int drain = 0;
	int recoil = 0;
	int cost = 0;
	int missCost = 0;
	bool spare = false;
	bool pierceGuard = false;
	// A contact that hits several times ([Particle] hits : Double coup de pied ; "2-5" : so many by a die, Furie), the power shared by the
	// hits (hits : their mean)
	int hits = 1;
	int hitsMin = 1;
	int hitsMax = 1;
	// The moment changes it ([Effects]) : when it can be used (when) ; its power by a condition (boost : "hurt" its user hurt just before,
	// Vendetta ; "target_hurt" its target, Assurance ; "fleeing" its target got away, Poursuite ; "holding" its target holds something,
	// Sabotage ; "speed" by the speeds, Boule d'étincelles : Data/Battle/rules.miniska powerPercent) ; stronger each time in a row it lands
	// (chain : so many times at most, Taillade, Roulade) ; a hit taken raises the attack of its user for its duration (rage : so many times at most a use, Frénésie) ;
	// its user goes on with it 1 to "rampage" times more, then is confused (Mania, Colère) ; it strikes so many ms later (delay :
	// Prescience, its particles fall onto the target then) ; it scatters coins (coins : Jackpot) ; it takes an item (steal : Implore) ;
	// sand in the eyes of its target, its aim wavers, so many ms (blind : Jet de Sable)
	SkillWhen when = SkillWhen::Always;
	std::string boost;
	int chain = 0;
	int rage = 0;
	int rampage = 0;
	unsigned int delay = 0;
	bool coins = false;
	bool steal = false;
	unsigned int blind = 0;
	// A contact skill shows its sprite where it hits ([Particle] show_sprite, 1 by default)
	bool showSprite = true;
	// A heavy one ([Stats] weight=heavy) : long to prepare, strong ; two of them that meet make a clash
	bool heavy = false;
	// A delayed one ([Stats] hold, ms) : it holds its blow after its startup, shown (a dodge on reflex comes too early)
	unsigned int hold = 0;
	// Milliseconds before the skill goes (the chromis prepares it) and after it (the chromis recovers) : it cannot move,
	// it can be hit ([Stats] startup, recovery)
	unsigned int startup = 0;
	unsigned int recovery = 0;
};
