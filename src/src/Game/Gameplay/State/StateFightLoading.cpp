#include "Game/__internalConfig/LoggerConfig.h"
#include "StateFightLoading.h"
#include "../Fight/FighterComponent.h"
#include "../Fight/BattleComponent.h"
#include "Core/ECS/Basics/Physic/HitboxComponent.h"
#include "Core/ECS/Basics/Physic/PositionComponent.h"
#include "../Fight/BattleEvent.h"
#include "../VesselComponent.h"
#include "../World/WorldState.h"
#include "../CustomEntityManager.h"
#include "Physic/Space.h"
#include "Physic/Body.h"
#include "Physic/Vect.h"

StateFightLoading::StateFightLoading(CustomEntityManager& em, CreatureGameEventDispatcher& ged, WorldState& ws, ska::EntityId creatureId, ska::EntityId opponentId, ska::EntityId trainerId, const ska::Point<float>& landing, ska::InputComponent** ic) :
	m_eventDispatcher(ged),
	m_entityManager(em),
	m_creatureId(creatureId),
	m_opponentId(opponentId),
	m_trainerId(trainerId),
	m_landing(landing),
	m_ic(ic),
	m_worldState(ws) {

}

void StateFightLoading::setFighters(BattleComponent creature, BattleComponent opponent) {
	m_creatureFighter = std::move(creature);
	m_opponentFighter = std::move(opponent);
}

std::unique_ptr<ska::Task> StateFightLoading::load() {
	return std::make_unique<ska::Task>([&](ska::Task&) {
		/* Ajout InputComponent au creature,
		Ajout d'un IAMovementComponent au dresseur (m_player),
		Ajout d'un composant de combat au creature
		Ajout d'une HP Bar */

		m_entityManager.addComponent<BattleComponent>(m_creatureId, BattleComponent{ m_creatureFighter });
		m_entityManager.addComponent<BattleComponent>(m_opponentId, BattleComponent{ m_opponentFighter });

		// The trainer stays where it is : walking around its chromis, it would push the fighters (physics bodies)
		m_entityManager.addComponent<ska::InputComponent>(m_creatureId, ska::InputComponent{ **m_ic });
		*m_ic = nullptr;

		// The chromis comes out where the capture item opened (its feet : the middle of its hitbox there)
		auto& hc = m_entityManager.getComponent<ska::HitboxComponent>(m_creatureId);
		auto pc = ska::PositionComponent{};
		pc.x = m_landing.x - static_cast<float>(hc.xOffset) - static_cast<float>(hc.width) / 2.F;
		pc.y = m_landing.y - static_cast<float>(hc.yOffset) - static_cast<float>(hc.height) / 2.F;
		ska::Rectangle hitbox{ pc.x + hc.xOffset, pc.y + hc.yOffset, static_cast<int>(hc.width), static_cast<int>(hc.height) };

		const auto targetBlock = m_worldState.getWorld().getCollisionProfile().placeOnNearestPracticableBlock(1, hitbox, 1);
		pc.x = targetBlock.x - hc.xOffset;
		pc.y = targetBlock.y - hc.yOffset;
		// Its physics body moves with it
		CustomEntityManager::place(m_entityManager, m_worldState.getSpace(), m_creatureId, ska::Point<float>(static_cast<float>(pc.x), static_cast<float>(pc.y)));
		m_entityManager.addComponent<ska::PositionComponent>(m_creatureId, std::move(pc));
		// It grows out of the light
		if (m_entityManager.hasComponent<FighterComponent>(m_creatureId)) {
			m_entityManager.getComponent<FighterComponent>(m_creatureId).appear = 0;
		}

		auto be = BattleEvent{ BATTLE_START };
		m_eventDispatcher.ska::Observable<BattleEvent>::notifyObservers(be);

		return false;
	});
}

std::unique_ptr<ska::Task> StateFightLoading::unload() {
	return std::make_unique<ska::Task>([&](ska::Task&) {
		// A copy : the storage of a removed component is reset
		m_input = m_entityManager.getComponent<ska::InputComponent>(m_creatureId);
		*m_ic = &m_input;
		m_entityManager.removeComponent<ska::InputComponent>(m_creatureId);

		auto be = BattleEvent{ BATTLE_END };
		m_eventDispatcher.ska::Observable<BattleEvent>::notifyObservers(be);

		m_entityManager.removeComponent<BattleComponent>(m_creatureId);
		m_entityManager.removeComponent<BattleComponent>(m_opponentId);
		m_entityManager.removeComponent<FighterComponent>(m_creatureId);
		m_entityManager.removeComponent<FighterComponent>(m_opponentId);

		if (m_entityManager.hasComponent<ska::AnimationComponent>(m_trainerId)) {
			auto& dac = m_entityManager.getComponent<ska::AnimationComponent>(m_trainerId);
			/*dac.type = ska::AnimationComponent::MOVEMENT;
			dac.looked = 0;*/
		}
		return false;
	});
}

