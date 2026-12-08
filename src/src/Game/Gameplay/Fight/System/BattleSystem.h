#pragma once
#include "../OfFighters.h"
#include <array>
#include <string>
#include <vector>
#include <unordered_set>
#include "Base/Patterns/SubObserver.h"
#include "Core/Data/Events/InputKeyEvent.h"
#include "../../CreatureGameEventDispatcher.h"
#include "Core/ECS/System.h"
#include "Core/ECS/Basics/Physic/PositionComponent.h"
#include "Core/ECS/Basics/Physic/HitboxComponent.h"
#include "Core/ECS/Basics/Graphic/AnimationComponent.h"
#include "../BattleComponent.h"
#include "../BattleStage.h"
#include "../FighterComponent.h"
#include "../SkillsHolderComponent.h"
#include "../SkillComponent.h"
#include "Graphic/GraphicComponent.h"

namespace ska {
	class InputContextManager;
	class IniReader;
}

class CustomEntityManager;
class BattleRules;

// Real time battle : the chromis of the player uses its skills with the keys 1 to 4, the wild chromis uses its skills
// and moves as its AI (script, see BattleRules) decides. An attack has a startup (the chromis prepares it), then a
// projectile skill throws its particles towards the opponent, a contact skill (Charge) lunges and hits the opponent in
// its range, in front of it ; then a recovery. The chromis cannot move during the attack. A skill can be used again
// after its cooldown. The time of the battle stops during the hit stops (BattleStage).
class BattleSystem :
	public OfFighters<ska::System< ska::RequiredComponent<ska::PositionComponent, ska::HitboxComponent, ska::AnimationComponent, BattleComponent, FighterComponent, SkillsHolderComponent, ska::GraphicComponent>, ska::PossibleComponent<SkillComponent>>>,
	public ska::SubObserver<ska::InputKeyEvent> {
public:
	BattleSystem(CustomEntityManager& em, CreatureGameEventDispatcher& ged, BattleRules& rules, BattleStage& stage, unsigned int blockSize);
	BattleSystem(const BattleSystem&) = delete;

	BattleSystem& operator=(const BattleSystem&) = delete;

	// Starts a skill (its wind-up) when it is ready and the fighter can act : returns false otherwise
	// "anyway" : even if it is not ready (the skill unleashed by the bond : BondSystem)
	bool useSkill(unsigned int index, ska::EntityId from, bool anyway = false);
	// The skill a script asked a fighter to use now (BattleStage::castSkill : Battle.cast)
	void cast();
	bool skillReady(unsigned int index, ska::EntityId from) const;
	// A skill that heals or cures (SkillDescriptor::mends) is chosen when it is worth it (rules.miniska healWorth) : the others always
	bool worthIt(unsigned int index, ska::EntityId from);
	// Part of the cooldown of a skill left, from 1 (just used) to 0 (ready)
	float cooldown(unsigned int index, ska::EntityId from) const;
	~BattleSystem() override = default;

	// (The delay between two decisions of the AI : BattleRules::pause, by the difficulty of the battle)
	// The active part of a contact skill : the chromis lunges forward (it hits at its start)
	static constexpr unsigned int LungeDuration = 140;
	// A dash to place itself cannot be hit at its start
	static constexpr unsigned int DashAttackInvulnerability = 100;
	// How far from touching the strike of a dash hits (pixels)
	static constexpr float DashReach = 12.F;
	// A test player dodges an attack flying at it this near (pixels)
	static constexpr float ProjectileNear = 70.F;
	// How high a falling attack starts above its spot (SkillPath::Fall : pixels)
	static constexpr float FallHeight = 170.F;
	// The same skill again within its cooldown and this (ms) : in a row (Taillade)
	static constexpr unsigned int ChainGap = 2500;
	// Under the ground (Tunnel) : the earth rises where it will come out this long before it does (ms : it can be dodged)
	static constexpr unsigned int BurrowWarning = 320;
	// Its opponent farther by this as its attack goes than as it began (pixels) : it got away (Poursuite)
	static constexpr float ChaseMargin = 6.F;

protected:
	void refresh(unsigned int ellapsedTime) override;

private:
	bool onKeyInputEvent(ska::InputKeyEvent& event);
	bool canAct(ska::EntityId fighter) const;
	// Asleep, but free for a skill that can be used asleep (Ronflement)
	bool canActAsleep(ska::EntityId fighter) const;
	// The moment allows the skill ([Effects] when ; a rampage : only its own)
	bool conditionMet(unsigned int index, ska::EntityId from) const;
	// The blows foreseen that fall now (Prescience) ; a rampage that goes on, or ends confused
	void foresee();
	void rampage(ska::EntityId entity, FighterComponent& fighter);
	// (foreseen : a blow of Prescience that falls now)
	void createSkill(unsigned int index, ska::EntityId from, bool foreseen = false);
	// (again : a next hit of a contact of several)
	void contact(unsigned int index, ska::EntityId entity, FighterComponent& fighter, bool again = false);
	// An area skill (the fighters of the other side around it) or a self skill (itself)
	void area(unsigned int index, ska::EntityId entity, FighterComponent& fighter);
	// A dash skill : its dashes, one after the other, the last one hits what it touches
	void startDash(ska::EntityId entity, FighterComponent& fighter);
	void updateDash(ska::EntityId entity, FighterComponent& fighter, unsigned int delta);
	// Where the middle of a fighter was as its last dodge started
	ska::Point<float> centerBeforeDodge(ska::EntityId entity);
	bool dashHit(ska::EntityId entity, FighterComponent& fighter);
	// The AI may dodge an attack coming (its script decides)
	void considerDodging(ska::EntityId entity, FighterComponent& fighter);
	// A test player plays the chromis of the player in place of the AI (SAD_BATTLE_PLAYER, with SAD_BATTLE_AUTOPLAY) : the
	// battles measured
	void playTest(ska::EntityId entity, FighterComponent& fighter);
	float distanceTo(ska::EntityId from, ska::EntityId to) const;
	// A heavy attack prepared against it : it answers with a heavy one of its own, ready and near enough (when "wanted")
	bool answerHeavy(ska::EntityId entity, float distance, bool wanted);
	// An attack touched nothing : it stands longer, open ("recovering" : its recovery began long ago, a projectile)
	void whiff(ska::EntityId entity, FighterComponent& fighter, bool recovering);
	// A wild chromis : the habit of its species (asked once) ; followed this time ? ; what it does by it now (false : as the
	// AI decides) ; after an attack of its own : the next one soon, or its breath
	const std::string& habitOf(ska::EntityId entity, FighterComponent& fighter);
	bool followsHabit(ska::EntityId entity);
	bool byHabit(ska::EntityId entity, FighterComponent& fighter, float pixels);
	void attacked(ska::EntityId entity, FighterComponent& fighter);
	void updateAttack(ska::EntityId entity, FighterComponent& fighter, unsigned int delta);
	// The fighter played with the keys (0 : none, ex : the AI plays both)
	ska::EntityId playedByKeys() const;
	// Each fighter fights the nearest one of the other side still standing
	void retarget();
	void decide(ska::EntityId entity, FighterComponent& fighter);

	CustomEntityManager& m_customEM;
	CreatureGameEventDispatcher& m_ged;
	BattleRules& m_rules;
	BattleStage& m_stage;
	const unsigned int m_blockSize;
	// Time of the battle (milliseconds)
	unsigned long m_time = 0;
	// The blows foreseen (Prescience : [Effects] delay) : who, its skill, when they fall
	struct Foreseen {
		ska::EntityId from = 0;
		unsigned int skill = 0;
		unsigned long at = 0;
	};
	std::vector<Foreseen> m_foreseen;
	// A skill key pressed while the chromis of the player is busy (attack, stun) : used when it is free, if it comes soon
	static constexpr unsigned int InputBuffer = 200;
	int m_bufferedSkill = -1;
	unsigned long m_bufferedUntil = 0;
	// The test player ("" : none), how long it takes to see an attack (ms, SAD_BATTLE_REACTION)
	std::string m_testPlayer;
	int m_reaction = 200;
	// How long the fight lasted on the screen (ms, its hit stops and clashes in it), said once it is over
	unsigned long m_lasted = 0;
	bool m_told = false;
};
