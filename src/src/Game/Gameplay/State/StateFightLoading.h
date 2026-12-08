#pragma once
#include "Base/Task/Task.h"
#include <memory>
#include "../CreatureGameEventDispatcher.h"
#include "../Fight/BattleComponent.h"
#include "Core/ECS/Basics/Input/InputComponent.h"

class CustomEntityManager;
class WorldState;

namespace ska {
	class InputComponent;
}

class StateFightLoading {
public:
	// "landing" : where the capture item opened (world pixels) : the chromis of the player comes out there
	StateFightLoading(CustomEntityManager& em, CreatureGameEventDispatcher& ged, WorldState& ws, ska::EntityId creatureId, ska::EntityId opponentId, ska::EntityId trainerId, const ska::Point<float>& landing, ska::InputComponent** ic);
	// Battle statistics of the chromis of the player and of its opponent, given when the battle starts
	void setFighters(BattleComponent creature, BattleComponent opponent);
	std::unique_ptr<ska::Task> load();
	std::unique_ptr<ska::Task> unload();
	virtual ~StateFightLoading() = default;

private:
	CreatureGameEventDispatcher& m_eventDispatcher;
	CustomEntityManager& m_entityManager;
	ska::EntityId m_creatureId;
	ska::EntityId m_opponentId;
	ska::EntityId m_trainerId;
	const ska::Point<float>& m_landing;
	ska::InputComponent** m_ic;
	WorldState& m_worldState;
	BattleComponent m_creatureFighter;
	ska::InputComponent m_input;
	BattleComponent m_opponentFighter;

};
