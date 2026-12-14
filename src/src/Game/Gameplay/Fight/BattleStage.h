#pragma once
#include <algorithm>
#include <functional>
#include <utility>
#include <optional>
#include <array>
#include <cstdint>
#include <string>
#include <vector>
#include "Core/ECS/ECSDefines.h"
#include "Core/Point.h"
#include "Core/Rectangle.h"
#include "SkillDescriptor.h"

namespace ska {
	class CameraSystem;
}

enum class BattlePhase {
	// The fighters appear (dialog, capture item)
	Intro,
	// The step "start" of the battle runs (Data/Battle/steps.miniska) : the fighters wait in the arena
	Starting,
	Fight,
	// A fighter is K.O. : slow motion, then the end of the battle
	KnockOut,
	// The player left the arena (a wild chromis) : the battle ends
	Fled,
	// The end of the battle : the chromis of the player goes back in its capture item, the experience won, the camera goes
	// back to the trainer (the step "outro" : its dialogs)
	Outro,
	Over
};

// The sounds of a battle (BattleSounds)
enum class BattleSound {
	Cast, Hit, StrongHit, Guard, Status, Dash, KnockOut,
	// The clash (ClashSystem) : the impact, the zoom, the tiles that break, the screen "VS", the battleground rebuilt, the
	// rounds, the attacks, the K.O., the menu
	ClashImpact, ClashWoosh, ClashShatter, ClashVersus, ClashSwoosh, ClashLand, ClashRound, ClashShine, ClashAttack, ClashHit,
	ClashKnockOut, ClashCursor, ClashSelect,
	// A capture item in a clash : thrown, the chromis goes in, it drops, it shakes, caught, it breaks free
	BallThrow, VesselIn, VesselDrop, BallShake, BallCaught, BallOpen,
	// A battle starts (the encounter) ; the bond (BondSystem) : the cut-in, the ring that closes, a perfect press, the skill
	// that goes
	Encounter, BondStart, BondCharge, BondPerfect, BondRelease,
	// A statistic rises, falls (Sounds/battle_stat_up.wav, battle_stat_down.wav : tools/assets/battle_sounds.py)
	StatUp, StatDown,
	// The cast of a skill by its type (Sounds/cast_<type>.wav : tools/assets/sfx.py ; missing : Cast) ; a hit super effective, not
	// very ; a dodge ; a heal ; the player flees ; the bar of the experience fills ; a status given (missing : Status)
	CastNormal, CastFire, CastWater, CastElectric, CastGrass, CastIce, CastFighting, CastPoison, CastGround, CastFlying, CastPsychic,
	CastBug, CastRock, CastGhost, CastDragon, CastSteel, CastDark,
	Super, Weak, Dodge, Heal, Flee, Experience,
	StatusBurn, StatusPoison, StatusSleep, StatusParalysis, StatusFreeze, StatusConfusion,
	Count
};

// The cast of a skill of this type (its name in Data/Types : Feu, Eau...)
BattleSound CastSound(const std::string& type);
// A status given (StatusKey : burn, poison...)
BattleSound StatusSound(const std::string& status);

// A feedback drawn over the battle (in the world) : damage numbers, impacts
struct BattleMark {
	// Slash : the sprite of a contact skill where it hits ; Trail : where a projectile passed ("value" : the id of the
	// sprite of the skill) ; Text : a word over a fighter ("value" : 0 neutral, 1 good for it, 2 bad for it) ; Wave : an
	// area skill ("value" : its radius) ; Ghost : an afterimage of a chromis dashing ("value" : its entity, "position" :
	// where its center was)
	enum class Kind { Damage, Impact, Slash, Trail, Text, Wave, Ghost };
	Kind kind = Kind::Impact;
	ska::Point<float> position;
	int value = 0;
	unsigned int age = 0;
	bool onPlayer = false;
	// A trail of a ray (SkillPath::Beam) : it does not shrink, a line of light
	bool ray = false;
	std::string text;
};

// The end of a battle as the interface shows it (BattlePhase::Outro) : the experience won by the chromis of the player,
// its level and its progress towards the next one before and after (0 .. 1)
struct BattleOutro {
	std::string creature;
	int experience = 0;
	int levelBefore = 1;
	int levelAfter = 1;
	float progressBefore = 0.F;
	float progressAfter = 0.F;
	// The screen was gray (a K.O.) : it comes back to its colors
	bool fromKnockOut = false;
};

