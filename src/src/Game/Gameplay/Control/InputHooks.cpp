#include "Game/__internalConfig/LoggerConfig.h"
#include "InputHooks.h"
#include "Core/Inputs/InputContextManager.h"
#include "../World/WorldState.h"

InputHooks::InputHooks(CreatureGameEventDispatcher& ged, WorldState& worldState) :
	SubObserver<ska::InputKeyEvent>(std::bind(&InputHooks::onKeyInputEvent, this, std::placeholders::_1), ged),
	m_worldState(worldState) {
}

bool InputHooks::onKeyInputEvent(ska::InputKeyEvent& event) {
	// During a battle the keys are the battle's (the action key : the item of the trainer)
	// Its controls held (a menu, a dialog : HoldPlayerControls) : the keys are theirs
	if (m_worldState.battleStage() != nullptr || !m_worldState.trainerControlled()) {
		return true;
	}
	const auto& actions = event.icm.getActions();
	if (actions[ska::DoAction]) {
		m_worldState.emitPlayerHook(Action);
		// Facing the water : the rod (Levels/fishing.miniska)
		m_worldState.offerFishing();
		// Facing the ring of a peak : the script of its kind (Data/World/peaks)
		m_worldState.offerRing();
	}
	if (actions[ska::Jump]) {
		m_worldState.emitPlayerHook(Jump);
	}
	return true;
}
