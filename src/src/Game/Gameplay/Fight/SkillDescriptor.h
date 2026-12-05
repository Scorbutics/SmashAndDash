#pragma once
#include <array>
#include <string>
#include "../Data/RawStatistics.h"

// How a skill reaches : particles thrown towards the opponent, a lunge hitting in front, an area around the Pokemon, the
// Pokemon itself, dashes of which the last one strikes ([Description] style_2 : Projectile, Contact, Area, Self, Dash)
enum class SkillKind { Projectile, Contact, Area, Self, Dash };

// The way the particles of a projectile go ([Particle] path) : straight at where it aimed ; falling from above onto the opponent
// (a lightning, icicles, stars : where it stood at the release, in the range) ; a ray (its trail at each update) ; a boomerang (it
// comes back at the end of its range, and hits on its way out and on its way back) ; bouncing on the ground (Rebondifeu : drawn hopping)
enum class SkillPath { Straight, Fall, Beam, Boomerang, Bounce };

// How a dash skill goes ([Dash] style) : a rush on the ground ; a jump in an arc (leap : Pied Sauté, Piqué) ; a spin (roll : Roulade) ;
// under the ground, out of reach, then out under its opponent (burrow : Tunnel)
enum class DashStyle { Rush, Leap, Roll, Burrow };
// The picture of the earth a dash under the ground raises (Sprites/Fight : the mud)
constexpr int BurrowDustSprite = 44;

// A dash skill ([Dash]) : how many dashes (the last one strikes, the others place the Pokemon), their speed (pixels per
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
	// A contact skill (style Contact, ex : Charge) : the Pokemon lunges and hits what is in its range, in front of it.
	// Else the skill throws its particles (style Projectile)
	bool contact = false;
	SkillKind kind = SkillKind::Projectile;
	// A close one (a hit, a dash, a blow around it) : using one makes the others wait (BattleRules::closeWait)
	bool close() const {
		return kind == SkillKind::Contact || kind == SkillKind::Dash || (kind == SkillKind::Area && power > 0);
	}
	DashDescriptor dash;
	// Effects ([Effects]) : changes of the statistics of the target and of the Pokemon (attack, defense, speed : -3 to 3),
	// a status given to the target ("poison", "burn", "paralysis", "sleep", "leech", "flinch") or to the Pokemon ("guard")
	// with a chance (percents), their duration (milliseconds), a fixed damage instead of the damage rule ; the changes of the
	// statistics with a chance of their own (stage_chance, percents : 100 by default, a hit that may lower the defense)
	std::array<int, 3> targetStages{};
	std::array<int, 3> selfStages{};
	int stageChance = 100;
	std::string status;
	int statusChance = 100;
	unsigned int effectDuration = 6000;
	int fixedDamage = 0;
	// What it costs or gives back to its user ([Effects], percents) : a share of the damage dealt heals it (drain : Méga-Sangsue) or
	// hurts it (recoil : Damoclès) ; a share of its hit points lost when it goes (cost : Explosion, 100 : it faints) or when it touches
	// nothing (miss_cost : Pied Sauté) ; it leaves its target one hit point (spare : Faux-Chage) ; it goes through a guard
	// (pierce_guard : Feinte)
	int drain = 0;
	int recoil = 0;
	int cost = 0;
	int missCost = 0;
	bool spare = false;
	bool pierceGuard = false;
	// A contact that hits several times ([Particle] hits : Double Pied, Furie), the power shared by the hits
	int hits = 1;
	// A contact skill shows its sprite where it hits ([Particle] show_sprite, 1 by default)
	bool showSprite = true;
	// A heavy one ([Stats] weight=heavy) : long to prepare, strong ; two of them that meet make a clash
	bool heavy = false;
	// A delayed one ([Stats] hold, ms) : it holds its blow after its startup, shown (a dodge on reflex comes too early)
	unsigned int hold = 0;
	// Milliseconds before the skill goes (the Pokemon prepares it) and after it (the Pokemon recovers) : it cannot move,
	// it can be hit ([Stats] startup, recovery)
	unsigned int startup = 0;
	unsigned int recovery = 0;
};