// The item of the trainer in a battle (TrainerItemSystem) : the item chosen among those of the bag usable in a battle
// (-1 : none), its name, its amount, the cooldown left (1 : just used .. 0 : ready)
struct BattleItemSlot {
	int item = -1;
	std::string name;
	int amount = 0;
	float cooldown = 0.F;
};

// Something that happened in a battle, for the trainer who comments it (TrainerCoachSystem, Data/Battle/lines.miniska) :
// "hit", "super", "weak" (the chromis of the player touches), "hurt" (it is hit), "potion", "capture" (an item : its name)
struct BattleCue {
	std::string event;
	std::string detail;
};

// The skill unleashed by the bond between the trainer and its chromis (BondSystem) : a cinematic. The battle stops, black
// bars, the trainer calls the skill, the camera closes on the chromis, a ring closes on it (pressed when it closes : a
// perfect timing), then the skill goes. Its times (real time, ms) :
struct BondCinematic {
	static constexpr unsigned int RingStart = 650;
	static constexpr unsigned int RingClose = 1350;
	// A press this long around the closing of the ring is perfect
	static constexpr unsigned int PerfectWindow = 160;
	static constexpr unsigned int Release = 1450;
	static constexpr unsigned int Duration = 1900;
	bool active = false;
	unsigned int time = 0;
	ska::EntityId user = 0;
	std::string creature;
	std::string skill;
	std::string line;
	// The player pressed (once : too early, it is not perfect), at this time ; the timing was perfect
	bool pressed = false;
	unsigned int pressedAt = 0;
	bool perfect = false;
	// What is written under the ring once pressed
	std::string verdict;
	bool released = false;
};

// The evolution of a chromis of the team at the end of a battle (Battle.evolve, the outro of Data/Battle/steps.miniska),
// drawn over the battle by GUIBattle as in the first games : the light gathers on it, it turns white, the two forms
// alternate faster and faster, a white flash, the new form. Its times (real time, ms) :
struct BattleEvolution {
	static constexpr unsigned int Glow = 900;
	static constexpr unsigned int Morph = 1500;
	static constexpr unsigned int Flash = 5200;
	static constexpr unsigned int Reveal = 5600;
	static constexpr unsigned int Duration = 7000;
	bool active = false;
	unsigned int time = 0;
	// The species before and after (Data/Monsters, Sprites/Charsets)
	int from = 0;
	int to = 0;
};

// What an effect of a skill did in a turn, for the script of the turn (Clash.effect...) : "stat", "status", "flinch",
// "guard" ; the side of the fighter (0 the player, 1 the opponent)
struct TurnEffect {
	std::string kind;
	int side = 0;
	int stat = 0;
	int change = 0;
	bool changed = true;
	std::string status;
};

// The land far away behind a clash : two ranges (Hills .. Sea), or walls up to the top of the screen (Cave .. Workshop)
enum class FarLand { None, Hills, Forest, Peaks, Dunes, Sea, Cave, Room, Hollow, Furnace, Workshop };
// Their names in the scripts (Clash.land), in that order
inline constexpr std::array<const char*, 11> FarLandNames = { "", "hills", "forest", "peaks", "dunes", "sea", "cave", "room", "hollow", "furnace", "workshop" };

// What is behind the battleground of a turn, as its script asks it (Data/Battle/backdrop.miniska : the place, the season) ;
// the colours "#rrggbb" or "#rrggbbaa"
struct TurnBackdrop {
	std::array<std::uint8_t, 4> skyTop{ 150, 190, 196, 255 };
	std::array<std::uint8_t, 4> skyHorizon{ 246, 234, 204, 255 };
	// The sun (or the moon) : its size and its height above the horizon, parts of the screen height (size 0 : none)
	std::array<std::uint8_t, 4> sun{ 214, 96, 70, 215 };
	float sunSize = 0.12F;
	float sunHeight = 0.09F;
	// The land far away ; its far and near washes, what is on its tops (snow, foam, light)
	FarLand land = FarLand::None;
	std::array<std::uint8_t, 4> far{ 0, 0, 0, 0 };
	std::array<std::uint8_t, 4> near{ 0, 0, 0, 0 };
	std::array<std::uint8_t, 4> crest{ 0, 0, 0, 0 };
	// What drifts in the air : "petals", "leaves", "snow", "motes", "clouds", "" nothing
	std::string air = "clouds";
	std::array<std::uint8_t, 4> airColor{ 246, 238, 214, 150 };
};

