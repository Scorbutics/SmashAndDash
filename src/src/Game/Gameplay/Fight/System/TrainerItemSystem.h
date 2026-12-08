#pragma once
#include "../OfFighters.h"
#include <optional>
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

// The item slot of the trainer in a battle : the items of the bag usable in a battle (a healing item, a capture item), one
// chosen at a time (BattleStage::itemSlot, drawn by GUIBattle). E (the "Obj." of the pad) uses it, R (the "Suiv." of
// the pad) chooses the next one : keys of their own (Return closes the dialogs : pressed at the start of the fight, it
// threw capture items). A healing item heals the chromis of the player
// fighting ; a capture item is thrown at its opponent : the wild chromis goes in, the vessel shakes, it is captured (it joins
// the team, the battle rules give the chance : BattleRules::captureChance) or it breaks free. A pause after each use.
class TrainerItemSystem :
	public OfFighters<ska::System<ska::RequiredComponent<FighterComponent, BattleComponent, ska::PositionComponent, ska::HitboxComponent>, ska::PossibleComponent<>>>,
	public ska::SubObserver<ska::InputKeyEvent> {
public:
	TrainerItemSystem(ska::EntityManager& em, CreatureGameEventDispatcher& ged, WorldState& worldState, BattleStage& stage);
	TrainerItemSystem(const TrainerItemSystem&) = delete;
	TrainerItemSystem& operator=(const TrainerItemSystem&) = delete;
	~TrainerItemSystem() override = default;

	// The pause after an item (battle time, ms)
	static constexpr unsigned int Cooldown = 2500;

protected:
	void refresh(unsigned int ellapsedTime) override;

private:
	bool onKeyInputEvent(ska::InputKeyEvent& event);
	// The slot shows the item chosen (the next usable one when it ran out)
	void updateSlot();
	void next();
	void use();
	bool heal(int item);
	bool throwVessel(int item);
	void updateVessel();
	// The wild chromis in the vessel breaks free / is captured
	void release(ska::EntityId target);
	void capture(ska::EntityId target);

	ska::EntityManager& m_entities;
	CreatureGameEventDispatcher& m_ged;
	WorldState& m_worldState;
	BattleStage& m_stage;
	int m_item = -1;
	unsigned int m_cooldown = 0;
	// The capture item thrown and the wild chromis it was thrown at
	std::optional<ska::EntityId> m_vessel;
	ska::EntityId m_target = 0;
	bool m_caught = false;
};
