#pragma once
#include "../OfFighters.h"
#include "Base/Patterns/SubObserver.h"
#include "Core/Data/Events/InputKeyEvent.h"
#include "Core/ECS/System.h"
#include "Core/ECS/Basics/Physic/PositionComponent.h"
#include "Core/ECS/Basics/Physic/HitboxComponent.h"
#include "../../CreatureGameEventDispatcher.h"
#include "../BattleComponent.h"
#include "../BattleStage.h"
#include "../FighterComponent.h"

class WorldState;
class BattleSystem;

// The bond between the trainer and its chromis in a battle : its gauge (BattleStage::bond) fills when the opponent is read
// (TrainerCoachSystem, Data/Battle/bond.miniska). Full, F (the "Lien" of the pad) : the trainer makes its call, the battle
// slowed while the player chooses (BattleStage::bondCall) : a skill key unleashes that skill (a cinematic :
// BattleStage::cinematic, drawn by GUIBattle, framed by BattleCameraSystem ; the battle stops, the trainer calls the skill,
// a ring closes on the chromis : F again when it closes is a perfect timing ; its hits stronger, shaped by its kind), the
// dodge key is "Tiens bon !" (out of the stun, the souffle full), F again while the opponent prepares an attack is "Duel !"
// (a clash, now). Played by the AI (SAD_BATTLE_AUTOPLAY) : as soon as full,
// the skill that hurts the opponent the most, or "Tiens bon !" when stunned and low.
class BondSystem :
	public OfFighters<ska::System<ska::RequiredComponent<FighterComponent, BattleComponent, ska::PositionComponent, ska::HitboxComponent>, ska::PossibleComponent<>>>,
	public ska::SubObserver<ska::InputKeyEvent> {
public:
	BondSystem(ska::EntityManager& em, CreatureGameEventDispatcher& ged, WorldState& worldState, BattleStage& stage, BattleSystem& battle);
	BondSystem(const BondSystem&) = delete;
	BondSystem& operator=(const BondSystem&) = delete;
	~BondSystem() override = default;

	// The hits of the skill unleashed are stronger this long (battle time, ms)
	static constexpr unsigned int BondTime = 2200;

protected:
	void refresh(unsigned int ellapsedTime) override;

private:
	bool onKeyInputEvent(ska::InputKeyEvent& event);
	// The skill of the chromis of the player that hurts its opponent the most now (-1 : none)
	int bestSkill() const;
	// A call can be made now
	bool callable() const;
	// The chromis of the player and its opponent can take an unleashed skill now
	bool free() const;
	void open();
	void close();
	void start(int skill);
	void rescue();
	// "Tiens bon !" rather than a strike (bond.miniska holds) : asked again only when what it looks at changes
	bool holds(bool stunned, int health);
	// "Duel !" : a clash with the opponent, now
	void duel();
	// The opponent of the chromis of the player prepares an attack
	bool preparing() const;
	void press(bool perfect);
	void release();

	ska::EntityManager& m_entities;
	WorldState& m_worldState;
	BattleStage& m_stage;
	BattleSystem& m_battle;
	bool m_requested = false;
	// The keys of the call : a skill chosen (-1 : none), "Tiens bon !", F again
	int m_chosen = -1;
	bool m_rescue = false;
	bool m_silent = false;
	bool m_relay = false;
	int m_skill = -1;
	// The slot the blessing took for its call, and the skill it gives back once the call is over (-1 : none)
	int m_lent = -1;
	SkillDescriptor m_lentSkill;
	// What "holds" was last asked, its answer (health : -1, never asked)
	bool m_holdsStunned = false;
	int m_holdsHealth = -1;
	bool m_holds = false;
};
