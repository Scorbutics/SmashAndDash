#pragma once
#include "../../Gameplay/CreatureGameEventDispatcher.h"
#include "Base/Patterns/SubObserver.h"
#include "Base/Values/MovableNonCopyable.h"
#include "Core/ECS/EntityManager.h"

namespace ska {
	class CollisionSystem;
}

class SkillEntityCollisionResponse : 
	public ska::MovableNonCopyable,
	public ska::SubObserver<ska::CollisionEvent> {
public:
	SkillEntityCollisionResponse(CreatureGameEventDispatcher& ged, ska::EntityManager& entityManager);
	~SkillEntityCollisionResponse() = default;

private:
	bool onCollisionEvent(ska::CollisionEvent& e);

	CreatureGameEventDispatcher& m_ged;
	ska::EntityManager& m_entityManager;

};

