#pragma once
#include "../OfFighters.h"
#include "Base/Patterns/SubObserver.h"
#include "Core/Data/Events/InputKeyEvent.h"
#include "Core/ECS/System.h"
#include "../../CreatureGameEventDispatcher.h"
#include "../BattleComponent.h"
#include "../BattleStage.h"
#include "../FighterComponent.h"

class BattleRules;
class BattleSystem;

// Switching the chromis of the player during a battle (Data/Battle/switch.miniska) : T (the "Changer" of the pad) shows the
// others able to fight (BattleStage::swap), the battle slowed, a skill key picks one (T again : the next ones, or nothing).
// The one coming in appears, open to a hit ; after the call "Relais !" of the trainer (BondSystem), it attacks at once.
// StateFight changes the chromis (BattleStage::switchTo).
class SwitchSystem :
	public OfFighters<ska::System<ska::RequiredComponent<FighterComponent, BattleComponent>, ska::PossibleComponent<>>>,
	public ska::SubObserver<ska::InputKeyEvent> {
public:
	// The choices shown at once (a skill key each)
	static constexpr int Page = 4;

	SwitchSystem(ska::EntityManager& em, CreatureGameEventDispatcher& ged, BattleRules& rules, BattleStage& stage, BattleSystem& battle);
	SwitchSystem(const SwitchSystem&) = delete;
	SwitchSystem& operator=(const SwitchSystem&) = delete;
	~SwitchSystem() override = default;

protected:
	void refresh(unsigned int ellapsedTime) override;

private:
	bool onKeyInputEvent(ska::InputKeyEvent& event);
	void open(bool relay);
	void close();
	void perform(int teamIndex, bool relay);

	ska::EntityManager& m_entities;
	BattleRules& m_rules;
	BattleStage& m_stage;
	BattleSystem& m_battle;
	bool m_pressed = false;
	int m_chosen = -1;
};
