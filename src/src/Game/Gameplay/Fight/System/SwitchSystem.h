#pragma once
#include "Base/Patterns/SubObserver.h"
#include "Core/Data/Events/InputKeyEvent.h"
#include "Core/ECS/System.h"
#include "../../PokemonGameEventDispatcher.h"
#include "../BattleComponent.h"
#include "../BattleStage.h"
#include "../FighterComponent.h"

class BattleRules;
class BattleSystem;

// Switching the Pokemon of the player during a battle (Data/Battle/switch.miniska) : T (the "Changer" of the pad) shows the
// others able to fight (BattleStage::swap), the battle slowed, a skill key picks one (T again : the next ones, or nothing).
// The one coming in appears, open to a hit ; after the call "Relais !" of the trainer (BondSystem), it attacks at once.
// StateFight changes the Pokemon (BattleStage::switchTo).
class SwitchSystem :
	public ska::System<ska::RequiredComponent<FighterComponent, BattleComponent>, ska::PossibleComponent<>>,
	public ska::SubObserver<ska::InputKeyEvent> {
public:
	// The choices shown at once (a skill key each)
	static constexpr int Page = 4;

	SwitchSystem(ska::EntityManager& em, PokemonGameEventDispatcher& ged, BattleRules& rules, BattleStage& stage, BattleSystem& battle);
	SwitchSystem(const SwitchSystem&) = delete;
	SwitchSystem& operator=(const SwitchSystem&) = delete;
	~SwitchSystem() override = default;

protected:
	void refresh(unsigned int ellapsedTime) override;

private:
	bool onKeyInputEvent(ska::InputKeyEvent& event);
	bool standing(ska::EntityId entity) const;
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