// A turn as in a cross-over of the classic battles and the fighting games, over the real time battle : the battle stops, the
// camera dives on the two chromis, the map around them breaks tile by tile, a screen "VS", a battleground is rebuilt from
// those tiles (seen from behind the chromis of the player, the opponent in front of it), then rounds as in the first games.
// Then the tiles go back, the real time goes on. Its script (Data/Battle/turn.miniska) gives the orders (game.clash),
// ClashSystem plays them, ClashArena draws them, the script draws the interface (a screen). Its times are real time (ms).
struct BattleTurn {
	enum class Kind { None, Clash };
	enum class Step { Impact, Zoom, Shatter, Versus, Rebuild, Round, Menu, Acting, RoundEnd, KnockOut, Return };
	static constexpr unsigned int ImpactDuration = 500;
	static constexpr unsigned int ZoomDuration = 650;
	static constexpr unsigned int ShatterDuration = 900;
	static constexpr unsigned int VersusDuration = 1500;
	static constexpr unsigned int RebuildDuration = 1100;
	// "ROUND 1", then "FIGHT !"
	static constexpr unsigned int RoundDuration = 1400;
	static constexpr unsigned int FightAt = 750;
	// An action : the wind up, the hit, then the next one
	static constexpr unsigned int HitDelay = 700;
	static constexpr unsigned int ActionDuration = 1600;
	static constexpr unsigned int KnockOutDuration = 2000;
	static constexpr unsigned int ReturnDuration = 1000;
	// The battleground is shown from the step Versus to the step Return
	bool arena() const { return active() && step != Step::Impact && step != Step::Zoom && step != Step::Shatter; }

	Kind kind = Kind::None;
	Step step = Step::Impact;
	// A number for each turn (the drawing keeps the tiles of a turn)
	unsigned int id = 0;
	// Time in the step, since the start (real time, ms)
	unsigned int time = 0;
	unsigned int total = 0;
	int round = 1;
	int rounds = 3;
	ska::EntityId player = 0;
	ska::EntityId opponent = 0;
	// Between the two chromis (world pixels) : the camera dives there, the tiles around it make the battleground
	ska::Point<float> center;
	std::string creature;
	std::string opponentName;
	// The action played : who, on whom, the skill (its sprite : Sprites/Fight/<id>.png), its hit (the damage, since when)
	ska::EntityId attacker = 0;
	ska::EntityId target = 0;
	int skillSprite = -1;
	bool contact = false;
	bool hit = false;
	unsigned int hitAge = 0;
	int damage = 0;
	// The opponent held at its floor (BattleStage::clashFloor) : it breaks free of the clash (the script leaves : Clash.escaped)
	bool escaped = false;
	// The action played is an item of the bag (-1 : a skill) : a healing item (the hit points given), a capture item thrown at
	// the opponent (its shakes, caught). The vessel : it flies, the chromis goes in, the vessel drops, then each shake
	int item = -1;
	int healed = 0;
	bool vessel = false;
	int shakes = 0;
	bool caught = false;
	static constexpr unsigned int VesselFlight = 550;
	static constexpr unsigned int VesselIn = 900;
	static constexpr unsigned int VesselDrop = 1250;
	static constexpr unsigned int ShakeTime = 700;
	// The vessel has shaken : caught, or it breaks free
	unsigned int vesselEnd() const { return VesselDrop + static_cast<unsigned int>(shakes) * ShakeTime + 350; }
	// The action played is its status hurting the target (poison, burn, leech : at the end of a round) : no attack, a
	// small hit
	bool tick = false;
	// The hits in a row of the chromis of the player ("2 COUPS !")
	int combo = 0;
	// The speed of the actions (the chain : faster ; an item keeps its time)
	float speed = 1.F;
	// The chromis K.O. in the turn, what is written then
	ska::EntityId knockedOut = 0;
	std::string knockOutLine;

