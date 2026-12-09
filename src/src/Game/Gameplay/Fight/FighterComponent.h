#pragma once
#include <array>
#include <string>
#include "Core/ECS/Component.h"
#include "Core/ECS/ECSDefines.h"
#include "Core/Point.h"
#include "SkillDescriptor.h"

// A status : it hurts over time (poison, burn : its attack is halved too, leech : it heals the one who gave it), it slows
// down and sometimes fails its skills (paralysis), it cannot act until it is hit or wakes up (sleep), or the ice melts or breaks
// (freeze), it fails its skills sometimes and hurts itself (confusion), it is held, cannot walk and hurts (bind)
enum class FighterStatus { None, Poison, Burn, Paralysis, Sleep, Leech, Freeze, Confusion, Bind };

// (The statistics changed in a battle : FighterStat, SkillDescriptor.h)

// The multiplier of a statistic changed in a battle : the rules, Data/Battle/stages.miniska (BattleRules::stageMultiplier)

// What a fighter does now, decided by the battle AI (script) or by the player (keys)
enum class FighterIntent {
	Hold = 0,
	Approach = 1,
	Retreat = 2,
	SidestepLeft = 3,
	SidestepRight = 4
};

// A dash skill going on (SkillKind::Dash) : a dash to place itself (Move), the time to ask for the next one (Wait), the
// dash that hits (Strike). BattleSystem runs it, FighterSystem moves the chromis
struct DashAttack {
	enum class Phase { None, Move, Wait, Strike };
	Phase phase = Phase::None;
	// The skill used (its index), the dashes left after this one
	int skill = -1;
	int next = 0;
	// Milliseconds left in this phase
	unsigned int left = 0;
	// The next dash asked by the keys ; the direction of the dash to be chosen (FighterSystem)
	bool again = false;
	bool aim = false;
	// The AI : the angle of its dashes to place itself (degrees from its opponent), when it asks for the next one
	// (milliseconds in the Wait) : rolled by the battle
	int angle = 0;
	unsigned int delay = 0;
	// Pixels per second, towards "direction"
	float speed = 0.F;
	ska::Point<float> direction;
	// Milliseconds before its next afterimage
	unsigned int ghost = 0;
	// How it goes (its skill's), the milliseconds of this dash (its arc, its spin)
	DashStyle style = DashStyle::Rush;
	unsigned int length = 0;

	bool active() const { return phase != Phase::None; }
	bool moving() const { return (phase == Phase::Move || phase == Phase::Strike) && left > 0; }
};

// A chromis fighting in a battle (with its BattleComponent, its statistics) : who it fights, who plays it, what it does
// now (an attack, a stun...). Added when the battle starts, removed when it ends (StateFight).
class FighterComponent {
public:
	// Its side : 0 the player, 1 the wild chromis. It fights the nearest fighter of the other side still standing
	int team = 0;
	ska::EntityId opponent = 0;
	// On the water : its lower body is in it, or it hovers over it
	bool swims = false;
	bool hovers = false;
	// Played by the player (keys), else by the battle AI
	bool player = false;
	bool controlledByAI = false;
	// K.O. : it does not fight anymore (it sinks and disappears), since "knockedOutTime" milliseconds
	bool knockedOut = false;
	unsigned int knockedOutTime = 0;
	// It comes out of its capture item : milliseconds since (it grows out of the light ; AppearDuration : done)
	unsigned int appear = AppearDuration;
	static constexpr unsigned int AppearDuration = 420;
	// Recalled in its capture item at the end of the battle : milliseconds since (it turns red and shrinks, then it is not
	// drawn anymore), -1 : not recalled
	int recall = -1;
	static constexpr int RecallDuration = 450;
	// A wild chromis in a capture item thrown by the trainer (it shrinks in it : "recall") : it does not fight, it cannot be
	// hit, until it breaks free (it comes out : "appear") or it is captured ("captured", with "knockedOut" : out of the
	// battle, it joined the team of the player)
	bool inVessel = false;
	bool captured = false;

	// The AI against an obstacle : since when it wants to move and does not (ms, where it was), the detour it makes (ms left, its side, how many)
	ska::Point<float> heldAt;
	unsigned int held = 0;
	unsigned int detour = 0;
	int detours = 0;

