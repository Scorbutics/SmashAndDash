#include "Game/__internalConfig/LoggerConfig.h"
#include "ExploreCameraStrategy.h"
#include "Game/Gameplay/World/Roof.h"
#include <algorithm>
#include <cmath>
#include "Core/ECS/Basics/Physic/PositionComponent.h"
#include "Core/Utils/TimeUtils.h"
#include "GridMovementComponent.h"
#include "../World/WorldState.h"

ExploreCameraStrategy::ExploreCameraStrategy(ska::EntityManager& entityManager, WorldState& worldState) :
	m_entityManager(entityManager),
	m_worldState(worldState) {
}

std::pair<ska::Rectangle, const ska::EntityId*> ExploreCameraStrategy::focus(const std::unordered_set<ska::EntityId>& processed) {
	const auto it = processed.begin();
	if (it == processed.end()) {
		return { ska::Rectangle{}, nullptr };
	}
	// The entity in the set (not a copy : the pointer is used after this function returns)
	const auto& entity = *it;
	const auto& position = m_entityManager.getComponent<ska::PositionComponent>(entity);

	// The lead : where it walks to, reached smoothly (the time of the game : frozen in a pause)
	const auto now = ska::TimeUtils::getTicks();
	const auto elapsed = m_last == 0 ? 0.F : static_cast<float>(std::min(now - m_last, 100u));
	m_last = now;
	if (m_worldState.dungeon()) {
		const auto corner = WorldState::RoomOf(static_cast<float>(position.x) + 24.F, static_cast<float>(position.y) + 36.F);
		const auto to = ska::Point<float>{ static_cast<float>(corner.x), static_cast<float>(corner.y) };
		// (From a room to the next one ; a warp, another floor : there at once)
		if (!m_room.has_value() || std::abs(m_room->x - to.x) + std::abs(m_room->y - to.y) > WorldState::RoomPixelsX + 8.F) {
			m_room = to;
		}
		const auto step = 1.F - std::exp(-elapsed / RoomSmoothing);
		m_room = ska::Point<float>{ m_room->x + (to.x - m_room->x) * step, m_room->y + (to.y - m_room->y) * step };
		if (std::abs(m_room->x - to.x) + std::abs(m_room->y - to.y) < 1.F) {
			m_room = to;
		}
		const auto area = ska::Rectangle{ static_cast<int>(std::lround(m_room->x)), static_cast<int>(std::lround(m_room->y)), WorldState::RoomPixelsX, WorldState::RoomPixelsY };
		m_worldState.setRoomArea(area);
		m_lead = {};
		return { ska::Rectangle{ area.x + area.w / 2, area.y + area.h / 2, 0, 0 }, nullptr };
	}
	m_room.reset();
	auto target = ska::Point<float>{};
	if (m_entityManager.hasComponent<GridMovementComponent>(entity)) {
		const auto& grid = m_entityManager.getComponent<GridMovementComponent>(entity);
		target = { grid.velocity.x * LeadTime, grid.velocity.y * LeadTime };
		const auto length = std::sqrt(target.x * target.x + target.y * target.y);
		if (length > Lead) {
			target = { target.x * Lead / length, target.y * Lead / length };
		}
	}
	const auto rate = 1.F - std::exp(-elapsed / LeadSmoothing);
	m_lead.x += (target.x - m_lead.x) * rate;
	m_lead.y += (target.y - m_lead.y) * rate;

	return { ska::Rectangle{ static_cast<int>(position.x + std::lround(m_lead.x)), static_cast<int>(position.y + std::lround(m_lead.y - m_worldState.roofView().gaze() * Roof::LookUp)), 0, 0 }, &entity };
}

bool ExploreCameraStrategy::bounded() const {
	return !m_worldState.dungeon();
}