	// The order of the script : given (a new serial), "busy" until the part it waits for is played
	enum class Order { None, Intro, Round, Menu, Act, Settle, Hurt, Item, Wear, KnockOut, Leave };
	struct Command {
		Order order = Order::None;
		int side = 0;
		// A skill, an item, a round and their number, the time that passes
		int value = 0;
		int other = 0;
		std::string text;
	};
	Command command;
	unsigned int serial = 0;
	unsigned int taken = 0;
	bool busy = false;
	TurnBackdrop backdrop;
	// The time the action played lasts
	unsigned int length = ActionDuration;
	// What the orders gave : the effectiveness of the hit (percents), whether it hit a protected creature, whether the skill
	// takes hit points, its effects ; what an item did ("healed", "none", "caught", "free") ; what wore off on each side
	int effectiveness = 100;
	bool guarded = false;
	bool damaging = false;
	std::vector<TurnEffect> effects;
	std::string result;
	std::array<std::vector<std::string>, 2> worn;
	bool active() const { return kind != Kind::None; }
};

// The dodge of the chromis (Data/Battle/dodge.miniska, asked as a battle starts) : its souffle (the pips, the milliseconds
// for one to come back), the dash (its time, how long it cannot be hit at its start, how long it stands after, the least
// time to the next one)
struct DodgeRules {
	int pips = 2;
	unsigned int refill = 3000;
	unsigned int distance = 75;
	unsigned int duration = 120;
	unsigned int invulnerable = 0;
	unsigned int recovery = 0;
	unsigned int cooldown = 600;
	// Added to the startup of the attacks of the opponent ; the pips kept by the loser of a clash
	unsigned int warning = 200;
	int beaten = 1;
};

// An attack a dodge got out of (or went through) : who, whom, how long after its dash started (ClashSystem : an opening)
struct PassedAttack {
	ska::EntityId attacker = 0;
	ska::EntityId target = 0;
	unsigned int age = 0;
};

// Switching (Data/Battle/switch.miniska, asked as a battle starts) : from a switch to the next one, how long the choice
// waits, how long the one coming in appears (ms)
struct SwitchRules {
	unsigned int cooldown = 8000;
	unsigned int choice = 2500;
	unsigned int appear = 420;
};

// A chromis of the team that could come in : its place in the team, its name, its hit points
struct BenchMember {
	int index = 0;
	std::string name;
	int hp = 0;
};

// The choice of a chromis to switch to (SwitchSystem) : the cooldown left, the milliseconds left to choose (0 : not
// choosing), the page shown, whether it is the relay of the Lien
struct SwitchChoice {
	unsigned int cooldown = 0;
	unsigned int picking = 0;
	int page = 0;
	bool relay = false;
	std::vector<BenchMember> choices;
};

// What reading pays (Data/Battle/reading.miniska, asked as a battle starts) : the time more a miss leaves its chromis
// open, the damage (percents) and the stun more of a counter
struct ReadingRules {
	unsigned int whiff = 300;
	int counterDamage = 130;
	unsigned int counterStun = 200;
};

// The arena of a master turned against the player (Battle.arena : Data/Battle/steps.miniska turn, its second phase) : zones painted
// on the ground near the chromis of the player, struck after their warning by a skill of the master (BattleDirectorSystem, its
// damage and effects as its own hit : a dodge out of it escapes it ; drawn as the attacks prepared, GUIBattle)
struct ArenaHazard {
	ska::Point<float> at;
	unsigned int left = 0;
};
struct ArenaRules {
	bool on = false;
	// From a wave to the next one, the time painted before it strikes (ms), the radius of a zone (pixels), the zones of a wave
	unsigned int period = 0;
	unsigned int warning = 0;
	float radius = 0.F;
	int count = 1;
	// The next wave in
	unsigned int next = 0;
	SkillDescriptor skill;
};

// State of a real time battle, shared by the battle systems and the battle interface : time (hit stops, slow motion),
// arena, feedbacks, which fighter is the one of the player. The state of each fighter is its FighterComponent.
class BattleStage {
public:
	static constexpr unsigned int FleeDelay = 1000;
	// Out of the arena that long, the player fled (ms : encounters.miniska fleeTime, set as the battle begins)
	unsigned int fleeDelay = FleeDelay;

	// Logic update : the battle time elapsed (0 during a hit stop, slower during a slow motion)
	void update(unsigned int ellapsedTime);
	unsigned int delta() const { return m_delta; }
	bool frozen() const { return m_freeze > 0; }
	// Everything stops a moment (a hit)
	void hitStop(unsigned int duration);
	void slowMotion(float factor, unsigned int duration);