	FighterIntent intent = FighterIntent::Hold;
	// Battle time of its next AI decision
	unsigned long nextDecision = 0;
	// Battle time of the last use of each skill (0 : never used) : the cooldowns
	std::array<unsigned long, 4> lastUses {};
	// After a close skill, the other ones wait (battle times : since, until)
	unsigned long closeSince = 0;
	unsigned long closeUntil = 0;

	// Milliseconds left : stunned after a hit (no control), white flash
	unsigned int stun = 0;
	// Milliseconds left before it can flinch again (a flinch is not chained : BattleRules::statusImmunity)
	unsigned int flinchGuard = 0;
	// A skill unleashed by the bond with its trainer : its hits deal "bondPower" percents of their damage for "bondTime"
	// milliseconds more (BondSystem)
	unsigned int bondTime = 0;
	int bondPower = 100;
	// An unleashed hit : it cannot be interrupted
	bool armored = false;
	// The attack that goes touched something (a miss leaves it open)
	bool landed = false;
	// A wild chromis : the habit of its species ("" : not asked yet), its attacks since its last breath, the breath it
	// catches (ms left), the battle times of its last setup and dodge
	std::string habit;
	int inRow = 0;
	unsigned int rest = 0;
	unsigned long lastSetup = 0;
	unsigned long lastDodge = 0;
	unsigned int flash = 0;
	// An attack : the startup (the chromis prepares it), the lunge of a contact skill (it hits), the recovery. The
	// Chromis cannot move during all of it, it can be hit (a hit during the startup cancels the attack)
	unsigned int windUp = 0;
	unsigned int windUpDuration = 0;
	unsigned int lunge = 0;
	unsigned int recovery = 0;
	unsigned int recoveryDuration = 0;
	// Stretch when a projectile goes
	unsigned int release = 0;
	// The skill used at the end of the startup (-1 : none), towards its opponent when it started
	int pendingSkill = -1;
	bool contactAttack = false;
	// A contact of several hits going on : the hits left, milliseconds to the next one, its skill
	int comboLeft = 0;
	unsigned int comboNext = 0;
	int comboSkill = -1;
	ska::Point<float> attackDirection;
	// It used a skill already in this battle (Bluff : only the first)
	bool acted = false;
	// Milliseconds since it was last hurt (Vendetta, Assurance : stronger just after)
	static constexpr unsigned int NoHurt = 100000;
	unsigned int sinceHurt = NoHurt;
	// The distance to its opponent as it began its attack ; its opponent got away meanwhile (Poursuite)
	float aimDistance = 0.F;
	bool chasing = false;
	// A skill stronger each time in a row it lands (Taillade, Roulade) : its slot, the times in a row before, it landed this time
	int chainSlot = -1;
	int chain = 0;
	bool chainLanded = false;
	// Frénésie : a hit taken raises its attack, milliseconds left, the raises left
	unsigned int rage = 0;
	int rageRises = 0;
	// A rampage (Mania, Colère) : its skill, the times left it goes on with it (then it is confused), -1 : none
	int rampageSlot = -1;
	int rampageLeft = 0;
	// Sand in its eyes : milliseconds left (its aim wavers), the blow it prepares misses
	unsigned int blind = 0;
	bool blindMiss = false;
	// Its item was taken (Implore : once)
	bool snatched = false;
	// Pushed back after a hit (pixels per second), applied when the hit stop ends, then slowed down
	ska::Point<float> knockback;

