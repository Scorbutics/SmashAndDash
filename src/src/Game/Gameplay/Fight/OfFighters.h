#pragma once
#include <utility>
#include "Core/ECS/EntityManager.h"
#include "Core/ECS/Basics/Physic/HitboxComponent.h"
#include "Core/ECS/Basics/Physic/PositionComponent.h"
#include "Core/Point.h"
#include "BattleComponent.h"
#include "FighterComponent.h"

// What the systems of a battle ask of their fighters (the base of those whose entities are fighters : FighterComponent and
// BattleComponent)
template <class Base>
class OfFighters : public Base {
protected:
	explicit OfFighters(ska::EntityManager& entityManager) : Base(entityManager) {}

	// In the battle and able to fight : one of this system, hit points left, neither K.O. nor in a vessel
	bool standing(ska::EntityId entity) const {
		const auto& processed = this->getEntities();
		if (processed.find(entity) == processed.end()) {
			return false;
		}
		const auto& fighter = this->m_componentAccessor.template get<FighterComponent>(entity);
		return !fighter.knockedOut && !fighter.inVessel && this->m_componentAccessor.template get<BattleComponent>(entity).hp > 0;
	}

	// The middle of its body (a system with the position and the hitbox)
	ska::Point<float> center(ska::EntityId entity) const {
		return ska::PositionComponent::getCenterPosition(this->m_componentAccessor.template get<ska::PositionComponent>(entity),
			this->m_componentAccessor.template get<ska::HitboxComponent>(entity));
	}
};