	void changePhase(BattlePhase phase);
	BattlePhase phase() const { return m_phase; }
	// Time in the current phase (real time)
	unsigned int phaseTime() const { return m_phaseTime; }

	// The big text in the middle of the screen ("COMBAT !", "K.O. !"), and its age
	void announce(std::string text);
	const std::string& banner() const { return m_banner; }
	unsigned int bannerAge() const { return m_bannerAge; }

	// How long an afterimage stays (milliseconds)
	static constexpr unsigned int GhostMarkLife = 220;
	void mark(BattleMark mark);
	const std::vector<BattleMark>& marks() const { return m_marks; }

	void shake(unsigned int duration, int intensity);
	// Something happened (the trainer comments it), the cues not commented yet (they are taken)
	void cue(BattleCue cue) { m_cues.push_back(std::move(cue)); }
	std::vector<BattleCue> takeCues() { auto cues = std::move(m_cues); m_cues.clear(); return cues; }
	// What the trainer says (a speech balloon over it), how long it is shown (real time) and since when
	void say(std::string text, unsigned int duration);
	const std::string& speech() const { return m_speech; }
	unsigned int speechAge() const { return m_speechAge; }
	unsigned int speechDuration() const { return m_speechDuration; }
	// A sound of the battle (played by the player given, nothing without one)
	void sound(BattleSound sound) const { if (m_soundPlayer) { m_soundPlayer(sound); } }
	void setSoundPlayer(std::function<void(BattleSound)> player) { m_soundPlayer = std::move(player); }
	void setCamera(ska::CameraSystem* camera) { m_camera = camera; }
	ska::CameraSystem* camera() const { return m_camera; }