	// Its statistics changed by skills (stages, see FighterStat), and the time left of each change
	Stages stages{};
	// A boss : its second phase began (at half of its hit points : enraged, its attack and its speed raised)
	bool enraged = false;
	// It kneels instead of being K.O. (Data/Battle/rules.miniska kneel), its last hit point left, milliseconds left ; -1 : not yet, 0 : it did
	int kneel = -1;
	// The factors of the stages (Data/Battle/stages.miniska), asked when a stage changes : read by the hits and the
	// speed (every frame)
	std::array<float, StatCount> stageMultipliers{ 1.F, 1.F, 1.F, 1.F, 1.F, 1.F };
	std::array<unsigned int, StatCount> stageTime{};
	// A statistic just changed : arrows over it, a tint (up : red rising, down : blue falling, as in the first games),
	// milliseconds left (real time : shown during a clash too)
	unsigned int statChange = 0;
	bool statChangeUp = false;
	static constexpr unsigned int StatChangeDuration = 1000;
	// Its status just landed (or hurt it) : its animation is stronger, milliseconds left (real time)
	unsigned int statusBurst = 0;
	static constexpr unsigned int StatusBurstDuration = 900;
	// Its status, the time it lasts, the time until it hurts again, the fighter who gave it (leech)
	FighterStatus status = FighterStatus::None;
	unsigned int statusTime = 0;
	unsigned int statusTick = 0;
	ska::EntityId statusSource = 0;
	// The rules of its status (Data/Battle/status.miniska), asked when it lands : every statusTickPeriod milliseconds it
	// loses statusDamage hit points (statusLeech : they heal its source), its speed in percents
	unsigned int statusTickPeriod = 0;
	int statusDamage = 0;
	bool statusLeech = false;
	int statusSpeed = 100;
	// The status is over : no status, no effect
	void clearStatus() {
		status = FighterStatus::None;
		statusTime = 0;
		statusTickPeriod = 0;
		statusDamage = 0;
		statusLeech = false;
		statusSpeed = 100;
	}
	// Protected (Abri) : the hits do nothing
	unsigned int guard = 0;
	// Its stance (Riposte, Voile reflet : ms left ; special, of the special hits) : the next hit of that class taken is sent back
	unsigned int riposte = 0;
	bool riposteSpecial = false;
	// Its force stocked (Stockage : Relâche, Avale spend it)
	int stockpile = 0;
	// Rooted (Racines) : ms left, the next heal
	unsigned int root = 0;
	unsigned int rootTick = 0;
	static constexpr unsigned int RootPeriod = 1000;
	// Its protections, ms left : a hit leaves it a hit point (Ténacité), its statistics cannot be lowered (Brume), no status (Rune gardienne)
	unsigned int endure = 0;
	unsigned int mist = 0;
	unsigned int safeguard = 0;
	// The dodge : a short dash, then a delay before the next one ("invulnerable" : nothing touches it)
	unsigned int dash = 0;
	unsigned int invulnerable = 0;
	// After the dash it stands a moment ; its souffle : the pips spent, the time the next one has been coming back
	unsigned int dashRecovery = 0;
	int spentPips = 0;
	unsigned int pipRefill = 0;
	unsigned int dashCooldown = 0;
	ska::Point<float> dashDirection;
	// Its last dodge : where it started (its position), how long ago (milliseconds) ; what it got out of since, once
	static constexpr unsigned int NoDash = 100000;
	ska::Point<float> dashFrom;
	unsigned int dashAge = NoDash;
	bool slipped = false;
	int slips = 0;
	bool dodgeRequested = false;
	DashAttack dashAttack;
	// The attack of an opponent the AI already thought about dodging (its startup)
	ska::EntityId dodgeChecked = 0;

	// Hit points shown by its bar : they follow the real ones with a delay (the lost part stays visible a moment)
	float shownHp = 0.F;
	unsigned int hpDelay = 0;
	// The bar shakes after a hit
	unsigned int barShake = 0;
	// Time spent outside of the arena (leaving it for 1 s : the player flees)
	unsigned int outside = 0;
	// It walks against the edge of an arena it cannot leave (no fleeing) : milliseconds left to show it
	unsigned int heldIn = 0;
	// Its last position out of the walls (a fast push can cross the outline of a wall : it goes back there)
	ska::Point<float> lastFree;
	bool hasLastFree = false;

	// Busy with an attack (startup, lunge, recovery) or stunned : it cannot move nor attack
	bool busy() const { return busyAwake() || stopped(); }
	// Busy but for its sleep (Ronflement can be used asleep)
	bool busyAwake() const { return knockedOut || inVessel || stun > 0 || windUp > 0 || lunge > 0 || recovery > 0 || dash > 0 || dashRecovery > 0 || dashAttack.active(); }
	// Asleep or frozen : it cannot act at all
	bool stopped() const { return status == FighterStatus::Sleep || status == FighterStatus::Freeze; }
};

SKA_DECLARE_COMPONENT(FighterComponent);
