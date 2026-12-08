#pragma once
#include <memory>
#include "../Data/ItemUse.h"
#include "../Control/InputHooks.h"
#include <memory>
#include "StateFight.h"
#include "Core/State/StateBase.h"
#include "../../Graphic/GUI/WildCreatureMarks.h"
#include "../../Graphic/GUI/FishingView.h"
#include "../Control/WalkFeelSystem.h"

struct WorldStateChanger;
class WorldState;

namespace ska {
	class Window;
	class ScriptRefreshSystem;
	class CameraSystem;
}

class MapLooks;

class StateMap :
	public ska::StateBase,
	public ska::SubObserver<ska::GameEvent> {
public:
	// trainerPosition : pixels, in the map (resume : in the world)
	StateMap(CustomEntityManager& em, CreatureGameEventDispatcher& pged, WorldState& ws, std::string map, std::optional<ska::Point<int>> trainerPosition = std::optional<ska::Point<int>>(), bool walkIn = false, bool resume = false);
	
	~StateMap() override = default;

private:
	void walkIn(ska::EntityId trainer);

public:

private:
	void beforeLoad(ska::State* lastState) override final;
	void afterLoad(ska::State* lastState) override final;
	void onGraphicUpdate(unsigned int ellapsedTime, ska::DrawableContainer& drawables) override;
	bool onGameEvent(ska::GameEvent& ge);

	CreatureGameEventDispatcher& m_eventDispatcher;
	CustomEntityManager& m_entityManager;

	WorldState& m_worldState;
	const std::string m_map;
	ska::ScriptRefreshSystem* m_scriptSystem = nullptr;
	// Keys using the items of the bag
	std::unique_ptr<ItemShortcuts> m_itemShortcuts;
	// Engine events of the keys for the scripts
	std::unique_ptr<InputHooks> m_inputHooks;

	std::optional<ska::Point<int>> m_trainerPosition;
	// The player comes through a door : it walks from the block behind its position (MapEvent::walkIn)
	bool m_walkIn = false;
	// Back from a battle : the map is still there, it is not loaded again (MapEvent::resume)
	bool m_resume = false;
	// The marks over the wild chromis that notice the player
	std::unique_ptr<WildCreatureMarks> m_wildMarks;
	// The line of the trainer fishing
	std::unique_ptr<FishingView> m_fishing;
	// How the map looks (painted on paper...)
	// (shared : its deleter is made where it is complete, StateMap.cpp)
	std::shared_ptr<MapLooks> m_looks;
	// Owned by the logic of the state
	WalkFeelSystem* m_walkFeel = nullptr;

};