	// The chromis of the player (the keys, its skills in the interface, the result of the battle), all the fighters
	ska::EntityId player = 0;
	std::vector<ska::EntityId> fighters;
	// The members of the pack of the wild chromis on the map, set aside during the battle (their copies fight : FightComponent::joined)
	std::vector<ska::EntityId> joined;
	// The area of the battle (world pixels) : the AI stays in it, the player flees a wild chromis by leaving it
	ska::Rectangle arena{};
	// A battle on the water from the boat : its deck covers the water of the arena (nobody swims)
	bool deck = false;
	bool canFlee = true;
	DodgeRules dodge;
	ReadingRules reading;
	// The chromis whose projectile touched nothing, not looked at yet (BattleSystem : it stands, open)
	std::vector<ska::EntityId> missed;
	SwitchRules switching;
	SwitchChoice swap;
	// The place in the team of the chromis of the player (-1 : not from the team), changed by a switch ; the number of switches
	// (what keeps something of the chromis of the player asks again)
	int teamIndex = -1;
	unsigned int playerSerial = 0;
	// The experience as in the first games : the chromis of the team sent out in this battle (their places, in order), those
	// K.O. ; each wild chromis K.O. with those that fought it and stood as it fell (they share its experience)
	std::vector<int> sentOut;
	std::vector<int> down;
	std::vector<std::pair<ska::EntityId, std::vector<int>>> sharers;
	void sendOut(int index) {
		if (index >= 0 && std::find(sentOut.begin(), sentOut.end(), index) == sentOut.end()) {
			sentOut.push_back(index);
		}
	}
	void knockedOut(ska::EntityId entity, bool playerSide) {
		if (playerSide) {
			if (teamIndex >= 0 && std::find(down.begin(), down.end(), teamIndex) == down.end()) {
				down.push_back(teamIndex);
			}
			return;
		}
		if (std::any_of(sharers.begin(), sharers.end(), [entity](const auto& s) { return s.first == entity; })) {
			return;
		}
		auto standing = std::vector<int>{};
		for (const auto index : sentOut) {
			if (std::find(down.begin(), down.end(), index) == down.end()) {
				standing.push_back(index);
			}
		}
		sharers.emplace_back(entity, std::move(standing));
	}
	// The chromis of the team that could come in ; one comes in at its place in the team (false : it cannot) : StateFight
	std::function<std::vector<BenchMember>()> bench;
	std::function<bool(int)> switchTo;
	// A switch asked by a script (Battle.switchTo : the bots), -1 : none ; the relay of the Lien asked (BondSystem)
	int switchRequested = -1;
	bool relayAsked = false;
	// The player chooses (a call of the Lien, a switch) : the skill and dodge keys are for the choice
	bool choosing() const { return bondCall > 0 || swap.picking > 0; }
	// The attacks that went through a dodge, not looked at yet
	std::vector<PassedAttack> passed;
	// How far the nearest attack flying at the chromis of the player is (pixels, -1 : none)
	float incoming = -1.F;
	// The side that won (-1 : none yet)
	int winnerTeam = -1;
	// The trainer of the player (it throws the capture item, the camera goes back to it at the end)
	std::optional<ska::EntityId> trainer;
	// Before the map goes on where it stands : it is not left closed in (StateFight)
	std::function<void()> freeTrainer;
	// Where the fight found the trainer : it walks back there once its chromis is recalled (TrainerCoachSystem), the fight is over once it is
	std::optional<ska::Point<float>> trainerHome;
	bool trainerReturns = false;
	bool trainerBack = true;
	BattleOutro outro;
	BattleItemSlot itemSlot;
	// An item asked by a script (Battle.item : the bots), -1 : none
	int itemRequested = -1;
	// What the camera goes back to at the end : the zoom of the map, the middle of the room in a dungeon
	float mapZoom = 4.F / 3.F;
	std::optional<ska::Point<float>> mapCenter;
	// The bond between the trainer and its chromis (0 .. BondFull : BondSystem), its cinematic
	static constexpr int BondFull = 100;
	int bond = 0;
	// The trainer is about to make its call : the milliseconds left to choose (the battle slowed), 0 : not
	unsigned int bondCall = 0;
	BondCinematic cinematic;
	// An evolution shown over the battle (the outro)
	BattleEvolution evolution;
	BattleTurn turn;
	// A clash asked by a script (Battle.clash) : ClashSystem starts it
	bool clashRequested = false;
	// A skill a fighter uses now, asked by a script (Battle.cast : the dev tools) : its side (0 the player's, 1 the other), -1 none ;
	// BattleSystem puts it in its last slot for this battle and uses it
	int castSide = -1;
	SkillDescriptor castSkill;
	// The blessing of the chromis of the player (the Tomes : a faction's, sworn in its land, Data/World/factions/<key>.ini blessing=) :
	// its first bond call of the battle unleashes that skill, once (BondSystem) ; none : no blessing, or used
	std::optional<SkillDescriptor> blessing;
	// In a clash, the opponent keeps that share of its hit points at least (percents, 0 : none ; Battle.clashFloor : a master until
	// its arena has turned, so that it is always seen) : held there, it breaks free of the clash
	int clashFloor = 0;
	// A clash forced once, when the opponent falls to that share of its hit points (percents, 0 : none ; Battle.clashAt : the lesson of
	// the clashes, Data/Battle/steps.miniska)
	int clashAt = 0;
	// The season of the region where it is fought (0 spring .. 3 winter, -1 : none ; Synthèse, Clair de lune : rules.miniska healBy)
	int season = -1;
	// A fighter used Téléport (0 : none) : it leaves the battle if it can (BattleDirectorSystem : the player flees, a wild chromis alone escapes)
	ska::EntityId teleported = 0;
	// The arena turned (Battle.arena), its zones painted
	ArenaRules arenaTurn;
	std::vector<ArenaHazard> hazards;
	// The "Duel !" of the Lien : the call open, the opponent seen preparing an attack (it can be asked) ; asked (ClashSystem)
	bool duelOpen = false;
	bool duelAsked = false;
	// What the chromis of the player picks up after the battle : the coins it scattered (Jackpot), the item it took (Implore : an item of
	// Data/Items, -1 none)
	int coins = 0;
	int stolen = -1;
	// The last wild chromis out of the fight was captured (not K.O.) : the battle is won by a capture, its name
	bool captured = false;
	std::string capturedName;

private:
	unsigned int m_delta = 0;
	unsigned int m_freeze = 0;
	unsigned int m_slow = 0;
	float m_slowFactor = 1.F;
	float m_slowRemainder = 0.F;
	BattlePhase m_phase = BattlePhase::Intro;
	unsigned int m_phaseTime = 0;
	std::string m_banner;
	unsigned int m_bannerAge = 0;
	std::vector<BattleMark> m_marks;
	std::vector<BattleCue> m_cues;
	std::string m_speech;
	unsigned int m_speechAge = 0;
	unsigned int m_speechDuration = 0;
	ska::CameraSystem* m_camera = nullptr;
	std::function<void(BattleSound)> m_soundPlayer;
};
